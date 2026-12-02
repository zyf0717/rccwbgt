import { spawnSync } from 'node:child_process';
import { copyFileSync, mkdirSync } from 'node:fs';
import { fileURLToPath } from 'node:url';

const root = fileURLToPath(new URL('..', import.meta.url));
mkdirSync(new URL('./dist/', import.meta.url), { recursive: true });
const { status, error } = spawnSync(process.env.EMCC ?? 'emcc', [
  '-std=c11', '-O2', '-Iinclude', 'src/rccwbgt.c', 'js/src/wasm.c',
  '--no-entry', '-sMODULARIZE=1', '-sEXPORT_ES6=1', '-sSINGLE_FILE=1',
  '-sENVIRONMENT=web,worker,node', '-sFILESYSTEM=0',
  '-sEXPORTED_FUNCTIONS=_rccwbgt_wasm_calculate', '-sEXPORTED_RUNTIME_METHODS=HEAPF64',
  '-o', 'js/dist/kernel.mjs',
], { cwd: root, stdio: 'inherit' });
if (error) throw error;
if (status !== 0) process.exit(status ?? 1);
for (const file of ['index.mjs', 'index.d.ts']) {
  copyFileSync(new URL('./src/' + file, import.meta.url), new URL('./dist/' + file, import.meta.url));
}
copyFileSync(new URL('../LICENSE', import.meta.url), new URL('./dist/LICENSE', import.meta.url));
