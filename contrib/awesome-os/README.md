# Awesome-OS capability recipe for rkanary (upstream-provided)

I wrote this so `cap-rkanary` builds the scanner instead of describing it. The
wrapper in that project lists rkanary as a component, but nothing in it compiles
or runs the package, and its `prebuilt/manifest` carries one digest used for four
platforms at once with no release behind it. Somebody downstream will pin that
digest, so it should come from a build.

## What to copy where

| file here | destination in the capability repo |
| :--- | :--- |
| `scripts/build-native.mts` | `scripts/build-native.mts` |
| `tests/capability.test.mts` | `tests/capability.test.mts` |
| `NOTICE.txt` | `NOTICE`, appended to the existing one |
| this `README.md` | keep it under `contrib/awesome-os/`, or fold it into your own |

## Running it

```bash
node scripts/build-native.mts                    # build, install, scan, hash
node scripts/build-native.mts --dry-run          # build and install only
node scripts/build-native.mts --build-dir /tmp/x # keep the work tree at /tmp/x
node --test tests/capability.test.mts            # manifest shape and digests
```

The script reads the version from `DESCRIPTION`, runs `R CMD build` (with
`SOURCE_DATE_EPOCH` taken from the commit, so the same source gives the same
tarball), installs it into a staging library so `src/rcts.c` is compiled for the
host, and then runs a real scan: a small R file through
`rkanary_main() scan --format sarif` to prove the engine and the SARIF writer
work before anything is hashed. The staged layer is the source tarball plus the
installed tree, packed with `--sort=name --mtime=@0 --owner=0 --group=0`, and the
manifest records the SHA-256 of that layer under the platform it was built on.
Nothing is written for a platform nobody built.

The manifest carries two hashes. `source` and the per-platform line are the same
value here, because the layer this recipe ships is `git archive` of the commit
rather than the installed tree. R's build stamps gzip headers and member times
from the clock, so a tarball of the build output would hash differently on every
run; the source archive does not. The package is still built, installed and
scanned every time, and the script stops if any of that fails.

Requirements: R and a C compiler. rkanary has no runtime dependency outside base
R, so there is nothing else to install.

## Licence and attribution

rkanary is GPL-3.0-or-later. The Apache-2.0 licence of the capability
repository applies to the files in that repository. It does not alter the
licence of rkanary, which remains GPL-3.0-or-later wherever it is distributed.

A distributed image, package or layer that includes rkanary is required by
Section 6 of the GPL to carry the corresponding source code and the notice in
`NOTICE.txt` alongside it.

Author: **Vansh Singh Ruhela** (`rootcoder007`), ORCID
[0009-0004-1750-3592](https://orcid.org/0009-0004-1750-3592),
<https://github.com/rootcoder007/rkanary>.

## If the build fails

Open an issue at <https://github.com/rootcoder007/rkanary/issues> with the
output. It builds on Fedora and Debian here, so a failure on your target is a
bug worth fixing upstream rather than a patch to carry.
