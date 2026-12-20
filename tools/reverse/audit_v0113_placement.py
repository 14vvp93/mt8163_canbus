#!/usr/bin/env python3
"""Plan an address layout from an ARM REL file and pinned full stock dump.
Read-only: no relocation, executable, patch or update is produced."""
import hashlib
import json
import struct
import sys
from pathlib import Path

FLASH_BASE = 0x08000000
APP_BASE = 0x08002800
APP_END = 0x08007D1C
FLASH_START = 0x08008000
FLASH_END = 0x0801F000  # conservative exclusion of top flash/journal
RAM_STOCK_END = 0x200026A8
RAM_START = 0x20004000  # hypothetical upper SRAM, not allocated
RAM_END = 0x20008000
STOCK_SHA = "7bcba9bae9c3d0adfd806d4c6a104c510f9179e56b891ad8d7e08fcd4e92bc0a"
APP_SHA = "3d6d2f68e81bf8030ec029109cd9898067788e464104fdc34c8c4ca9ca8b0101"
LOADER_SHA = "8857c668574ec68f1119850e5e3514eb5727a54f7f114fb7793fa81abf52dd50"

def require(condition, message):
    if not condition:
        raise ValueError(message)

def align(value, boundary):
    require(boundary > 0 and boundary & (boundary - 1) == 0, "bad alignment")
    return (value + boundary - 1) & -boundary

def sha(data):
    return hashlib.sha256(data).hexdigest()

def cstr(data, offset):
    require(0 <= offset < len(data), "bad string offset")
    end = data.find(b"\0", offset)
    require(end >= 0, "unterminated ELF string")
    return data[offset:end].decode("ascii")

def parse_elf(data):
    require(len(data) >= 52 and data[:7] == b"\x7fELF\x01\x01\x01", "ELF32 LE required")
    h = struct.unpack_from("<16sHHIIIIIHHHHHH", data)
    require(h[1:3] == (1, 40) and h[4] == 0 and h[10] == 0, "ARM REL required")
    shoff, entsize, count, names_index = h[6], h[11], h[12], h[13]
    require(entsize == 40 and 0 < count and names_index < count and
            shoff + count * entsize <= len(data), "bad section table")
    raw = [struct.unpack_from("<10I", data, shoff + i * entsize) for i in range(count)]
    def content(s):
        require(s[1] != 8 and s[4] + s[5] <= len(data), "invalid section data")
        return data[s[4]:s[4] + s[5]]
    names = content(raw[names_index])
    sections = []
    symbols = []
    for i, s in enumerate(raw):
        name = cstr(names, s[0])
        if s[2] & 2 and s[5]:
            sections.append(dict(index=i, name=name, type=s[1], flags=s[2],
                                 size=s[5], align=s[8] or 1))
        if s[1] == 2:
            require(s[6] < count and s[9] == 16 and s[5] % 16 == 0, "bad symbol table")
            strings = content(raw[s[6]])
            for entry in struct.iter_unpack("<IIIBBH", content(s)):
                n, value, size, info, other, index = entry
                if n and (info >> 4) != 0:
                    symbols.append(dict(name=cstr(strings,n), value=value, size=size,
                                        type=info & 15, index=index))
    return sections, symbols

def plan(sections, flash_start, flash_end, ram_start, ram_end):
    flash, ram = flash_start, ram_start
    entries = []
    for section in sections:
        s = dict(section)
        writable, executable = bool(s["flags"] & 1), bool(s["flags"] & 4)
        require(not(writable and executable), "RWX section")
        require(s["type"] != 8 or writable, "read-only NOBITS")
        if writable:
            ram = align(ram, s["align"])
            s["address"] = ram
            ram += s["size"]
            if s["type"] != 8:
                flash = align(flash, s["align"])
                s["loadAddress"] = flash
                flash += s["size"]
        else:
            flash = align(flash, s["align"])
            s["address"] = flash
            flash += s["size"]
        entries.append(s)
    require(flash <= flash_end and ram <= ram_end, "candidate span overflow")
    return entries, flash, ram

def word_refs(data, start, end):
    return [{"offset": i*4, "value": v} for i,(v,) in enumerate(struct.iter_unpack("<I",data))
            if start <= v < end]

def thumb_reachable(call, target):
    delta = (target & ~1) - (call + 4)
    return delta % 2 == 0 and -(1 << 24) <= delta < (1 << 24)

