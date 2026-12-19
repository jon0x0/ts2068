import {CAPACITY,ascii,accessUnits,stream,selectPalette,launcher,packageTapes} from './format.mjs';
const $=id=>document.getElementById(id);let ff,verifier,busy=false,downloadURL,sourceURL,runID=0;
function status(text,progress){$('status').textContent=text;if(progress!==undefined){$('progress').hidden=false;$('progress').value=progress;}}
function log(text){$('log').textContent=($('log').textContent+'\n'+text).slice(-15000);}
function cleanName(name){return name.replace(/\.[^.]+$/,'').toUpperCase().replace(/[^A-Z0-9_]/g,'').slice(0,8)||'MYVIDEO';}
$('file').addEventListener('change',()=>{const f=$('file').files[0];$('convert').disabled=!f;if(f){$('filename').textContent=f.name;$('title').value=f.name.replace(/\.[^.]+$/,'').slice(0,32);$('folder').value=cleanName(f.name);updateCommands();}});
function updateCommands(){$('commands').textContent=`SAVE "tpi:cd /${$('folder').value}"\nLOAD "tpi:START.TAP"\nLOAD ""`;}
$('folder').addEventListener('input',()=>{$('folder').value=$('folder').value.toUpperCase();updateCommands();});
$('size').addEventListener('change',()=>{$('fps').value=$('size').value==='128x96'?'10':'6';});
function stop(){runID++;ff?.terminate();verifier?.terminate();ff=null;verifier=null;busy=false;$('cancel').hidden=true;$('convert').disabled=!$('file').files[0];$('progress').hidden=true;}
$('cancel').onclick=()=>{stop();status('Conversion cancelled. You can choose another clip.');};
async function exec(args){const code=await ff.exec(['-hide_banner','-loglevel','warning',...args]);if(code!==0)throw Error('FFmpeg could not convert this video. Check the conversion log.');}
async function fetchBytes(url){const r=await fetch(url);if(!r.ok)throw Error('Could not load '+url);return new Uint8Array(await r.arrayBuffer());}
function validate(h264,palette,width,height,id){return new Promise((resolve,reject)=>{verifier=new Worker(new URL('./verify-worker.mjs',import.meta.url),{type:'module'});verifier.onerror=e=>reject(Error(e.message));verifier.onmessage=({data})=>{if(id!==runID)return;if(data.error)reject(Error(data.error));else if(data.done){verifier.terminate();verifier=null;resolve(data);}else status('Checking every frame with TinyH264… '+Math.round(data.progress*100)+'%',.55+data.progress*.4);};verifier.postMessage({h264,palette,width,height});});}
function optimizePalette(samples){return new Promise((resolve,reject)=>{verifier=new Worker(new URL('./palette-worker.mjs',import.meta.url),{type:'module'});verifier.onerror=e=>reject(Error(e.message));verifier.onmessage=({data})=>{verifier.terminate();verifier=null;if(data.error)reject(Error(data.error));else resolve(data.palette);};verifier.postMessage(samples,[samples.buffer]);});}
function zip(files){return new Promise((resolve,reject)=>fflate.zip(files,{level:6},(err,data)=>err?reject(err):resolve(data)));}
async function sha(data){return [...new Uint8Array(await crypto.subtle.digest('SHA-256',data))].map(n=>n.toString(16).padStart(2,'0')).join('');}
$('form').addEventListener('submit',async e=>{e.preventDefault();if(busy)return;const file=$('file').files[0];if(!file)return;busy=true;const id=++runID;$('convert').disabled=true;$('cancel').hidden=false;$('download').hidden=true;$('result').textContent='';$('log').textContent='';$('status').classList.remove('error');if(downloadURL)URL.revokeObjectURL(downloadURL);
 try{
  const directory=$('folder').value,title=$('title').value,[width,height]=$('size').value.split('x').map(Number),fps=Number($('fps').value),start=Number($('start').value),requested=$('duration').value?Number($('duration').value):null;
  const displayHeight=width===256?192:height,intraOnly=width===256&&height===192,framing=$('fit').value;
  if(!/^[A-Z0-9_]{1,8}$/.test(directory))throw Error('Use a folder name with 1–8 uppercase letters, digits or underscores.');
  status('Loading the local video encoder…',.01);ff=new FFmpegWASM.FFmpeg();ff.on('log',({message})=>log(message));let encoding=false;
  ff.on('progress',({progress})=>{if(encoding)status('Encoding H.264… '+Math.round(Math.max(0,Math.min(1,progress))*100)+'%',.1+Math.max(0,Math.min(1,progress))*.35);});
  await ff.load({coreURL:new URL('./vendor/core/ffmpeg-core.js',location.href).href,wasmURL:new URL('./vendor/core/ffmpeg-core.wasm',location.href).href});
  await ff.createDir('/input');if(!await ff.mount(FFmpegWASM.FFFSType.WORKERFS,{blobs:[{name:'source',data:file}]},'/input'))throw Error('This browser cannot mount a local video file. Try a current desktop Chrome, Edge or Firefox.');
  status('Reading video information…',.06);
  await ff.ffprobe(['-v','error','-show_entries','format=duration:stream=codec_type,duration','-of','json','-o','probe.json','/input/source']);
  const probe=JSON.parse(await ff.readFile('probe.json','utf8'));if(!probe.streams?.some(s=>s.codec_type==='video'))throw Error('This file has no video stream.');
  const sourceDuration=Number(probe.format?.duration)||Number(probe.streams.find(s=>s.codec_type==='video').duration);if(!Number.isFinite(sourceDuration)||sourceDuration<=0)throw Error('Could not determine the video length.');
  if(start>=sourceDuration)throw Error('Start time is beyond the end of the video.');const duration=Math.min(requested??sourceDuration-start,sourceDuration-start);if(!(duration>0))throw Error('Choose a positive clip length.');if(Math.ceil(duration*fps)>65535)throw Error(`This player supports at most 65535 frames. Choose a clip under ${Math.floor(65535/fps)} seconds.`);
  // Reserve framing overhead and a generous encoder margin, then check actual bytes.
  const budgetKbps=(CAPACITY-32-duration*fps*2)*8/duration/1000*.86;let bitrate=Math.min(width===256?192:96,Math.floor(budgetKbps));if(bitrate<8)throw Error('This clip is too long for useful quality in 4 MiB. Set a shorter length.');
  let filter=`fps=${fps},scale=trunc(iw*sar/2)*2:ih:flags=lanczos,setsar=1,scale=${width}:${displayHeight}:force_original_aspect_ratio=${framing==='crop'?'increase':'decrease'}:force_divisible_by=2:flags=lanczos,`+(framing==='crop'?`crop=${width}:${displayHeight}`:`pad=${width}:${displayHeight}:(ow-iw)/2:(oh-ih)/2`)+',setsar=1';
  if(height!==displayHeight)filter+=`,scale=${width}:${height}:flags=area`;
  filter+=',scale=iw:ih:out_color_matrix=bt601:out_range=tv';
  let h264,units,data;encoding=true;
  for(let attempt=0;attempt<3;attempt++){
   log(`Target ${width}x${height}, ${fps} fps cap, ${duration.toFixed(2)} seconds, ${bitrate} kbit/s`);
   await exec(['-ss',String(start),'-i','/input/source','-t',String(duration),'-an','-vf',filter,'-colorspace','smpte170m','-color_range','tv','-pix_fmt','yuv420p','-c:v','libx264','-profile:v','baseline','-level','3.0','-preset','medium','-tune','fastdecode','-b:v',`${bitrate}k`,'-maxrate',`${bitrate}k`,'-bufsize',`${bitrate*2}k`,'-g',String(intraOnly?1:fps*2),'-x264-params','ref=1:bframes=0:cabac=0:weightp=0:8x8dct=0:aud=1:repeat-headers=1:slices=1'+(width===256&&height===96?':subme=0:partitions=none':''),'-f','h264','-y','movie.h264']);
   h264=await ff.readFile('movie.h264');units=accessUnits(h264);const bytes=32+units.reduce((n,u)=>n+u.length+2,0);if(bytes<=CAPACITY&&!units.some(u=>u.length>16384)){data=stream(units,width,height,fps);break;}bitrate=Math.floor(bitrate*Math.min(.8,CAPACITY/bytes*.9));if(bitrate<8)break;
  }
  encoding=false;if(!data)throw Error('The video did not fit the decoder/SRAM budget. Choose a shorter clip.');status('Selecting a ULA+ palette…',.48);
  await exec(['-i','movie.h264','-vf',`fps=${Math.min(1,64/(units.length/fps))}:start_time=0`,'-frames:v','64','-pix_fmt','rgb24','-f','rawvideo','-y','samples.rgb']);
  const palette=await optimizePalette(await ff.readFile('samples.rgb'));await ff.unmount('/input');ff.terminate();ff=null;
  const checked=await validate(h264,palette,width,height,id);if(id!==runID)return;
  $('preview').getContext('2d').putImageData(new ImageData(checked.rgba,256,192),0,0);$('preview-note').textContent=`First decoded frame · all ${units.length.toLocaleString()} frames passed TinyH264 and ECM fitting.`;
  status('Packaging your TAP folder…',.96);const templates=JSON.parse(new TextDecoder().decode(await fetchBytes('assets/templates.json'))),meta=templates.profiles[`${width}x${height}`].players[String(directory.length)],pages=Math.ceil(data.length/8192);
  const startTap=launcher(await fetchBytes('assets/'+meta.file),meta,{pages,frames:units.length,fps,directory,palette,title}),files=packageTapes(data,startTap,directory);
  const manifest={format:'PCV1 / TAP-controlled v0.3',services:'PicoCart Video Services',directory,width,height,display_height:displayHeight,intra_only:intraOnly,framing,loop:true,palette_unique_colors:new Set(palette).size,target_fps:fps,frames:units.length,duration_seconds:units.length/fps,stream_bytes:data.length,sram_pages:pages,tap_parts:Math.ceil(pages/7),bitrate_kbps:bitrate,audio:'silent',validation:'All frames decoded with TinyH264/ECM in WebAssembly',hardware_status:'Physical coexistence and frame rate not verified',sha256:{}};
  for(const [name,bytes] of Object.entries(files))manifest.sha256[name]=await sha(bytes);
  files['manifest.json']=ascii(JSON.stringify(manifest,null,2)+'\n');files['README.txt']=ascii(`PicoCart Video: ${title}\n\nCopy ${directory} from TSPICO/TAP/ into the TAP directory on your TSPico card.\nKeep START.TAP and every PVnn.TAP together in that folder.\n\nUse the shared PicoCart Video Services DCK/APC and bus-yield video UF2 v0.2.2 or later, plus the updated v0.3 shared service.\nThe shared cartridge returns to HOME BASIC. No per-video cartridge is needed.\n\nSAVE "tpi:cd /${directory}"\nLOAD "tpi:START.TAP"\nLOAD ""\n\nPress Y to replace video SRAM. The video loops from SRAM without reloading. SPACE stops and returns to BASIC.\nLoading overwrites video SRAM pages and page 511, including a RAM disk.\nRequires TSPico ROM 2.5+, 4 MiB Megabank and PicoVideo ECM/ULA+.\n${framing==='crop'?'Edges are cropped to fill the screen':'The source aspect ratio is letterboxed'}; audio is omitted.\n${width}x${height}, ${fps} fps cap. Actual hardware playback can be slower.\nIf an error screen appears, record STAGE, CODE, PC and MB identification.\n\nEvery encoded frame passed the same TinyH264 decoder and ECM fit used by\nthe shared service; this is not a physical hardware speed measurement.\n`);
  const archive=await zip(files);if(id!==runID)return;downloadURL=URL.createObjectURL(new Blob([archive],{type:'application/zip'}));$('download').href=downloadURL;$('download').download=directory+'-PicoCart-Video.zip';$('download').hidden=false;$('result').textContent=`${units.length.toLocaleString()} frames · ${(data.length/1048576).toFixed(2)} MiB SRAM · ${Math.ceil(pages/7)} data TAPs + START.TAP · ${bitrate} kbit/s`;status('Ready. Download the ZIP and copy its video folder to TSPico.',1);
 }catch(err){if(id!==runID)return;$('status').classList.add('error');status(err.message||String(err));log(err.stack||String(err));}
 finally{if(id===runID){ff?.terminate();verifier?.terminate();ff=null;verifier=null;busy=false;$('cancel').hidden=true;$('convert').disabled=!$('file').files[0];}}
});
