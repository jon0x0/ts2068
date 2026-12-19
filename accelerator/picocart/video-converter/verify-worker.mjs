import createDecoder from './assets/decoder.mjs';
import {accessUnits,renderECM,executeHDMIBand,renderRGB332} from './format.mjs';
self.onmessage=async({data:{h264,palette,width,height,mode='ecm',gamma=1.3}})=>{try{
 const hdmi=mode==='hdmi256',d=await createDecoder();d._pv_begin();d.HEAPU8.set(palette,d._pv_palette());if(d._pv_config(width,height,hdmi?1:0))throw Error('Decoder configuration failed');
 const units=accessUnits(h264);let first;
 for(let i=0;i<units.length;i++){
  d.HEAPU8.set(units[i],d._pv_input());if(d._pv_decode(units[i].length)!==i+1)throw Error(`TinyH264 rejected frame ${i+1}`);if(d._pv_used()>d._pv_capacity())throw Error('Decoder memory budget exceeded');
  if(mode==='ecm-standard'){d._pv_publish();if(d.HEAPU8.subarray(d._pv_frame()+6144,d._pv_frame()+12288).some(a=>a&128))throw Error('Standard ECM produced FLASH attributes');}
  if(!i){if(hdmi){const page=new Uint8Array(98304);for(let band=0;band<18;band++){if(d._pv_hdmi_band(band))throw Error('HDMI band generation failed');d._pv_publish();executeHDMIBand(d.HEAPU8.subarray(d._pv_frame(),d._pv_frame()+12288),band,page);}first=renderRGB332(page,gamma);}else{d._pv_publish();first=renderECM(d.HEAPU8.subarray(d._pv_frame(),d._pv_frame()+12288),palette);}}
  if(i%25===0)self.postMessage({progress:(i+1)/units.length});
 }self.postMessage({done:true,frames:units.length,rgba:first,width:hdmi?512:256},[first.buffer]);
}catch(e){self.postMessage({error:e.message});}};
