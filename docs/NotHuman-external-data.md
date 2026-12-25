# No, I'm not a Human: closed beta installation

Wolff's Store 1.3.31 installs this project's split package. The public website
also offers VPK/data downloads for manual installation, with a closed beta
notice before the data download. Playing requires a valid Key and Wi-Fi.
Automatic installation in the Store continues to obtain both assets from the
authenticated beta catalog for `no-im-not-a-human` and downloaded through the
existing verified HTTPS path, pinned size and SHA-256, with transfer accounting.
Tester permissions and revocation checks remain unchanged.

Select **Install / Update** in the project's **BETA TESTING** section. The Store
worker stays responsive while it prepares the first-install data, then installs
the small VPK. This coordinated flow runs inside the Store rather than sending
the VPK alone to LiveArea. Keep the Store open until it finishes. Other projects'
existing foreground and LiveArea modes are unchanged.

## First installation

The project manifest must contain the current VPK plus exactly one `data` asset
named `NotHuman_Data.zip`. The archive contains `NotHuman/Media/...` and a valid
`NotHuman/data-manifest.tsv` using the game's `NH_DATA_V1` format.

The Store downloads and verifies the data archive, checks its actual unpacked
size against free storage, and extracts it to a disposable staging directory.
It checks the file manifest and each changed file's size and SHA-256, preparing
all replacements before touching active files. Verified staged files are moved
on the same volume, avoiding a second full copy of the extracted game. Existing
files are backed up during replacement and interrupted work can recover.
Unlisted user files, saves and Wolff's Store credentials are preserved.

Only after success does it commit `.wolffs-store-files.tsv` and
`.wolffs-store-base` inside `ux0:data/NotHuman`. The latter records the **data
archive SHA-256**, not the VPK version. The verification cache is compatible
with the game's startup checker. Finally it downloads and installs the VPK
through the existing native promoter. An error or cancellation during data
preparation prevents VPK installation. Retrying after a VPK download/install
failure reuses the already prepared data.

The data-only button uses the same preparation path; it does not install the
application. Completed jobs are registered as installed VPK/data, rather than
uninstalled files in Downloads/Beta.

## Compatible updates

Keep the **identical data asset** (same archive SHA-256) in the private project
manifest. Change the VPK asset/version as needed. If the baseline marker is
valid and all listed files still exist, the Store skips the data download and
installs only the new VPK. File size changes made by a later cumulative VPK
delta do not invalidate the baseline marker. The game verifies its current
content and applies the VPK's embedded changed-file payload before Unity opens.

The Store's warm presence check is not a content-integrity or access-control
check. Missing files, an invalid index or a different data archive require
preparing data again. The game validates current content separately. Existing
manual installations without a Store baseline marker prepare data once when
first managed through this flow. If changing the baseline archive, publish a
matching cumulative VPK and explain the prerequisite in the beta notes.

## Validation

The real file transaction implementation is exercised by
`tests/nothuman_media_driver.c` and `tests/test_nothuman_media.py`, including
baseline caching, changed-size VPK deltas, missing files, interrupted updates,
invalid manifests, cancellation and preservation of user files.

`tests/generate_nothuman_jobs.py` compiles the actual job orchestration against
test transport/storage boundaries. It covers first installation, data reuse,
VPK-only updates, failures, cancellation, free-space checks, revoked access,
stale queued metadata and data-only installation. These tests do not use a
real tester Key. A successful real authenticated installation on physical Vita
still needs hardware validation.


## Public download buttons in the Store (1.3.31)

The website's **Download VPK / Download data** links are recognized as native
Store actions for this project. They open the closed beta confirmation, then
use the internal queue. Cancel and Circle never enqueue a download. Other
external links still open the browser.

The worker reads the current public package manifest from
`https://downloads.wolffsroom.store/v1/download/nothuman/manifest.json` using
verified HTTPS. It accepts exactly one VPK and one data ZIP, validates their
origin, names, size and SHA-256, and uses the same coordinated data preparation
and VPK installer as the authenticated beta path. Public file downloads do not
require Store beta login. **Playing still requires a valid Key and Wi-Fi.**

Publishing a compatible game update requires updating this public manifest
alongside the exact public file routes. Preserve the unchanged data archive's
SHA-256 so existing installations skip the large data download. No Store
rebuild is required to learn a new package version from that manifest.


## Separate file actions (1.3.32)

- **Download VPK** transfers and installs only the roughly 35 MB VPK. It does
  not prepare or download game data, even when that data is missing. Install
  data separately before playing, or use the combined action.
- **Download data** prepares only the data archive. It never transfers or
  installs a VPK.
- **Install / Update game** is a separate public action. It prepares missing
  data and then installs the VPK; compatible updates reuse the data.

The confirmation identifies the selected action and its download size. The
queue names each active file as VPK or Game data. Existing manually copied data
can be reused by choosing VPK only, without forcing a Store data installation.


## VPK directory and display correction (1.3.33)

The transfer helper creates `WS_DL` for every selected file, including VPK-only
requests. That path cannot depend on data preparation: the Store cleans the
legacy temporary directory at startup. Public NotHuman jobs are classified by
their queued/active filename as VPK or Data even before installation completes
or if a transfer fails. Their actual file name and URL are recorded in the job.
The current file name is `NoNotHuman-Vita-Beta.vpk`, with version `0.20` kept in
metadata. The data archive and game executable bytes are unchanged.
