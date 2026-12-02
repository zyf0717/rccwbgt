import assert from 'node:assert/strict';
import { spawnSync } from 'node:child_process';
import { readFile } from 'node:fs/promises';
import { createServer } from 'node:http';
import { resolve } from 'node:path';
import { chromium } from 'playwright';

const consumer = resolve(process.argv[2]);
const dist = resolve(consumer, 'node_modules/rccwbgt/dist');
const fixture = await readFile(new URL('../../tests/station.csv', import.meta.url), 'utf8');
const [header, ...rows] = fixture.trim().split(/\r?\n/);
const names = header.split(',').slice(1);
const cases = rows.map((row) => {
  const values = row.split(',').slice(1).map(Number);
  return Object.fromEntries(names.map((name, index) => [name, values[index]]));
});

// Resolve by package name in Node and run the same corpus inside Chromium.
const runCases = async ({ module, inputs }) => {
  const { createRCCWBGT } = await import(module);
  const model = await createRCCWBGT();
  const results = model.calculate_batch(inputs);
  if (results.length !== inputs.length || model.calculate_batch([]).length !== 0) {
    throw new Error('batch length differs');
  }
  const mixed = model.calculate_batch([inputs[1], { ...inputs[0], wind_speed_m_s: NaN }, inputs[0]]);
  if (mixed[0].wbgt_c !== results[1].wbgt_c || mixed[2].wbgt_c !== results[0].wbgt_c) {
    throw new Error('mixed batch order differs');
  }
  const invalid = mixed[1];
  const { status, ...temperatures } = invalid;
  if (status !== 2 || !Object.values(temperatures).every(Number.isNaN)) {
    throw new Error('expected invalid row with NaN temperatures');
  }
  results.forEach((result, i) => {
    const scalar = model.calculate(inputs[i]);
    for (const [key, value] of Object.entries(result)) {
      const expected = key === 'status' ? 0 : inputs[i][key];
      if (value !== scalar[key] || !(Math.abs(value - expected) < 1e-8)) {
        throw new Error(key + ' differed in row ' + i + ': ' + value + ', expected ' + expected);
      }
    }
  });
};

const node = spawnSync(process.execPath, ['--input-type=module', '-e',
  'await (' + runCases.toString() + ')(' +
  JSON.stringify({ module: 'rccwbgt', inputs: cases }) + ');',
], { cwd: consumer, stdio: 'inherit' });
assert.equal(node.status, 0);

const server = createServer(async (request, response) => {
  if (request.url === '/') {
    response.setHeader('Content-Type', 'text/html');
    response.end('<!doctype html><title>rccwbgt package test</title>');
  } else if (['/index.mjs', '/kernel.mjs'].includes(request.url)) {
    response.setHeader('Content-Type', 'text/javascript');
    response.end(await readFile(resolve(dist, request.url.slice(1))));
  } else {
    response.writeHead(404).end();
  }
});
await new Promise((ready) => server.listen(0, '127.0.0.1', ready));
try {
  const browser = await chromium.launch();
  try {
    const page = await browser.newPage();
    await page.goto('http://127.0.0.1:' + server.address().port);
    await page.evaluate(runCases, { module: '/index.mjs', inputs: cases });
  } finally {
    await browser.close();
  }
} finally {
  server.close();
}
