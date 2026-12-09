from pathlib import Path
import statistics,json
result={}
for name in ('aa','reference','fast'):
 b=Path('build/scenarios-'+name+'.bin').read_bytes();assert len(b)==90*12356,(name,len(b))
 values=[int.from_bytes(b[i+12352:i+12356],'little')/1000 for i in range(0,len(b),12356)]
 result[name]={}
 for quality,start in ((1,0),(2,45)):
  v=values[start+3:start+45];result[name][str(quality)]={'median_ms':round(statistics.median(v),2),'p95_ms':round(sorted(v)[int(len(v)*.95)],2)}
print(json.dumps(result,indent=2));Path('build/optimization-benchmark.json').write_text(json.dumps(result,indent=2)+'\n')
