Wolff's Store v1.3.30 adds coordinated installation for the closed beta of
No, I'm not a Human.

- **Install / Update** prepares the first-install game data in
  `ux0:data/NotHuman/Media` before installing the small VPK.
- Compatible updates keep the existing data package and download only the new
  VPK. A different baseline package or missing data can require preparation again.
- Downloads keep the existing authenticated beta access and size/SHA-256 checks.
  Data is staged and verified before replacing files; cancellation or preparation
  failure prevents VPK installation. Existing saves and extra files are preserved.
- The data-only button prepares the same game-data folder. Installed items are
  registered correctly in the Store.
- Other projects' existing download and LiveArea behavior is unchanged.

Keep Wolff's Store open until this project's installation finishes. Update the
Store first, refresh beta access and open the project's **BETA TESTING** section.

**Closed beta:** a valid Wolff's Store Key and Wi-Fi are required. This Store
release does not make the game or its data publicly available.

Validation: native VitaSDK release build, 13 install-orchestration cases, nine
file-transaction scenarios, baseline-cache/cancellation cases, existing beta queue
and installer regression checks, and a 30-second Vita3K startup check. A full
authenticated download and installation on physical Vita still needs validation.
