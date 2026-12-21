'use strict';
// Static regression checks for the HTML UI embedded in web_ui.h.
const fs = require('node:fs');
const vm = require('node:vm');
const path = require('node:path');
const root = __dirname;
const htmlHeader = fs.readFileSync(path.join(root, 'firmware/EvilDuck_Open/web_ui.h'), 'utf8');
const ino = fs.readFileSync(path.join(root, 'firmware/EvilDuck_Open/EvilDuck_Open.ino'), 'utf8');
const match = htmlHeader.match(/<script>([\s\S]*?)<\/script>/);
if (!match) throw new Error('Could not find embedded UI script');
new vm.Script(match[1], { filename: 'embedded-web-ui.js' });
const checks = [
  ['status route', /server\.on\("\/api\/status"/.test(ino)],
  ['Wi-Fi visibility route', /server\.on\("\/api\/wifi\/hidden"/.test(ino)],
  ['UI reads AP status field', /d\.apHidden/.test(htmlHeader)],
  ['UI posts to supported AP route', /\/api\/wifi\/hidden\?hidden=/.test(htmlHeader)],
  ['UI reads firmware runningScript field', /s\.runningScript/.test(htmlHeader)],
  ['Stop control is present', /id=\"stopBtn\"/.test(htmlHeader)],
  ['UI calls supported stop endpoint', /api\/stop/.test(htmlHeader)],
  ['firmware registers stop endpoint', /server\.on\(\"\/api\/stop\"/.test(ino)],
  ['no obsolete AP endpoint', !/\/api\/ap(?:['"?])/.test(htmlHeader)],
];
for (const [name, ok] of checks) {
  console.log(`${ok ? 'PASS' : 'FAIL'} ${name}`);
  if (!ok) process.exitCode = 1;
}