def report(elf, stock):
    require(len(stock) == 131072 and sha(stock) == STOCK_SHA, "wrong full V0113 reference")
    require(sha(stock[:APP_BASE-FLASH_BASE]) == LOADER_SHA, "wrong loader")
    require(sha(stock[APP_BASE-FLASH_BASE:APP_END-FLASH_BASE]) == APP_SHA, "wrong app")
    require(struct.unpack_from("<I",stock,APP_BASE-FLASH_BASE)[0] == RAM_STOCK_END, "wrong SP")
    sections, symbols = parse_elf(elf)
    entries, flash, ram = plan(sections, FLASH_START, FLASH_END, RAM_START, RAM_END)
    require(entries and flash > FLASH_START and ram > RAM_START, "missing alloc sections")
    # Examine only the unmodified stock bytes. No output image.
    candidate = stock[FLASH_START-FLASH_BASE:flash-FLASH_BASE]
    pages = stock[FLASH_START-FLASH_BASE:FLASH_END-FLASH_BASE]
    whole_pages = [i for i in range(0,len(pages),2048) if pages[i:i+2048] == b"\xff"*2048]
    require(candidate == b"\xff"*len(candidate), "reference code span not all FF")
    locations = {s["index"]:s["address"] for s in entries}
    functions = {s["name"]:(locations[s["index"]]+s["value"],s["size"]) for s in symbols
                 if s["index"] in locations and s["type"] == 2}
    checks = []
    for call,name,original in [(0x08002D26,"n12_v0113_bridge",0x08002CAC),
                                (0x0800705C,"n12_v0113_timer_bridge",0x08007138)]:
        require(name in functions, "missing bridge: "+name)
        target, size = functions[name]
        tail = (target & ~1) + size - 4
        require(size >= 4 and thumb_reachable(call,target) and thumb_reachable(tail,original),
                "candidate Thumb branch range")
        checks.append(dict(call=call, target=target, tail=tail, original=original,
                           rangeOnly=True))
    words = stock[:APP_END-FLASH_BASE]
    unresolved = sorted({s["name"] for s in symbols if s["index"]==0})
    require(unresolved == ["n12_v0113_stock_dispatch", "n12_v0113_stock_timer_clear"],
            "Unexpected unresolved compiler or stock dependency: "+str(unresolved))
    alternatives=[]
    for start in (0x20003000,0x20003800,0x20004000,0x20004800,0x20005000):
        _,_,end=plan(sections,FLASH_START,FLASH_END,start,RAM_END)
        alternatives.append(dict(start=hex(start),end=hex(end),
                                 refs=word_refs(words,start,end)))
    # Aligned raw-word candidates include non-pointer coincidences and miss computed accesses.
    return dict(stockSHA256=STOCK_SHA, objectSHA256=sha(elf),
                stockAppEnd=APP_END, stockInitialSP=RAM_STOCK_END,
                flash=dict(start=FLASH_START,end=flash,bytes=flash-FLASH_START,
                           candidateLimit=FLASH_END, allFFWholePages=len(whole_pages),
                           alignedWordRefs=word_refs(words,FLASH_START,flash)),
                ram=dict(start=RAM_START,end=ram,bytes=ram-RAM_START,
                         candidateLimit=RAM_END,alignedWordRefs=word_refs(words,RAM_START,ram)),
                sections=entries, bridgeRangeChecks=checks,
                unresolvedSymbols=unresolved, ramAlternatives=alternatives,
                placementApproved=False, deploymentApproved=False,
                limitations=["Dry-run section packing only; no linker relocations or veneers applied",
                             "Reference FF and aligned word scans do not establish ownership",
                             "Upper SRAM capacity, computed accesses, live stack, startup and restore remain unqualified"])

def self_test():
    def sec(i, size, flags, kind=1, alignment=4):
        return dict(index=i,name=str(i),size=size,flags=flags,type=kind,align=alignment)
    s = [sec(1,3,6),sec(2,5,2,alignment=8),sec(3,7,3),sec(4,13,3,8,8)]
    entries,f,r = plan(s,0x1000,0x1100,0x2000,0x2100)
    assert [x["address"] for x in entries] == [0x1000,0x1008,0x2000,0x2008]
    assert entries[2]["loadAddress"] == 0x1010 and f == 0x1017 and r == 0x2015
    for bad in [lambda:plan(s,0x1000,0x1016,0x2000,0x2100),
                lambda:plan(s,0x1000,0x1100,0x2000,0x2014),
                lambda:plan([sec(1,2,7)],0,32,0,32),
                lambda:plan([sec(1,2,2,8)],0,32,0,32),
                lambda:plan([sec(1,2,2,alignment=3)],0,32,0,32),
                lambda:parse_elf(b"bad")]:
        try:
            bad()
        except ValueError:
            pass
        else:
            raise AssertionError("invalid layout accepted")
    assert thumb_reachable(0x1000,0x1005)
    assert not thumb_reachable(0x1000,0x1001004)
    print("V0113 placement: alignment, initialized load bytes, bounds, flags and branch range passed")

if __name__ == "__main__":
    if sys.argv[1:] == ["--self-test"]:
        self_test()
    elif len(sys.argv) == 3:
        print(json.dumps(report(Path(sys.argv[1]).read_bytes(),Path(sys.argv[2]).read_bytes()),indent=2))
    else:
        raise SystemExit("usage: audit_v0113_placement.py object.o stock.bin | --self-test")
