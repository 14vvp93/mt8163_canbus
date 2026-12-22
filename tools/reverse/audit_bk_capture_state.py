"""Read-only owner capture correlation. Host/device timestamps are not mixed."""
import bisect
import collections
import csv
import datetime
import gzip
import hashlib
import io
import pathlib
import statistics

WATCH = ['28F','290','291','292','400','401','433','501','50C','511','285','581','583','58C','591','593']
def read(path):
    raw = gzip.decompress(path.read_bytes()) if path.suffix == '.gz' else path.read_bytes()
    rows = list(csv.DictReader(io.StringIO(raw.decode('utf-8-sig'))))
    markers = [r for r in rows if r.get('kind') == 'marker']
    rows = [r for r in rows if r.get('kind','frame') == 'frame']
    if not rows: raise ValueError(path)
    dev = 'host_utc' not in rows[0]
    def timestamp(r):
        return int(r['device_us'])/1e6 if dev else datetime.datetime.fromisoformat(r['host_utc']).timestamp()
    t0 = timestamp(rows[0])
    groups = collections.defaultdict(list)
    for r in rows:
        groups[r['id_hex'].upper().lstrip('0')].append((timestamp(r)-t0, r['data_hex'].upper()))
    seq = 'seq' if dev else 'sequence'
    gaps = sum(int(b[seq]) != int(a[seq])+1 for a,b in zip(rows,rows[1:]))
    print('\nCAPTURE',path.name,'sha',hashlib.sha256(raw).hexdigest(),'frames',len(rows),'seconds',round(timestamp(rows[-1])-t0,3),'gaps',gaps,'device',dev)
    if dev: print('export bus_error_counter',rows[-1].get('bus_errors_at_export'))
    if markers and not dev:
        boundaries = sorted((timestamp(m)-t0, m.get('note','')) for m in markers if m.get('host_utc'))
        boundaries.insert(0, (float('-inf'), 'before first marker'))
        for i, (start, label) in enumerate(boundaries):
            end = boundaries[i+1][0] if i+1 < len(boundaries) else float('inf')
            print('MARKER PHASE', start, end, label)
            for k in WATCH:
                samples = [(t,p) for t,p in groups[k] if start <= t < end]
                if samples:
                    print(k, len(samples), dict(collections.Counter(p for t,p in samples)))
    return groups
def runs(rows):
    out = []
    for t,p in rows:
        if out and out[-1][2] == p:
            out[-1][1] = t
            out[-1][3] += 1
        else: out.append([t,t,p,1])
    return out
def summarize(g):
    for k in WATCH:
        v = g[k]
        if not v: continue
        med = round(statistics.median((b[0]-a[0])*1000 for a,b in zip(v,v[1:])),2) if len(v)>1 else None
        print(k,'n',len(v),'median ms',med,'payloads',dict(collections.Counter(p for t,p in v)))
        if k in ('50C','501','511','401','400','28F'):
            print('runs',k,[[round(a,3),round(b,3),p,n] for a,b,p,n in runs(v)[:100]])
    # For every 501/511/50C sample, correlate nearest preceding and following
    # counterpart; no physical sender inference from temporal association.
    for k,j in [('50C','501'),('50C','511'),('501','511')]:
        if not g[k] or not g[j]: continue
        times = [t for t,p in g[j]]
        pairs=collections.Counter()
        deltas=[]
        for t,p in g[k]:
            i=bisect.bisect_left(times,t)
            choices=[z for z in (i-1,i) if 0<=z<len(times)]
            z=min(choices,key=lambda x:abs(times[x]-t))
            pairs[(p,g[j][z][1])]+=1
            deltas.append((times[z]-t)*1000)
        print('nearest',k,j,'pairs',dict(pairs),'signed ms median',round(statistics.median(deltas),2),'abs ms median',round(statistics.median(map(abs,deltas)),2))
    # A menu can only be inferred from the 28F control byte; it is not a confirmed LCD mode.
    for k in ('501','50C','511'):
        bystate=collections.Counter()
        t28=[t for t,p in g['28F']]
        for t,p in g[k]:
            i=bisect.bisect_right(t28,t)-1
            state=g['28F'][i][1][8:10] if i>=0 else '?'
            bystate[(state,p)]+=1
        if bystate: print('prior 28F',k,dict(bystate))
    # 28F-to-next LCD group phase (host batching can distort near-zero intervals).
    for k in ('290','291','292'):
        times=[t for t,p in g[k]]
        deltas=[]
        for t,p in g['28F']:
            i=bisect.bisect_left(times,t)
            if i < len(times): deltas.append((times[i]-t)*1000)
        if deltas: print('28F -> next',k,'median ms',round(statistics.median(deltas),2),'within 20 ms',sum(x<=20 for x in deltas),'of',len(deltas))
    for a,b,p,n in runs(g['28F']):
        if p[8:10] not in ('28','30','A8','B0'): continue
        history=[(round(t-a,3),v) for t,_,v,_ in runs(g['401']) if a-.05<=t<=b+.4]
        print('press',round(a,3),round(b-a,3),p,n,'401 changes',history)
for path in sorted(pathlib.Path('research/captures').glob('*.csv*')):
    g = read(path)
    summarize(g)
    print('STARTUP first observed frames (not necessarily electrical startup)')
    for k in WATCH:
        print(k, [(round(t,6),p) for t,p in g[k][:5]])
    print('RADIO transition counts', {p:sum(v.replace(' ','')==p for _,v in g['50C']) for p in ('0C0100','010200','110200')})
    print('STARTUP changes first 15s')
    for k in ('285','28F','401','400','501','50C','511','58C'):
        print(k, [(round(a,6),p,n) for a,b,p,n in runs(g[k]) if a<=15])
    print('FIRST 28F and preceding 401', [(round(t,6),p) for t,p in g['401'] if g['28F'] and t<g['28F'][0][0]][-10:])
    print('400 changes', [(round(a,6),p,n) for a,b,p,n in runs(g['400'])][:100])
