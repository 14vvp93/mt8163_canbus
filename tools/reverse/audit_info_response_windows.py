"""Compare INFO command/response windows from archived captures, no CAN writes."""
import csv, gzip, pathlib, datetime, bisect, collections
for path in sorted(pathlib.Path('research/captures').glob('*.csv*')):
    op = gzip.open if path.suffix == '.gz' else open
    with op(path, 'rt', encoding='utf-8-sig') as f:
        rows = [r for r in csv.DictReader(f) if r.get('kind','frame') == 'frame']
    if not rows: continue
    def time(r):
        return int(r['device_us'])/1e6 if r.get('device_us') else datetime.datetime.fromisoformat(r['host_utc']).timestamp()
    t0 = time(rows[0])
    frames = [(time(r)-t0,r['id_hex'].upper().lstrip('0'),r['data_hex'].upper().replace(' ','')) for r in rows]
    frames.sort(key=lambda r:r[0])
    times = [r[0] for r in frames]
    cmd = [r for r in frames if r[1]=='28F' and len(r[2])==16]
    print('\nCAPTURE',path.name)
    prev = None
    for t,k,p in cmd:
        high = bool(int(p[8:10],16)&24)
        if high and not prev:
            a=bisect.bisect_left(times,t-.65); b=bisect.bisect_right(times,t+.65)
            print('PRESS',round(t,6),p)
            last={}
            for ts,ident,data in frames[a:b]:
                if ident in ('28F','290','291','292','400','401','501','511','50C','433','285') and (ident=='28F' or last.get(ident)!=data):
                    print(round((ts-t)*1000,3),ident,data)
                    last[ident]=data
        prev=high
