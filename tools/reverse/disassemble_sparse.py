"""Disassemble explicit, contiguous ranges from the sparse research image.
Requires clang and llvm-objdump on PATH. Not a firmware generator."""
import json
import pathlib
import re
import subprocess
import sys
import tempfile

def disassemble(data, address):
    if len(data) % 2 or address % 2:
        raise ValueError("Thumb range must be halfword-aligned")
    with tempfile.TemporaryDirectory() as tmp:
        asm = pathlib.Path(tmp) / "code.s"
        obj = pathlib.Path(tmp) / "code.o"
        asm.write_text(".syntax unified\n.thumb\n.text\n.thumb_func\nentry:\n" +
            "".join(f'.inst.n 0x{int.from_bytes(data[i:i+2], "little"):04x}\n'
                    for i in range(0, len(data), 2)))
        subprocess.run(["clang", "--target=armv7m-none-eabi", "-c", str(asm),
                        "-o", str(obj)], check=True, capture_output=True)
        out = subprocess.run(["llvm-objdump", "-d", "--triple=thumbv7m-none-eabi",
                              f"--adjust-vma={address:#x}", str(obj)],
                             check=True, capture_output=True, text=True).stdout
    return "\n".join(line for line in out.splitlines() if re.match(r"\s*[0-9a-f]+:", line))

def inspect(image, ranges):
    memory = {}
    for seg in image["segments"]:
        for i, b in enumerate(bytes.fromhex(seg["hex"])):
            at = seg["offset"] + i
            if at in memory:
                raise ValueError("overlapping segments")
            memory[at] = b
    result = []
    for name, start, end in ranges:
        if start >= end or any(i not in memory for i in range(start, end)):
            raise ValueError(f"{name}: missing bytes")
        listing = disassemble(bytes(memory[i] for i in range(start, end)),
                              image["flashBase"] + start)
        edges = []
        for line in listing.splitlines():
            m = re.match(r"\s*([0-9a-f]+):\s+(?:[0-9a-f]{4}\s+){1,2}(bl|b\.w)\s+0x([0-9a-f]+)", line)
            if m:
                src, kind, dst = m.groups()
                off = int(dst, 16) - image["flashBase"]
                edges.append({"source": int(src, 16) - image["flashBase"], "kind": kind,
                              "target": off, "targetBytesPresent": off in memory and off+1 in memory})
        result.append({"name": name, "start": start, "end": end, "listing": listing, "edges": edges})
    return result

if __name__ == "__main__":
    image = json.loads(pathlib.Path(sys.argv[1]).read_text())
    ranges = json.loads(pathlib.Path(sys.argv[2]).read_text())
    print(json.dumps(inspect(image, ranges), indent=2))
