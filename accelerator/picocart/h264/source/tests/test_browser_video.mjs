import {createRequire} from 'node:module';
import fs from 'node:fs';
import assert from 'node:assert/strict';
import {spawn} from 'node:child_process';
const require=createRequire('C:/Users/Jon/.cache/codex-runtimes/codex-primary-runtime/dependencies/node/node_modules/playwright/package.json');
const {chromium}=require('playwright');
let server;
if(!process.env.VIDEO_URL){
 server=spawn('python',['-m','http.server','8765','--bind','127.0.0.1','--directory','web/picocart-video/dist'],{windowsHide:true,stdio:'ignore'});
 let ready=false;for(let i=0;i<50&&!ready;i++){try{ready=(await fetch('http://127.0.0.1:8765/')).ok;}catch{}if(!ready)await new Promise(r=>setTimeout(r,100));}
 if(!ready){server.kill();throw Error('Local test server did not start');}
}
const browser=await chromium.launch({headless:true,channel:'msedge'});
try{
 const page=await browser.newPage({viewport:{width:1280,height:1000}}),errors=[];
 page.on('pageerror',e=>errors.push(e.message));page.on('console',m=>{if(m.type()==='error')console.log(m.text());});
 await page.goto(process.env.VIDEO_URL||'http://127.0.0.1:8765/');
 await page.screenshot({path:'build/browser-video/desktop.png',fullPage:true});
 await page.locator('#file').setInputFiles(process.env.VIDEO_INPUT||'build/browser-video/test.mp4');
 if(process.env.VIDEO_SIZE)await page.locator('#size').selectOption(process.env.VIDEO_SIZE);
 if(process.env.VIDEO_MODE)await page.locator('#mode').selectOption(process.env.VIDEO_MODE);
 if(process.env.VIDEO_DURATION)await page.locator('#duration').fill(process.env.VIDEO_DURATION);
 if(process.env.VIDEO_FIT)await page.locator('#fit').selectOption(process.env.VIDEO_FIT);
 await page.locator('#folder').fill('TESTVID');await page.locator('#title').fill('BROWSER TEST');
 await page.locator('#convert').click();
 await page.waitForFunction(()=>!document.getElementById('download').hidden||document.getElementById('status').classList.contains('error'),null,{timeout:600000});
 console.log(await page.locator('#status').innerText());console.log(await page.locator('#log').textContent());
 assert.equal(await page.locator('#download').isVisible(),true,'conversion succeeded');
 const download=page.waitForEvent('download');await page.locator('#download').click();await(await download).saveAs('build/browser-video/test.zip');
 await page.screenshot({path:'build/browser-video/complete.png',fullPage:true});
 await page.setViewportSize({width:390,height:844});await page.screenshot({path:'build/browser-video/mobile.png',fullPage:true});
 assert.deepEqual(errors,[]);console.log('Browser encode, every-frame TinyH264 verification, ECM preview and ZIP download: PASS');
}finally{await browser.close();server?.kill();}
