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
const names = header.split(',').slice(2);
const cases = {};
for (const row of rows) {
  const [, model, ...raw] = row.split(',');
  const values = Object.fromEntries(names.map((name, index) => [name, Number(raw[index])]));
  (cases[model] ??= []).push(values);
}

// Resolve by package name in Node and run the same corpus inside Chromium.
const runCases = async ({ module, cases }) => {
  const { createRCCWBGT } = await import(module);
  const kernel = await createRCCWBGT();
  for (const model of ['RCCD167L', 'RCCD207', 'RCC-NWS']) {
    const inputs = cases[model];
    const results = kernel.calculate_batch(inputs, model);
    if (results.length !== inputs.length || kernel.calculate_batch([], model).length !== 0) {
      throw new Error('batch length differs for ' + model);
    }
    const calm = kernel.calculate({ ...inputs[0], wind_speed_m_s: 0 }, model);
    if (calm.status !== (model === 'RCC-NWS' ? 0 : 2)) {
      throw new Error('unexpected calm-wind status for ' + model);
    }
    const invalidInput = { ...inputs[0], wind_speed_m_s: NaN };
    const [first, invalid, last] = kernel.calculate_batch([inputs[1], invalidInput, inputs[0]], model);
    if (first.wbgt_c !== results[1].wbgt_c || last.wbgt_c !== results[0].wbgt_c) {
      throw new Error('mixed batch order differs for ' + model);
    }
    const { status, ...temperatures } = invalid;
    if (status !== 2 || !Object.values(temperatures).every(Number.isNaN)) {
      throw new Error('expected invalid row with NaN temperatures');
    }
    results.forEach((result, i) => {
      const scalar = kernel.calculate(inputs[i], model);
      for (const [key, value] of Object.entries(result)) {
        const expected = key === 'status' ? 0 : inputs[i][key];
        if (value !== scalar[key] || !(Math.abs(value - expected) < 1e-8)) {
          throw new Error(model + ' ' + key + ' differed in row ' + i + ': ' + value + ', expected ' + expected);
        }
      }
    });

    if (model === 'RCCD167L'
        && (JSON.stringify(kernel.calculate_batch(inputs)) !== JSON.stringify(results)
            || JSON.stringify(kernel.calculate(inputs[0])) !== JSON.stringify(results[0]))) {
      throw new Error('default model differs from explicit RCCD167L');
    }
  }

  for (const call of [
    () => kernel.calculate(cases.RCCD167L[0], 'RCCD'),
    () => kernel.calculate_batch([], 'RCCD'),
  ]) {
    try {
      call();
    } catch (error) {
      if (error instanceof RangeError) continue;
      throw error;
    }
    throw new Error('unknown model was accepted');
  }
};

const node = spawnSync(process.execPath, ['--input-type=module', '-e',
  'await (' + runCases.toString() + ')(' +
  JSON.stringify({ module: 'rccwbgt', cases }) + ');',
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
    await page.evaluate(runCases, { module: '/index.mjs', cases });
  } finally {
    await browser.close();
  }
} finally {
  server.close();
}
