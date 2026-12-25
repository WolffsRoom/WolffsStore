Fixed **Download VPK / Download data** opening the browser from the NotHuman
project page inside Wolff's Store.

- These buttons now open a native closed beta confirmation and use the Store's
  internal queue. **Cancel** and Circle start no download.
- The first installation prepares game data in `ux0:data/NotHuman/Media` before
  installing the VPK. Compatible updates reuse that data and download only the
  new VPK. Data-only installation is also supported.
- Public files can be downloaded without beta login. **Playing the game still
  requires a valid Wolff's Store Key and Wi-Fi.**
- Package metadata is obtained through verified HTTPS, with size and SHA-256
  checks on both files. The authenticated beta installation flow is preserved.
- Website downloads remain available; ordinary external links in the Store
  continue opening the browser.

Update Wolff's Store, refresh the catalog, open NotHuman and select its VPK or
data button. Keep the Store open until the installation finishes.

Validated: native VitaSDK release build; main-process and VPK package checks;
public manifest/link parsing; native confirmation and queue behavior; first
installation, VPK-only update and data-only installation without beta login;
existing authenticated beta and file-installer regressions. A complete download
and installation on physical Vita still needs device validation.
