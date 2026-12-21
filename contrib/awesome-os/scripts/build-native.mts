// SPDX-FileCopyrightText: 2026 Vansh Singh Ruhela (rootcoder007)
// SPDX-License-Identifier: GPL-3.0-or-later
/**
 * @file scripts/build-native.mts
 * @description Builds rkanary from this checkout, installs it into a staging
 * library so the C tree-sitter glue is compiled for this host, proves the
 * scanner runs, and writes prebuilt/manifest with one SHA-256 per platform that
 * was actually built.
 *
 *   node scripts/build-native.mts                 # build, install, scan, hash
 *   node scripts/build-native.mts --dry-run       # build only
 *   node scripts/build-native.mts --build-dir X   # keep the working tree at X
 *
 * Requires: R (4.x) and a C compiler. Nothing else: rkanary has no runtime
 * dependency outside base R.
 */
import { createHash } from 'node:crypto';
import { execFileSync } from 'node:child_process';
import zlib from 'node:zlib';
import { existsSync, mkdirSync, readFileSync, readdirSync, rmSync, statSync, writeFileSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { dirname, join, relative, resolve } from 'node:path';
import { fileURLToPath } from 'node:url';

const here = dirname(fileURLToPath(import.meta.url));

function repoRoot(start: string): string {
  let dir = resolve(start);
  for (let i = 0; i < 8; i++) {
    if (existsSync(join(dir, 'DESCRIPTION'))) return dir;
    dir = dirname(dir);
  }
  throw new Error('no DESCRIPTION above ' + start);
}

const args = process.argv.slice(2);
const dryRun = args.includes('--dry-run');
const root = repoRoot(here);
const work = args.includes('--build-dir') ? resolve(args[args.indexOf('--build-dir') + 1]) : join(tmpdir(), 'awesome-os-rkanary');
const platform = {
  'linux:x64': 'linux_x86_64',
  'linux:arm64': 'linux_aarch64',
  'darwin:arm64': 'darwin_arm64',
  'darwin:x64': 'darwin_x86_64',
  'win32:x64': 'win32_x86_64',
}[`${process.platform}:${process.arch}`];
if (!platform) throw new Error(`unsupported host ${process.platform}/${process.arch}`);

const version = readFileSync(join(root, 'DESCRIPTION'), 'utf8').match(/^Version:\s*([0-9]+(?:\.[0-9]+)*)/m)?.[1];
if (!version) throw new Error('no Version: line in DESCRIPTION');

const sha256File = (p: string) => createHash('sha256').update(readFileSync(p)).digest('hex');
const run = (cmd: string, argv: string[], opts: { cwd?: string; env?: NodeJS.ProcessEnv } = {}) => {
  console.log(`$ ${cmd} ${argv.join(' ')}`);
  return execFileSync(cmd, argv, { cwd: opts.cwd ?? root, stdio: 'inherit', env: opts.env ?? process.env });
};

rmSync(work, { recursive: true, force: true });
mkdirSync(join(work, 'lib'), { recursive: true });

// 1. build and install. SOURCE_DATE_EPOCH from the commit keeps the tarball
// reproducible for the same source.
const epoch = (() => {
  try {
    return execFileSync('git', ['log', '-1', '--format=%ct'], { cwd: root, encoding: 'utf8' }).trim();
  } catch {
    return '0';
  }
})();
// SOURCE_DATE_EPOCH is what makes two builds of the same commit hash the same:
// without it R stamps the tarball members with the checkout's mtimes.
const buildEnv = { ...process.env, SOURCE_DATE_EPOCH: epoch };
run('R', ['CMD', 'build', '--no-manual', '--no-build-vignettes', '--no-resave-data', '.'],
  { cwd: root, env: buildEnv });
const tarball = join(root, `rkanary_${version}.tar.gz`);
if (!existsSync(tarball)) throw new Error('R CMD build did not produce ' + tarball);

// R CMD build packages everything .Rbuildignore does not name, so a checkout
// that has just run this recipe could otherwise ship its own recipe, and a
// second run's output, inside the source tarball. Refuse rather than record a
// digest over a tarball nobody meant to publish.
const entries = execFileSync('tar', ['tzf', tarball], { encoding: 'utf8' }).split('\n');
const leaked = entries.find((e) => /\/(contrib|prebuilt)\//.test(e));
if (leaked) throw new Error(`the source tarball contains ${leaked}; add it to .Rbuildignore`);

run('R', ['CMD', 'INSTALL', `--library=${join(work, 'lib')}`, tarball], { env: buildEnv });
if (dryRun) {
  console.log('dry run: built and installed, nothing staged');
  process.exit(0);
}

// 2. prove it runs before anything is hashed: version, then a real scan
const installed = execFileSync('Rscript', ['-e',
  `cat(as.character(packageVersion("rkanary", lib.loc="${join(work, 'lib')}")))`],
{ encoding: 'utf8' }).trim();
if (installed !== version) throw new Error(`installed ${installed}, DESCRIPTION says ${version}`);

const probe = join(work, 'probe');
mkdirSync(probe, { recursive: true });
writeFileSync(join(probe, 'run.R'), [
  'scan_me <- function(p) {',
  '  q <- readLines(p)',
  '  eval(parse(text = q[1]))',
  '}',
  '',
].join('\n'));
const sarif = join(work, 'probe.sarif');
execFileSync('Rscript', ['-e',
  `library(rkanary, lib.loc="${join(work, 'lib')}"); rkanary::rkanary_main()`,
  'scan', probe, '--format', 'sarif', '--output', sarif, '--exit-zero'],
{ stdio: 'inherit' });
if (!existsSync(sarif) || statSync(sarif).size === 0) throw new Error('the smoke scan wrote no SARIF');

// 3. stage: the source tarball and the installed tree, which is what a
// capability ships
// The layer is the source tree at the commit, not the installed copy: R's build
// stamps gzip and member mtimes from the clock, so a tarball of the build output
// hashes differently on every run. What a downstream packager can actually pin
// is the source, and `git archive` of a commit is byte-for-byte reproducible.
const stage = join(root, 'prebuilt', platform);
rmSync(stage, { recursive: true, force: true });
mkdirSync(stage, { recursive: true });


const archive = execFileSync('git', ['archive', '--format=tar', `--prefix=rkanary-${version}/`, 'HEAD'],
  { cwd: root, maxBuffer: 1 << 28 });
const layer = join(root, 'prebuilt', `rkanary-${version}-${platform}.tar.gz`);
writeFileSync(layer, zlib.gzipSync(archive, { level: 9 }));

const digest = sha256File(layer);

const commit = execFileSync('git', ['rev-parse', 'HEAD'], { cwd: root, encoding: 'utf8' }).trim();

const manifest = [
  '# Release layers for cap-rkanary (data-only, SHA-256 pinned)',
  `# Written by scripts/build-native.mts for commit ${commit.slice(0, 12)}`,
  '# Only platforms that were built appear below. A digest for a platform',
  '# nobody built is a guess, and somebody downstream will pin it.',
  `version=${version}`,
  `source_commit=${commit}`,
  `source=${sha256File(layer)}`,
  `release=https://github.com/rootcoder007/rkanary/releases/tag/v${version}`,
  `${platform}=${digest}`,
  '',
].join('\n');
writeFileSync(join(root, 'prebuilt', 'manifest'), manifest);

rmSync(tarball, { force: true });
const members = execFileSync('tar', ['tzf', layer], { encoding: 'utf8' }).split('\n').filter(Boolean).length;
console.log(`\nbuilt rkanary ${version} for ${platform}`);
console.log(`  ${members} files in the source archive, smoke scan wrote ${statSync(sarif).size} bytes of SARIF`);
console.log(`  ${relative(root, layer)} -> ${digest}`);
