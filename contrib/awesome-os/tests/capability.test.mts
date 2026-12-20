// SPDX-FileCopyrightText: 2026 Vansh Singh Ruhela (rootcoder007)
// SPDX-License-Identifier: GPL-3.0-or-later
/**
 * @file tests/capability.test.mts
 * @description Checks what the build script wrote: the manifest parses, the
 * version is the one in DESCRIPTION, every digest is a real SHA-256, and no two
 * platforms share a digest. A single digest reused across four platforms means
 * three of them were never built.
 */
import assert from 'node:assert/strict';
import { existsSync, readFileSync } from 'node:fs';
import { dirname, join } from 'node:path';
import { test } from 'node:test';
import { fileURLToPath } from 'node:url';

const root = (() => {
  let dir = dirname(fileURLToPath(import.meta.url));
  for (let i = 0; i < 8; i++) {
    if (existsSync(join(dir, 'DESCRIPTION'))) return dir;
    dir = dirname(dir);
  }
  throw new Error('no DESCRIPTION above the test file');
})();
const manifestPath = join(root, 'prebuilt', 'manifest');

const parse = (text: string) => {
  const out: Record<string, string> = {};
  for (const raw of text.split('\n')) {
    const line = raw.trim();
    if (!line || line.startsWith('#')) continue;
    const eq = line.indexOf('=');
    if (eq > 0) out[line.slice(0, eq)] = line.slice(eq + 1);
  }
  return out;
};

test('prebuilt/manifest exists and parses', () => {
  assert.ok(existsSync(manifestPath), 'run scripts/build-native.mts first');
  const m = parse(readFileSync(manifestPath, 'utf8'));
  assert.match(m.version ?? '', /^[0-9]+\.[0-9]+\.[0-9]+$/);
  assert.match(m.source_commit ?? '', /^[0-9a-f]{7,40}$/);
});

test('the manifest version is the package version', () => {
  const m = parse(readFileSync(manifestPath, 'utf8'));
  const v = readFileSync(join(root, 'DESCRIPTION'), 'utf8').match(/^Version:\s*([0-9.]+)/m)?.[1];
  assert.equal(m.version, v, 'manifest and DESCRIPTION disagree');
});

test('every platform digest is a SHA-256 and none is reused', () => {
  const m = parse(readFileSync(manifestPath, 'utf8'));
  const seen = new Map<string, string>();
  const platforms = Object.keys(m).filter((k) => /^(linux|darwin|win32)_[a-z0-9_]+$/.test(k));
  assert.ok(platforms.length > 0, 'no platform digests written');
  for (const p of platforms) {
    assert.match(m[p], /^[0-9a-f]{64}$/, `${p} is not a SHA-256`);
    assert.ok(!seen.has(m[p]), `${p} shares its digest with ${seen.get(m[p])}`);
    seen.set(m[p], p);
  }
});
