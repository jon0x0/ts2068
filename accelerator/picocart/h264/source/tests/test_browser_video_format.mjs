import fs from 'node:fs';import assert from 'node:assert/strict';
import {stream,launcher,packageTapes,accessUnits,hdmiQuantizer,standardECMPalette} from '../web/picocart-video/dist/format.mjs';
const base='web/picocart-video/dist/assets/',templates=JSON.parse(fs.readFileSync(base+'templates.json'));
for(const clip of ['starwars','bttf3','starwars-full','bttf3-full','hdmi/starwars','hdmi/bttf3','standard/starwars','standard/bttf3']){
 const dir=(clip.startsWith('standard/')?'build/video-standard-ecm/'+clip.slice(9):clip.startsWith('hdmi/')?'build/video-hdmi/'+clip.slice(5):'build/picocart-video-v03/'+clip)+'/',title=fs.existsSync(dir+'title.txt')?fs.readFileSync(dir+'title.txt','utf8').trim():'STAR WARS OPENING BATTLE',m=JSON.parse(fs.readFileSync(dir+'manifest.json')),data=new Uint8Array(fs.readFileSync(dir+'movie.pcv')),palette=new Uint8Array(fs.readFileSync(dir+'palette.bin')),units=[];let p=32;while(p<data.length){const n=data[p]|data[p+1]<<8;p+=2;units.push(data.subarray(p,p+n));p+=n;}
 assert.deepEqual(accessUnits(new Uint8Array(fs.readFileSync(dir+'movie.h264'))).map(x=>Buffer.from(x)),units.map(x=>Buffer.from(x)));
 assert.deepEqual(stream(units,m.width,m.height,m.target_fps),data);
 const hdmi=m.output_mode==='hdmi256';if(hdmi)assert.deepEqual(hdmiQuantizer(m.hdmi_gamma),palette);
 const standard=m.output_mode==='ecm-standard';if(standard)assert.deepEqual(standardECMPalette(),palette);
 const meta=templates.profiles[`${m.width}x${m.height}${standard?'-ecm-standard':hdmi?'-hdmi256':''}`].players[String(m.directory.length)],start=launcher(new Uint8Array(fs.readFileSync(base+meta.file)),meta,{pages:m.sram_pages,frames:m.frames,fps:m.target_fps,directory:m.directory,palette,title});
 const files=packageTapes(data,start,m.directory);for(const [name,bytes] of Object.entries(files))assert.deepEqual(Buffer.from(bytes),fs.readFileSync(dir+'sdcard/'+name.replace('TSPICO/','')),name);
 console.log(clip+': browser PCV1, START and all data TAPs byte-identical to Python/Pasmo: PASS');
}
