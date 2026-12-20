import json,re
from pathlib import Path

# Linked machine-code inventory, not a worst-case stack proof.
functions={}
current=None
for line in Path('ACTIVE_DISASSEMBLY.txt').read_text().splitlines():
    m=re.match(r'^([0-9a-f]+) <([^>]+)>:',line)
    if m:
        current=dict(address=m[1],calls=[],stackInstructions=[],indirectTransfers=[])
        functions[m[2]]=current
        continue
    if current is None:continue
    m=re.match(r'^\s*([0-9a-f]+):\s+(?:[0-9a-f]{4,8}\s+)+([\w.]+)\s*(.*)$',line)
    if not m:continue
    addr,op,args=m.groups()
    if op in ('bl','bl.w','blx','blx.w','b.w','b'):
        target=re.match(r'([0-9a-f]+)\s*(?:<([^>]+)>)?',args)
        if target:
            dest=int(target[1],16)
            if op.startswith('bl') or not (0x08008000<=dest<0x08009800):
                current['calls'].append(dict(site=addr,target=target[1],symbol=target[2],external=not 0x08008000<=dest<0x08009800))
        elif op.startswith('bl'):current['indirectTransfers'].append(line.strip())
    if op in ('push','push.w','pop','pop.w','vpush','vpop') or re.search(r'\bsp\b',args):
        current['stackInstructions'].append(line.strip())
    if op in ('bx','bx.w') and args.strip()!='lr':current['indirectTransfers'].append(line.strip())
assert functions
roots=['n12_v0113_bridge','n12_v0113_timer_bridge','n12_trial_startup_bridge','n12_trial_foreground_bridge','n12_trial_rx_bridge','n12_key_tx_bridge']
assert all(n in functions for n in roots)
report=dict(deploymentApproved=False,completeCallGraph=False,stockCalleesIncluded=False,irqNestingIncluded=False,roots=roots,functions=functions)
Path('ACTIVE_STACK_MACHINE_INVENTORY.json').write_text(json.dumps(report,indent=2))
print('Linked stack inventory:',len(functions),'symbols;',sum(len(v['stackInstructions']) for v in functions.values()),'SP-related instructions')
