import pathlib, csv, gzip, hashlib, collections as C, statistics as S, datetime as D, io, bisect
out=[]
def emit(*a): out.append(' '.join(map(str,a)))
emit('# SimpleSoft / Raise — exhaustive archived CSV audit')
emit('All repository capture files are included, without assuming adapter identity from traffic. Filename labels are provenance hints; 50C is not a classifier. Host timestamps are not wire timestamps. Missing frames in short/error-heavy captures do not prove absence.')
seen=set()
for f in sorted(pathlib.Path('research/captures').rglob('*.csv*')):
 raw=gzip.decompress(f.read_bytes()) if f.suffix=='.gz' else f.read_bytes()
 sha=hashlib.sha256(raw).hexdigest()
 emit('\n##',f.name,'\nSHA256:',sha)
 if sha in seen: emit('Duplicate bytes; excluded from repeated statistics.'); continue
 seen.add(sha)
 rows=list(csv.DictReader(io.StringIO(raw.decode('utf-8-sig'))))
 frames=[r for r in rows if r.get('kind','frame')=='frame']
 if not frames: emit('No frames'); continue
 dev='host_utc' not in frames[0]
 def ts(r): return int(r['device_us'])/1e6 if dev else D.datetime.fromisoformat(r['host_utc']).timestamp()
 zero=ts(frames[0]); g=C.defaultdict(list); timeline=[]; bad=0
 for r in frames:
  try:
   t=ts(r)-zero; k=format(int(r['id_hex'],16),'03X'); p=bytes.fromhex(r['data_hex']).hex().upper()
   if len(p)>16: raise ValueError('DLC')
   g[k].append((t,p)); timeline.append((t,k,p))
  except (ValueError,KeyError): bad+=1
 emit('Frames:',len(frames),'parsed:',len(timeline),'invalid:',bad,'clock:', 'device' if dev else 'host','duration:',round(ts(frames[-1])-zero,6),'s')
 emit('Nonmonotonic timestamps:',sum(b[0]<a[0] for a,b in zip(timeline,timeline[1:])))
 seq='seq' if dev else 'sequence'
 emit('Sequence discontinuities:',sum(int(b[seq])!=int(a[seq])+1 for a,b in zip(frames,frames[1:]) if a.get(seq) and b.get(seq)))
 emit('Export error counter:',frames[-1].get('bus_errors_at_export','not supplied'))
 emit('\n### Every ID: payload frequencies and interval distribution')
 for k,v in sorted(g.items()):
  dt=sorted((b[0]-a[0])*1000 for a,b in zip(v,v[1:]))
  stats=[round(dt[0],3),round(dt[len(dt)//20],3),round(S.median(dt),3),round(dt[min(len(dt)-1,len(dt)*95//100)],3),round(dt[-1],3)] if dt else []
  emit('\n- ',k,'count',len(v),'min/p05/median/p95/max ms',stats,'DLCs',dict(C.Counter(len(p)//2 for t,p in v)))
  emit('  - Payload counts:',dict(C.Counter(p for t,p in v)))
  for i in range(max(len(p)//2 for t,p in v)):
   vals=[int(p[2*i:2*i+2],16) for t,p in v if len(p)>=2*i+2]
   emit('  - D'+str(i), 'values',dict(sorted(C.Counter(vals).items())))
 emit('\n### First 15 seconds: ordered control and power transitions')
 watch={'28F','400','401','285','501','50C','511','58C','581','583','591','593'}
 prev={}
 for t,k,p in timeline:
  if k in watch and t<=15 and prev.get(k)!=p: emit(round(t,6),k,p);prev[k]=p
 emit('\n### Radio startup payload counts',dict(C.Counter(p for t,p in g['50C'])))
 emit('\n### All manual markers')
 for r in rows:
  if r.get('kind')=='marker': emit(round(ts(r)-zero,6) if r.get('host_utc') or r.get('device_us') else '?',r.get('note',''))
 emit('\n### Every INFO/CLOCK burst with preceding and following control, feedback and trip data')
 v=g['28F']; i=0
 while i<len(v):
  t,p=v[i]
  if p[8:10] not in ('28','A8','30','B0'): i+=1;continue
  j=i+1
  while j<len(v) and v[j][1]==p:j+=1
  end=v[j-1][0]
  emit('\n- Burst',round(t,6),round(end,6),'frames',j-i,p,'prior',v[i-1] if i else None,'release',v[j] if j<len(v) else None)
  for k in ('285','401','400','501','50C','511','290','291','292'):
   w=g[k]; times=[x[0] for x in w]
   if times!=sorted(times): emit(k,'nonmonotonic; correlation skipped');continue
   a=max(0,bisect.bisect_left(times,t-.25)-1);b=bisect.bisect_right(times,end+.5)
   emit('  -',k,[(round(x-t,6),p) for x,p in w[a:b]])
  i=j
 emit('\n### LCD grouping and power correlations')
 for a,b in [('28F','290'),('28F','291'),('28F','292'),('50C','501'),('50C','511'),('501','511')]:
  times=[t for t,p in g[b]]
  if not times or times!=sorted(times):continue
  d=[];pairs=C.Counter()
  for t,p in g[a]:
   i=bisect.bisect_left(times,t); z=min((x for x in (i-1,i) if 0<=x<len(times)),key=lambda x:abs(times[x]-t))
   d.append((times[z]-t)*1000);pairs[(p,g[b][z][1])]+=1
  if d:emit(a,b,'nearest signed median ms',round(S.median(d),3),'absolute median',round(S.median(map(abs,d)),3),'pairs',dict(pairs))
emit('\n## Interpretation limits\nCAN IDs do not identify physical senders. 401 and 400 correlations do not prove command acceptance. A long INFO rounding the clock is consistent with SET semantics; short INFO failure remains unresolved. BL radio transitions are experimental, not established BK requirements. No new CAN injection or firmware change in this audit.')
pathlib.Path('SIMPLESOFT_CSV_FULL_REPORT.md').write_text('\n'.join(out)+'\n')
print('Unique archived captures:',len(seen),'report lines:',len(out))
assert seen, 'No archived CSV files found'
