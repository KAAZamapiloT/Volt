import assert from 'node:assert/strict';
import { existsSync, readFileSync } from 'node:fs';

const root = new URL('../', import.meta.url);
const docs = new URL('docs/', root);
const html = readFileSync(new URL('index.html', docs), 'utf8');
const css = readFileSync(new URL('style.css', docs), 'utf8');
const snapshot = JSON.parse(readFileSync(new URL('voltTelemetryData.json', docs), 'utf8'));

// Check fragments, including the SVG references and the original chapter permalinks.
const ids = new Set();
for (const [, id] of html.matchAll(/\sid="([^"]+)"/g)) {
  assert(!ids.has(id), 'Duplicate id ' + id);
  ids.add(id);
}
for (const [, url] of html.matchAll(/\s(?:href|src)="([^"]+)"/g)) {
  if (url.startsWith('#')) assert(ids.has(url.slice(1)), 'Broken fragment ' + url);
  else if (!url.startsWith('https://')) assert(existsSync(new URL(url, docs)), 'Missing asset ' + url);
}
for (const [, asset] of css.matchAll(/url\(["']?([^"')]+)["']?\)/g)) {
  if (!asset.startsWith('data:') && !asset.startsWith('https://')) {
    assert(existsSync(new URL(asset, docs)), 'Missing stylesheet asset ' + asset);
  }
}
const pages = [...html.matchAll(/<article id="([^"]+)"/g)].map(m => m[1]);
for (const id of ['quick-start', ...Array.from({length: 9}, (_, i) => 'chapter-0' + (i + 1))]) {
  assert(pages.includes(id), 'Missing chapter ' + id);
}
const nav = html.match(/<nav aria-label="Documentation">([\s\S]+?)<\/nav>/)?.[1] ?? '';
assert.deepEqual([...nav.matchAll(/<a href="#([^"]+)"/g)].map(m => m[1]), pages, 'Sidebar and page order differ');

// The table remains readable offline and without JS. Match it against the download.
const escapeHTML = s => s.replaceAll('&', '&amp;').replaceAll('<', '&lt;').replaceAll('>', '&gt;');
const rows = [];
const groups = [];
for (const [, group, body] of html.matchAll(/<tbody data-group="([^"]+)">([\s\S]*?)<\/tbody>/g)) {
  groups.push(group);
  for (const [, name, cells] of body.matchAll(/<th scope="row">([^<]+)<\/th>(.*?)<\/tr>/g)) {
    rows.push([group, name, ...Array.from(cells.matchAll(/<td>([^<]+)<\/td>/g), m => m[1])]);
  }
}
const expected = snapshot.benchmarks.map(b => [
  escapeHTML(b.category), escapeHTML(b.name),
  ...[b.p50_ns, b.p99_ns, b.mops_per_sec, b.gib_per_sec].map(n => n.toFixed(2)),
  String(b.checksum)
]);
assert(expected.length > 0, 'Empty benchmark snapshot');
assert.deepEqual(rows, expected, 'Benchmark table differs from the JSON download');
assert.deepEqual([...html.matchAll(/<option>([^<]+)<\/option>/g)].map(m => m[1]), groups, 'Workload filters differ');
assert(html.includes('/tree/' + snapshot.meta.source_revision + '"'), 'Check the benchmark revision link');
console.log('Verified ' + pages.length + ' pages, internal links, assets and ' + rows.length + ' benchmark rows.');
