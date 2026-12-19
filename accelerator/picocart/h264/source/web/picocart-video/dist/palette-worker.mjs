import {selectPalette} from './palette.mjs';
self.onmessage=({data})=>{try{const palette=selectPalette(data);self.postMessage({palette},[palette.buffer]);}catch(e){self.postMessage({error:e.message});}};
