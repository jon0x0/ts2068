from pathlib import Path
p=Path('emulator/rp2350_runner/src/main.rs');s=p.read_text();s=s.replace('let mut tail=std::collections::VecDeque::new();let mut after_copy=false;','')
a=s.index('  if function=="present_frame"&&');b=s.index('  emu.step().map_err',a);s=s[:a]+s[b:]
a=s.index('if core.has_pending_fault()');b=s.index('return Err(',a);s=s[:a]+s[a:b].split('{')[0]+'{'+s[b:]
s=s.replace('  let mut diagnostic=read_ram(&mut emu,palette,64);diagnostic.extend(read_ram(&mut emu,frame,12288));\n  fs::write(format!("{root}/build/cycle-render-only.ecm"),diagnostic).map_err(|e|e.to_string())?;\n','')
s=s.replace('.step_quantum(1).build().map_err','.step_quantum(64).build().map_err',1).replace('\\"quantum\\":1','\\"quantum\\":64');p.write_text(s)
p=Path('emulator/serve.py');s=p.read_text();s=s.replace('import argparse, subprocess, threading, json, time, struct, socket','import argparse, subprocess, threading, json, time, struct, socket, shutil')
s=s.replace('from timing import TimingModel','from cycle_engine import CycleEngine')
s=s.replace("parser.add_argument('--timing-profile',default=None)","node_candidate=Path.home()/'.cache/codex-runtimes/codex-primary-runtime/dependencies/node/bin/node.exe'\nparser.add_argument('--node',default=str(node_candidate) if node_candidate.exists() else shutil.which('node'))")
s=s.replace('timing=TimingModel(args.timing_profile)','cycle_engine=None')
a=s.index('            with lock:\n');b=s.index('            self.send_response(200)',a)
s=s[:a]+'''            mode=req.get('timing','cycles')
            with lock:
                if mode=='cycles':
                    global cycle_engine
                    if cycle_engine is None:cycle_engine=CycleEngine(ROOT,args.wsl,args.node)
                    data,estimate=cycle_engine.frame(keys,quality)
                elif mode=='desktop':
                    process.stdin.write(f'{keys} {dt} {quality}\\n'.encode());process.stdin.flush();data=read_exact(12356);read_exact(12)
                    render=struct.unpack_from('<I',data,12352)[0]/1000
                    estimate={'render_ms':render,'transfer_ms':0,'frame_ms':max(1,render),'present_ms':0}
                else:raise ValueError('Unknown timing mode')
''' +s[b:]
s=s.replace("self.send_header('X-Timing-calibrated','0' if quality>=3 else '1')","self.send_header('X-Timing-kind',mode)")
s=s.replace('(hardware timing model by default; desktop mode available)','(execution-cycle timing by default; desktop preview available)')
s=s.replace('finally:process.terminate()', 'finally:\n    process.terminate()\n    if cycle_engine is not None:cycle_engine.close()')
p.write_text(s)
p=Path('emulator/index.html');s=p.read_text(encoding='utf-8');a=s.index('<p>');b=s.index('</p>',a)+4;s=s[:a]+'''<p>Execution-cycle mode runs the deployed ARM firmware renderer/compiler and the actual Z80 drawing code. Timing comes from modeled RP2350 cycles at 150 MHz and Z80 T-states at 3.528 MHz, with pipeline overlap. No hardware-speed calibration is applied.</p>'''+s[b:]
a=s.index('<select id="timing">');b=s.index('</select>',a)+9;s=s[:a]+'''<select id="timing"><option value="cycles">Execution-cycle model</option><option value="desktop">Desktop preview</option></select>'''+s[b:]
s=s.replace('Ready — hardware timing','Ready — execution-cycle mode')
a=s.index('<p>The mesh renderer');b=s.index('<script>',a);s=s[:a]+'''<p>The cycle model currently runs the graphics and compiler routines on one emulated RP2350 core, not the complete board boot. SRAM/XIP contention, the bus-serving core, display contention and host-loop overhead are not fully modeled. Results are model estimates, not certified hardware fps. Hardware measurements are validation, not calibration.</p>
<p>The host may emulate slower than the modeled hardware. Flight advances by virtual RP2350 time; the statistics distinguish modeled fps from host display fps. The firmware's R/B/F timer HUD reads zero in this function-level harness; use the cycle statistics below.</p>
<p>Each image contains two 6144-byte display files plus a 64-entry palette. Desktop preview retains the native host renderer for comparison.</p>
''' +s[b:]
s=s.replace("const hardware=timingMode()==='hardware',dt=clientDt(start,hardware);","const mode=timingMode(),hardware=mode==='cycles',dt=clientDt(start,hardware);")
s=s.replace("quality:+document.querySelector('#quality').value})", "quality:+document.querySelector('#quality').value,timing:mode})")
s=s.replace("const calibrated=response.headers.get('X-Timing-calibrated')!=='0',paced=hardware&&calibrated;", "const calibrated=true,paced=hardware;\n  if(hardware&&response.headers.get('X-Timing-kind')!=='cycles')throw Error('Execution-cycle backend unavailable; restart the updated server');\n  const present=header('present-ms');")
s=s.replace('calibrated,render,transfer,frame,start','calibrated,render,present,transfer,frame,start')
a=s.index(' stats.textContent=p.hardware?');b=s.index('\n // No overlapping',a)
s=s[:a]+''' stats.textContent=p.hardware?`Cycle model: RP ${p.render.toFixed(1)} + compile ${p.present.toFixed(1)} ms · Z80 ${p.transfer.toFixed(1)} ms · ${(1000/p.frame).toFixed(1)} modeled fps · ${(1000/average).toFixed(1)} host fps`:`Desktop render ${(us/1000).toFixed(1)} ms · ${(1000/average).toFixed(1)} fps`;'''+s[b:]
p.write_text(s,encoding='utf-8')
