Fixed the NotHuman VPK-only download error after opening the Store.

- The VPK-only path now creates its temporary download directory. Previously
  that directory was created by data preparation, which VPK-only correctly skips.
- Public NotHuman jobs are labeled **File: VPK** or **File: Data**, including
  queued, active and error states. They no longer use **Mods/Add-on**.
- The queue records the actual selected file and URL. Storage failures now
  include a useful error message rather than an empty generic error.
- The game VPK is named **NoNotHuman-Vita-Beta.vpk**. The displayed package
  version is **0.20**; the development suffix is removed. The VPK contents and
  game-data archive are unchanged.

Update Wolff's Store, refresh the catalog and retry **Download VPK**.
VPK-only still downloads only the VPK; data-only and combined installation
remain separate actions. The Key and Wi-Fi requirement for playing is unchanged.

Validation: the fresh-directory regression fails with the previous code and
passes with this fix; VPK/data labels pass in both languages and all queue
states; independent and combined download paths pass; the complete public VPK
download matches its size, SHA-256 and executable contents. Native VitaSDK
release build and package checks also pass. Physical Vita retest is pending.
