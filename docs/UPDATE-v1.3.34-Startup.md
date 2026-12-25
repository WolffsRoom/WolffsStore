Faster first access and on-demand artwork on PS Vita.

- Catalog synchronization no longer downloads every post's cover, icon and
  screenshots before opening the Store. Metadata becomes ready independently.
- Slow connections keep syncing in the background while the cached or bundled
  catalog becomes available after the opening animation.
- Covers, screenshots and download icons are requested near the visible area.
  Stable skeleton placeholders reserve their space. Opening a post does not
  eagerly decode all its screenshots.
- A bounded background queue deduplicates pending and active image requests,
  reuses the disk cache, and applies a cooldown after failures. Texture decoding
  is limited to one image per update tick on the graphics thread.
- Image arrivals update texture references without rebuilding the page layout.
  Existing transitions, scrolling and animation continue rendering normally.
- GitHub update checks reuse their result for five minutes in the same session;
  concurrent catalog sync requests are ignored. Update checks retain GitHub as
  their authoritative source and use a short timeout.
- WebP decoding and a separate modern image catalog were added. Older clients
  keep PNG/JPEG. The exporter retains a legacy image whenever it is smaller and
  uses lossless WebP for pixel art.
- Gzip was already enabled for text responses and remains enabled. The current
  VitaSDK curl build supports Gzip, not Brotli; AVIF is not enabled in this client.

Validation: native VitaSDK release build and VPK executable/integrity checks;
actual sync and viewport scheduler host tests; bounded queue deduplication,
retry and saturation tests; 43 release invariants. A 128-post/2,048-screenshot
fixture causes zero eager image downloads during catalog sync. In the local
51-post catalog, total artwork fell from 6,910,529 to 5,450,965 bytes (21.1%).
Pixel-art image fidelity and legacy catalog compatibility tests pass.

Console-only Vita3K startup checks use isolated profiles. The cached WebP cover
is read and the offline catalog reaches the title screen. This emulator's HTTPS
connection fails, so successful online downloads and physical Vita startup times
still need a device test. No physical-device speedup is claimed from host tests.
