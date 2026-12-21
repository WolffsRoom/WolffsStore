# Wolff's Store dedicated download resident

Version: 1.3.10-beta / protocol WSDownloadService2.

This module is compiled entirely inside the Store repository. The local snapshot of LiveAreaPlus supplies HTTPS/TLS and the data job protocol. FileManager feat/liveareaplus (a98c9b9 plus local changes) supplies the ZIP implementation and native notification packet ABI. Their GPL licenses are retained alongside the sources. Miniz includes its own license; the pinned Mbed TLS 3.6.8 source archive includes its license and upstream source. Preserve attribution and provide corresponding source when distributing.

Build: from the repository root, run cmake -S resident -B build-resident -DCMAKE_BUILD_TYPE=Release, then cmake --build build-resident --target wolffs-download-service.suprx-self -j4 with VitaSDK. The Store build also builds and packages the resident automatically whenever WS_BACKGROUND_DATA=ON. No external FileManager or LiveAreaPlus checkout or precompiled helper required.

Module: module/wolffs-download-service.suprx; export name WolffsDownloadService. No installer server, PromoterUtil, external app updater, browser hooks or global native notification owner hooks are included. Native notification ownership/icon attribution may therefore differ from the previous shared resident; physical validation pending. Known legacy resident modules are checked at startup and before polling; concurrent use is not yet validated and should be avoided.

Queue: ux0:data/WolffsStoreService/queue-v1. Readiness: service.ready and r2.ready under that directory's parent. Old queue/history are left intact and are not migrated. Fresh-directory ZIP extraction never replaces existing game folders. RE4 R2 download-only verifies the exact fixed HTTPS endpoint, total size and SHA-256; no redirects for authenticated requests. The current beta uses the previously provisioned local per-test authorization file, which is not included in the VPK or persisted in job state. It is not production-ready authentication. The shared test credential remains locally accessible to its holder; do not distribute it. Production R2 requires appropriate scoped authorization.

Physical tests: reboot, start Store first, test the synthetic 8 MiB ZIP (automatically replace the previous synthetic test directory only if it contains exclusively the diagnostic payload and install marker), then RE4 R2 file-only with the existing isolated test authorization and free space. Move a previously downloaded matching ZIP out of Downloads before repeating. Verify notifications, cancellation, resume, final hash, background progress and updater preservation. Do not alter installed game data or automatically remove prior files.

## 1.3.9 hardening

Bounded reconnect attempts, numeric-only rotated service.log, clearer terminal error states, persistent commit recovery, pending-job cancellation and terminal native notification retry. Local contract test and VitaSDK build passed; physical tests of the standalone module remain pending.

## 1.3.10
Explicit verified TLS handshake before authenticated RE4 requests; fixed pre-handshake verification failure. Pinned synthetic diagnostic can replace its previous directory using a verified stage and rollback backup. Other directories remain non-overwriting. Local contract regression and VitaSDK compile passed. Console results still pending.

## 1.3.12 loader guard

FTP confirmed the installed 1.3.11 executable and resident module match the package, but readiness markers remained at protocol 2. Old marker probe did not regenerate after the reported freeze (active older module at freeze time is suspected, not proven). Protocol 4 probes for any live responder, refuses incompatible service and permits only one loader attempt per approximate boot identity. Logs before/after the taiHEN call; repeated automatic injection disabled. Host loader-claim and queue contract tests pass; cold boot and live upgrade tests on hardware remain required. External updater binaries and assets preserved.

## 1.3.13 startup diagnostics and localization

Tester reported 0x80024302 (no free physical page); console FTP logs instead confirmed 0x8002D000 (module start failed), immediately after taiLoadStartModuleForPid and before queue submission. New startup.log/startup.result identify conflicts and thread creation/start errors. PT-BR/EN client and native notifications, update notes and download-choice restart guidance. -Os reduces resident ELF text from 469626 to 428658 bytes; transfer buffer from 256 to 64 KiB. TLS trust and SHA-256 unchanged. Host tests and VitaSDK build pass; physical load, memory behavior and pause/resume still require validation. External updater binaries and assets unchanged. No production publication.

## 1.3.14 per-project icons and pause handshake

Catalog notificacao_titleid and optional notification.titleid sidecar preserve queue owner/record ABI. Native notification attribution uses a limited synchronous SceShell owner lookup hook adapted from FileManager, only for installed app icons, with Store fallback. No installed app assets are modified. Hook application is logged. Client pause marker is idempotent, does not sync the entire volume from UI, retries transient status reads, and waits for durable resident acknowledgment. Pause failure reported on 1.3.13; original logs unavailable (FTP refused), root cause unconfirmed. Host tests and build pass. Physical icon attribution and pause/resume require testing. 16 mapped original icons bundled and published in catalog sources; external updater unchanged.
