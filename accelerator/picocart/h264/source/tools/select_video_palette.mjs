import {selectPalette} from '../web/picocart-video/dist/palette.mjs';
import fs from 'node:fs';
process.stdout.write(selectPalette(new Uint8Array(fs.readFileSync(0))));
