# VS2017: dependency projects rebuild even though nothing changed

Symptom: building just the main `civctp` project in Visual Studio 2017
sometimes still recompiles parts of a dependency project (anet, tiff, zlib,
FreeType, the map generators, `ctpdb`), even though nothing in it was
touched.

## See why, not just that

VS2017's default Output-window verbosity ("Minimal") doesn't print the
up-to-date check's reasoning - it just silently decides to rebuild. To see
it:

**Tools -> Options -> Projects and Solutions -> Build and Run -> "MSBuild
project build output verbosity"** -> set to **Detailed** (Diagnostic is very
noisy; Detailed is usually enough).

This is a personal VS setting (stored in your own user profile), not part
of the solution/project files - it isn't checked into git and doesn't affect
anyone else's build.

Then build again with the Output window visible (**View -> Output**, "Show
output from: Build"). For each project MSBuild rebuilds, it now prints a
line naming the specific file, e.g. `Project not up to date because input
file '...' is newer than output file '...'`.

## Two likely causes, not mutually exclusive

1. **A custom build step with always-stale outputs.** anet already had
   exactly this shape: its md5/d3des patching step unpacked and re-patched
   files on every build regardless of whether anything changed, because the
   step's inputs/outputs weren't declared precisely enough for MSBuild's
   incremental check. Fixed there (`md5.const.patch`, matching the d3des
   patch already in place), but the same shape could exist in another
   library project's own custom step and go unnoticed since those projects
   are rarely touched.

2. **Cross-OS mtime effects from this drive.** This repo lives on the actual
   Windows filesystem, mounted via FUSE-NTFS when working from Linux. If any
   Linux-side tool rewrites a file a library project depends on - even with
   byte-identical content, e.g. during a git checkout or branch switch - it
   gets a fresh mtime. MSBuild's incremental check is mtime-based, so that
   alone can make VS decide the dependency needs rebuilding next time it's
   opened on the Windows side, even though nothing about that library's
   actual inputs changed.

The "newer than" line names the exact file, which tells the two apart: a
library's own generated/patched file points at (1), anything else (a shared
header, a source file last touched from the Linux side) points at (2).
