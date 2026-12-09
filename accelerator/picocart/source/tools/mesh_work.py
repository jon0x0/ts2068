from pathlib import Path
p=Path('firmware/terrain_mesh.inc');s=p.read_text().replace('  for(int x=x0;x<=x1;x++){','  for(int x=x0;x<=x1;x++){\n   TIMING_WORK(1);',1).replace('  for(unsigned col=0;col<65;col++){','  for(unsigned col=0;col<65;col++){\n   TIMING_WORK(8);',1);p.write_text(s)
p=Path('tests/test_frame_loop.js');s=p.read_text().replace("headers:{get:name=>({'X-Timing-render-ms'", "headers:{get:name=>name==='X-Timing-calibrated'?(payload.quality===3?'0':'1'):({'X-Timing-render-ms'")
s=s.replace(" assert.equal(context.gamepadKeys(),0);", " quality.value='3';quality.onchange();resolveFetch();await settle();now+=40;animation(now);assert.equal(requests,7);resolveFetch();await settle();assert.equal(draws,4,'Uncalibrated mesh preview must not use ray timing');assert(stats.textContent.includes('uncalibrated'));\n assert.equal(context.gamepadKeys(),0);")
p.write_text(s)
