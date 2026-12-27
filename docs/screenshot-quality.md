# Store screenshots and RE4 download notice

The RE4 installation note appears once in the downloads panel. Portuguese is
converted from UTF-8 to the app's Latin-1 font encoding before layout.

The site keeps 480x270 thumbnails for the gallery and older clients. An optional
aligned capturas_hd array points to lossless PNG screenshots, contained within
960x544 without upscaling or letterboxing the source. Existing screenshot URLs
remain unchanged. Old catalogs remain supported by the app.

Opening a screenshot queues only that HD file. The existing deduplicated artwork worker
downloads to the existing hash-keyed cache; all texture allocation/release stays
on the UI thread. Rapid navigation never rewrites an in-flight request. Failed
HD requests retain the thumbnail and use the existing queue retry delay. A maximum of one HD texture is resident. Viewer layout preserves
aspect ratio. The existing Store screenshot viewer does not add zoom here.

Texture quads are intersected with the 960x544 screen before GPU submission,
with matching source UV cropping. Screenshot backgrounds, images and frames
share the same pressed-item transform. These address rendering edge cases;
the user's intermittent artifacts still need physical Vita validation.

