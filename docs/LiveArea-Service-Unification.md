# LiveAreaPlus: unificacao dos residentes
Date: 2026-12-14. Review only; no production or console changes.

## Reviewed snapshots
Store: G:/SDKVita/WolffsStore/workspaces/store-main, 1.3.14 Beta, HEAD 8b202ac plus local changes. Resident 314509 bytes, WSDownloadService6.
File Manager: C:/Users/wolff/.codex/worktrees/liveareaplus/FileManager, feat/liveareaplus fefc4a7 plus local changes. Latest inspected VPK build=20261214005120, fingerprint=533eb0155bc67ac15babd174468f384351493fea. bginstaller_v9.suprx 36190 bytes; FMBackgroundInstaller9-Async5. Matching published local artifact under G:/SDKVita/FileManager/scripts/build/vpk/v1.06-install-history-fix/20261213-215138.
LiveAreaPlus experimental worktree: 0a53d1c plus local files. FM_SHARED_DATA_SERVICE OFF by default. Its older LPDataService1 worker lacks Store R2/pause/current recovery fixes.

## Proposed implementation
Extract one versioned standalone service (distinct from optional LiveAreaPlus search/browser hooks). Both clients bundle the identical hash-pinned SUPRX and shared client SDK. Stable module identity, one boot-scoped loader claim across both clients, explicit protocol/capabilities and challenge-response bound to Shell PID/boot. Check exact module identity with fail-closed enumeration and duplicate detection inside module_start. Do not unload resident callbacks or hot-replace live code; require reboot only on migration/incompatible revision. No direct tai/config modification or forced reboot.
Reuse FM local worker, source-proof, checked ZIP extraction, promoter serialization, title-specific self-update receipt; merge Store current TLS/Range/SHA-256, pause handshake, recovery, bounded retry, icon sidecar. One notification broker; one promotion gate; one heavy worker initially. Lazy TLS/network setup. Keep FM native firmware NID gate for retail 3.65; other firmware must be validated, no guessed hooks. Local installs must work offline.
Use per-job owner, target, type, unique task identity, per-job stage, explicit status, result, capabilities. Existing FM queue install-queue-v8 ABI2 (1200 bytes) and Store queue-v1 ABI1 (2616 bytes) need adapters. Do not reinterpret binary records or blindly replay PROMOTING. Preserve histories; drain or explicitly migrate verified pending jobs only. Keep beta/production ownership and private R2 authorization separate. Current pinned RE4 test authorization is not a production multi-project entitlement. No secret in queue, logs or VPK.
Refactor WAIT states to yield back to scheduler, preventing an open client from indefinitely blocking unrelated tasks. Separate notification failure from job failure, persist pause acknowledgment only after partial closure, validate Range and SHA on resume. Never change installed icons to display notifications. Use installed target attribution where supported; fallback to producer. Keep all PT-BR/EN messages.
## Rollout
1. Freeze legacy baselines; build common library/protocol and host fixtures.
2. Unified local install worker only, shared loader, both client open orders and repeated install.
3. Add HTTPS data worker, diagnostic 8 MiB and authenticated R2 test, pause/resume/abort/reboot and hash mismatch.
4. Test simultaneous queued install/download, ready wait, app closed, interrupted commit, failed promotion, both app updates and stale readiness. Measure Shell budget, heaps, threads, module load, download speed and notification isolation.
5. Paired beta VPKs same binary hash; clean reboot once for migration. Preserve rollback VPKs and external Store updater. Production only after hardware validation.
