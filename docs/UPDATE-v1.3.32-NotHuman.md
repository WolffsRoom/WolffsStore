Separated NotHuman's public download buttons so each file action does exactly
what its label says.

- **Download VPK:** downloads and installs only the roughly **35 MB VPK**.
  It no longer downloads the game-data archive first. Install game data
  separately before playing.
- **Download data:** prepares only the **558 MB data archive** in
  `ux0:data/NotHuman/Media`. It never downloads a VPK.
- **Install / Update game:** a separate button for automatic installation.
  It prepares missing data and installs the VPK, reusing data on compatible
  updates. The existing authenticated beta installer keeps this behavior.
- The confirmation shows the selected file and size; the queue identifies
  whether it is transferring VPK or Game data.

Update Wolff's Store and reopen the NotHuman page. Website file URLs are
unchanged and continue serving the VPK and data as separate downloads.
Playing still requires a valid Wolff's Store Key and Wi-Fi.

Validated: independent VPK/data transfers on a fresh installation, URL/size/hash
matching, data-only installation, combined installation and warm updates,
confirmation cancellation, native VitaSDK release build and package checks.
Complete physical Vita validation remains pending.
