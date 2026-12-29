cmake_minimum_required(VERSION 3.14)

if(NOT DEFINED ENV{VITASDK})
  message(FATAL_ERROR "VITASDK not set")
endif()

set(CMAKE_TOOLCHAIN_FILE "$ENV{VITASDK}/share/vita.toolchain.cmake" CACHE PATH "Vita toolchain")
project(WolffsStore C)
include("$ENV{VITASDK}/share/vita.cmake" REQUIRED)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -O2 -Wall -Wno-format-truncation")

set(WS_TITLEID "WFFS00042")
set(WS_UPDATER_TITLEID "WFFS00043")
# LiveArea padrão: assets/livearea (icon0 128x128, bg0 840x500, startup 280x158, PNG indexado de 8 bits)
set(WS_SFO_VERSION "01.20")
set(WS_FILE_VERSION "1.2.0")
set(WS_VPK_NAME "WolffsStore.vpk")
set(WS_ARTIFACTS_DIR "${CMAKE_SOURCE_DIR}/artifacts/current")
# Main-store promotion keeps the installed title, data directory and updater.
option(WS_MAIN_RELEASE "Build the current beta as the main Store update" ON)
option(WS_BACKGROUND_TEST "Isolated local background data test app" OFF)
if(WS_BACKGROUND_TEST)
  set(WS_MAIN_RELEASE OFF)
endif()
if(WS_MAIN_RELEASE)
  set(WS_BACKGROUND_DATA ON CACHE BOOL "Optional independent ZIP data service")
  set(WS_BETA_TEST ON CACHE BOOL "Beta Testers client (authentication unchanged)")
  set(WS_R2_TEST ON CACHE BOOL "Existing R2 download support")
  set(LP_SERVICE_SOURCE "${CMAKE_SOURCE_DIR}/src/vendor/liveareaplus/service-client" CACHE PATH "Pinned client source")
  set(LP_SERVICE_BINARY "${CMAKE_SOURCE_DIR}/resources/livearea-service.suprx" CACHE FILEPATH "Pinned shared service")
  # Migrate only the previous bundled module pin in existing release trees.
  if(LP_SERVICE_BINARY STREQUAL "${CMAKE_SOURCE_DIR}/resources/livearea-service.suprx"
     AND LP_SERVICE_SHA256 STREQUAL "2c827cdc45fe9019969f974fc8a4db6499cf332b03e66a4551c2e061f6e7fa35")
    unset(LP_SERVICE_SHA256 CACHE)
  endif()
  set(LP_SERVICE_SHA256 "7b3f1c41417db3bc108d8a46f228ccc61a77356add145a2117fb7d467c9d7938" CACHE STRING "Expected module hash")
endif()
set(LP_SERVICE_SOURCE "" CACHE PATH "LiveAreaPlus shared service source")
set(LP_SERVICE_BINARY "" CACHE FILEPATH "Pinned shared service SUPRX")
set(LP_SERVICE_SHA256 "" CACHE STRING "Expected SHA-256 of the shared SUPRX")
if(LP_SERVICE_BINARY)
  if(NOT EXISTS "${LP_SERVICE_BINARY}" OR NOT EXISTS "${LP_SERVICE_SOURCE}/client/service_client.c")
    message(FATAL_ERROR "Missing shared service source or binary")
  endif()
  file(SHA256 "${LP_SERVICE_BINARY}" LP_ACTUAL_SERVICE_SHA256)
  if(NOT LP_ACTUAL_SERVICE_SHA256 STREQUAL LP_SERVICE_SHA256)
    message(FATAL_ERROR "Shared service SHA-256 mismatch")
  endif()
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${LP_SERVICE_BINARY}")
endif()

option(WS_BACKGROUND_DATA "Optional independent ZIP data service" OFF)
option(WS_BACKGROUND_TEST "Isolated local background data test app" OFF)

set(WS_DISPLAY_NAME "Wolff's Store")
if(WS_BACKGROUND_TEST)
  if(NOT WS_BACKGROUND_DATA)
    message(FATAL_ERROR "Background test needs WS_BACKGROUND_DATA")
  endif()
  set(WS_TITLEID "WFFS90042")
  set(WS_UPDATER_TITLEID "WFFS90043")
  set(WS_VPK_NAME "WolffsStore-BackgroundTest.vpk")
  set(WS_ARTIFACTS_DIR "${CMAKE_SOURCE_DIR}/artifacts/background-test")
  set(WS_DISPLAY_NAME "Wolff's Store - Dados Beta")
endif()

option(WS_R2_TEST "Private R2 test on current background beta" OFF)
if(WS_R2_TEST)
  if(NOT WS_BACKGROUND_DATA OR (NOT WS_BACKGROUND_TEST AND NOT WS_MAIN_RELEASE))
    message(FATAL_ERROR "R2 test requires the isolated background beta")
  endif()
  set(WS_VPK_NAME "WolffsStore-v1.2.0-LiveArea-R2-Test.vpk")
  set(WS_ARTIFACTS_DIR "${CMAKE_SOURCE_DIR}/artifacts/r2-livearea-test")
  set(WS_DISPLAY_NAME "Wolff's Store - R2 Beta")
endif()

option(WS_BETA_TEST "Isolated Beta Testers client" OFF)
if(WS_BETA_TEST)
  if(NOT WS_BACKGROUND_DATA OR NOT WS_R2_TEST OR (NOT WS_BACKGROUND_TEST AND NOT WS_MAIN_RELEASE))
    message(FATAL_ERROR "Beta Testers build requires isolated LiveArea/R2 test")
  endif()
  set(WS_SFO_VERSION "01.44")
  set(WS_FILE_VERSION "1.3.14-beta")
  set(WS_VPK_NAME "WolffsStore-v1.3.14-BetaTest.vpk")
  set(WS_ARTIFACTS_DIR "${CMAKE_SOURCE_DIR}/artifacts/beta-test")
  set(WS_DISPLAY_NAME "Wolff's Store - Beta")
endif()
if(LP_SERVICE_BINARY)
  if(NOT WS_BETA_TEST)
    message(FATAL_ERROR "Shared service integration is experimental: enable WS_BETA_TEST")
  endif()
  set(WS_SFO_VERSION "01.55")
  set(WS_FILE_VERSION "1.3.25-beta")
  set(WS_VPK_NAME "WolffsStore-v1.3.25-Standalone.vpk")
endif()

if(WS_MAIN_RELEASE)
  set(WS_TITLEID "WFFS00042")
  set(WS_UPDATER_TITLEID "WFFS00043")
  set(WS_DISPLAY_NAME "Wolff's Store")
  set(WS_SFO_VERSION "01.67")
  set(WS_FILE_VERSION "1.3.37")
  set(WS_VPK_NAME "WolffsStore.vpk")
  set(WS_ARTIFACTS_DIR "${CMAKE_SOURCE_DIR}/artifacts/current")
endif()


# Embute um arquivo binário como objeto ELF (ld -b binary), gerando os símbolos
# _binary_<caminho>_start/_end. Mesmo esquema do VitaSeed/VitaShell.
function(add_resources out_var)
  set(result)
  foreach(ref_f ${ARGN})
    set(out_f "${CMAKE_CURRENT_BINARY_DIR}/${ref_f}.o")
    get_filename_component(out_dir ${out_f} DIRECTORY)
    add_custom_command(OUTPUT ${out_f}
      COMMAND ${CMAKE_COMMAND} -E make_directory ${out_dir}
      COMMAND ${CMAKE_LINKER} -r -b binary -o ${out_f} ${ref_f}
      DEPENDS ${ref_f}
      WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
      COMMENT "Embutindo ${ref_f}"
      VERBATIM)
    list(APPEND result ${out_f})
  endforeach()
  set(${out_var} "${result}" PARENT_SCOPE)
endfunction()

add_resources(ws_res resources/head.bin)

# ------------------------------------------------------------------ app principal

add_executable(${PROJECT_NAME}
  ${ws_res}
  src/main.c
  src/gfx.c
  src/audio.c
  src/catalog.c
  src/image_queue.c
  src/store.c
  src/sync.c
  src/jobs.c
  src/background_data.c
  src/re4_install.c
  src/net.c
  src/polls.c
  src/install.c
  src/touch_plugin.c
  src/fsutil.c
  src/registry.c
  src/json.c
  src/video.c
  src/vendor/sha1.c
)

target_include_directories(${PROJECT_NAME} PRIVATE src src/vendor)
target_compile_definitions(${PROJECT_NAME} PRIVATE WS_MAIN_RELEASE=$<BOOL:${WS_MAIN_RELEASE}> WS_VERSION="${WS_FILE_VERSION}")
if(WS_BACKGROUND_DATA)
  if(LP_SERVICE_BINARY)
    target_sources(${PROJECT_NAME} PRIVATE "${LP_SERVICE_SOURCE}/client/service_client.c" "${LP_SERVICE_SOURCE}/client/vdb_guard.c" "${LP_SERVICE_SOURCE}/client/vdb_guard_vita.c" "${LP_SERVICE_SOURCE}/client/compat/tai_document.c" "${LP_SERVICE_SOURCE}/client/compat/tai_file_io.c")
    target_include_directories(${PROJECT_NAME} PRIVATE "${LP_SERVICE_SOURCE}/include")
    target_compile_definitions(${PROJECT_NAME} PRIVATE WS_UNIFIED_SERVICE=1)
    target_link_libraries(${PROJECT_NAME} SceRtc_stub ScePower_stub)
  else()
    add_subdirectory(resident)
  endif()
  target_sources(${PROJECT_NAME} PRIVATE src/vendor/liveareaplus/data_job.c src/vendor/liveareaplus/data_queue_io.c)
  target_compile_definitions(${PROJECT_NAME} PRIVATE WS_BACKGROUND_DATA=1 WS_BG_OWNER="${WS_TITLEID}")
  target_link_libraries(${PROJECT_NAME} taihen_stub)
  if(LP_SERVICE_BINARY)
    set(ws_background_files "${LP_SERVICE_BINARY}" module/livearea-service.suprx)
  else()
  set(ws_background_files "${CMAKE_CURRENT_BINARY_DIR}/resident/wolffs-download-service.suprx" module/wolffs-download-service.suprx)
  endif()
endif()
if(WS_BETA_TEST)
  target_sources(${PROJECT_NAME} PRIVATE src/beta.c src/media_install.c src/nothuman_public.c)
  target_compile_definitions(${PROJECT_NAME} PRIVATE WS_BETA_TEST=1)
endif()
if(WS_R2_TEST)
  target_compile_definitions(${PROJECT_NAME} PRIVATE WS_R2_TEST=1)
endif()
if(WS_BACKGROUND_TEST)
  target_compile_definitions(${PROJECT_NAME} PRIVATE WS_BACKGROUND_TEST=1 WS_DATA="ux0:data/WolffsStoreBgTest")
endif()
# mesmas bibliotecas de rede/zip do VitaSeed (curl + OpenSSL + libarchive)
target_link_libraries(${PROJECT_NAME}
  vita2d
  freetype
  png
  jpeg
  webpdecoder
  curl
  zip
  archive
  zstd
  lzma
  expat
  bz2
  z
  ssl
  crypto
  pthread
  SceGxm_stub
  SceDisplay_stub
  SceCommonDialog_stub
  SceSysmodule_stub
  SceCtrl_stub
  SceTouch_stub
  SceIme_stub
  SceAudio_stub
  SceAvPlayer_stub
  SceAppMgr_stub
  SceAppUtil_stub
  SceIofilemgr_stub
  SceNet_stub
  SceNetCtl_stub
  SceRtc_stub
  SceShellSvc_stub
  ScePromoterUtil_stub
  SceSysmem_stub
  SceKernelThreadMgr_stub
  SceKernelModulemgr_stub
  SceProcessmgr_stub
  SceLibKernel_stub
  m
  mathneon
  c
)

# UNSAFE: o promoter (instalar VPKs) precisa de permissões estendidas, como no VitaShell/VitaSeed
vita_create_self(eboot.bin ${PROJECT_NAME} UNSAFE)

# ------------------------------------------------------------------ updater (WFFS00043)

add_executable(WolffsUpdater updater/main.c)
target_link_libraries(WolffsUpdater
  vita2d
  SceGxm_stub
  SceDisplay_stub
  SceCommonDialog_stub
  SceSysmodule_stub
  SceAppMgr_stub
  ScePromoterUtil_stub
  SceKernelThreadMgr_stub
  SceProcessmgr_stub
  SceLibKernel_stub
  m
  c
)
vita_create_self(updater_eboot.bin WolffsUpdater UNSAFE)

# Versioned helper SFO: stale unversioned outputs can survive incremental
# builds, leaving SceShell's APP_VER/LiveArea cache unchanged.
set(WS_UPDATER_SFO ${CMAKE_CURRENT_BINARY_DIR}/updater_param_${WS_SFO_VERSION}.sfo)
add_custom_command(OUTPUT ${WS_UPDATER_SFO}
  COMMAND vita-mksfoex -s TITLE_ID=${WS_UPDATER_TITLEID} -s APP_VER=${WS_SFO_VERSION}
          "Wolff's Store Updater" ${WS_UPDATER_SFO}
  DEPENDS ${CMAKE_SOURCE_DIR}/CMakeLists.txt
  VERBATIM)
add_custom_target(ws_updater_sfo ALL DEPENDS ${WS_UPDATER_SFO})

# Backward compatibility: v0.99 and older hardcode updater/ and WOLF00002.
# The new WFFS00042 Store uses updater_v2/ with WFFS00043 exclusively.
set(WS_LEGACY_UPDATER_SFO ${CMAKE_CURRENT_BINARY_DIR}/updater_legacy_param_${WS_SFO_VERSION}.sfo)
add_custom_command(OUTPUT ${WS_LEGACY_UPDATER_SFO}
  COMMAND vita-mksfoex -s TITLE_ID=WOLF00002 -s APP_VER=${WS_SFO_VERSION}
          "Wolff's Store Updater" ${WS_LEGACY_UPDATER_SFO}
  DEPENDS ${CMAKE_SOURCE_DIR}/CMakeLists.txt
  VERBATIM)
add_custom_target(ws_legacy_updater_sfo ALL DEPENDS ${WS_LEGACY_UPDATER_SFO})

# ------------------------------------------------------------------ VPK

# O catálogo textual garante uma tela útil sem rede e data/tex contém os
# recursos da interface. Capas e capturas de data/posts não entram no VPK:
# são baixadas do site para o cache na primeira sincronização.
file(GLOB_RECURSE ws_data RELATIVE ${CMAKE_SOURCE_DIR}
  ${CMAKE_SOURCE_DIR}/data/certs/cacert.pem
  ${CMAKE_SOURCE_DIR}/data/tex/*
  ${CMAKE_SOURCE_DIR}/data/download-icons/*.png
  ${CMAKE_SOURCE_DIR}/data/catalog.txt
  ${CMAKE_SOURCE_DIR}/data/music/morning.pcm
  ${CMAKE_SOURCE_DIR}/data/music/afternoon.pcm
  ${CMAKE_SOURCE_DIR}/data/music/night.pcm
  ${CMAKE_SOURCE_DIR}/data/music/darkness.pcm
  ${CMAKE_SOURCE_DIR}/data/music/dawn.pcm)
set(ws_files)
if(WS_R2_TEST)
  list(APPEND ws_files "${CMAKE_SOURCE_DIR}/data/certs/r2-ca.pem" data/certs/r2-ca.pem)
endif()
foreach(f ${ws_data})
  list(APPEND ws_files ${CMAKE_SOURCE_DIR}/${f} ${f})
endforeach()

vita_create_vpk(${WS_VPK_NAME} ${WS_TITLEID} eboot.bin
  VERSION ${WS_SFO_VERSION}
  NAME "${WS_DISPLAY_NAME}"
  FILE
    # Native poll vote insertion sprites (cropped, small RGBA PNGs).
    ${CMAKE_SOURCE_DIR}/assets/polls/caixa.png data/polls/caixa.png
    ${CMAKE_SOURCE_DIR}/assets/polls/papel.png data/polls/papel.png
    ${CMAKE_SOURCE_DIR}/assets/livearea/icon0.png sce_sys/icon0.png
    ${CMAKE_SOURCE_DIR}/assets/livearea/bg0.png sce_sys/livearea/contents/bg0.png
    ${CMAKE_SOURCE_DIR}/assets/livearea/startup.png sce_sys/livearea/contents/startup.png
    ${CMAKE_SOURCE_DIR}/assets/livearea/template.xml sce_sys/livearea/contents/template.xml
    ${CMAKE_CURRENT_BINARY_DIR}/updater_eboot.bin updater/eboot.bin
    # Legacy SFO for older WOLF00001 clients; no new app installs this.
    ${WS_LEGACY_UPDATER_SFO} updater/sce_sys/param.sfo
    # Independent LiveArea assets for temporary updater WFFS00043.
    ${CMAKE_SOURCE_DIR}/assets/livearea_autoupdater/icon0.png updater/sce_sys/icon0.png
    ${CMAKE_SOURCE_DIR}/assets/livearea_autoupdater/bg0.png updater/sce_sys/livearea/contents/bg0.png
    ${CMAKE_SOURCE_DIR}/assets/livearea_autoupdater/startup.png updater/sce_sys/livearea/contents/startup.png
    ${CMAKE_SOURCE_DIR}/assets/livearea_autoupdater/template.xml updater/sce_sys/livearea/contents/template.xml
    ${CMAKE_SOURCE_DIR}/data/tex/paw4.wrt updater/data/tex/paw4.wrt
    ${CMAKE_SOURCE_DIR}/data/tex/font_title.wrt updater/data/tex/font_title.wrt
    # WFFS00042 installs only the updater_v2/ helper with ID WFFS00043.
    ${CMAKE_CURRENT_BINARY_DIR}/updater_eboot.bin updater_v2/eboot.bin
    ${WS_UPDATER_SFO} updater_v2/sce_sys/param.sfo
    ${CMAKE_SOURCE_DIR}/assets/livearea_autoupdater/icon0.png updater_v2/sce_sys/icon0.png
    ${CMAKE_SOURCE_DIR}/assets/livearea_autoupdater/bg0.png updater_v2/sce_sys/livearea/contents/bg0.png
    ${CMAKE_SOURCE_DIR}/assets/livearea_autoupdater/startup.png updater_v2/sce_sys/livearea/contents/startup.png
    ${CMAKE_SOURCE_DIR}/assets/livearea_autoupdater/template.xml updater_v2/sce_sys/livearea/contents/template.xml
    ${CMAKE_SOURCE_DIR}/data/tex/paw4.wrt updater_v2/data/tex/paw4.wrt
    ${CMAKE_SOURCE_DIR}/data/tex/font_title.wrt updater_v2/data/tex/font_title.wrt
    ${ws_background_files}
    ${ws_files}
)
add_dependencies(${WS_VPK_NAME}-vpk updater_eboot.bin-self ws_updater_sfo ws_legacy_updater_sfo)
if(WS_BACKGROUND_DATA AND NOT LP_SERVICE_BINARY)
  add_dependencies(${WS_VPK_NAME}-vpk wolffs-download-service.suprx-self)
endif()

add_custom_target(ws_copy_artifact ALL
  COMMAND ${CMAKE_COMMAND} -E make_directory ${WS_ARTIFACTS_DIR}
  COMMAND ${CMAKE_COMMAND} -E copy ${CMAKE_CURRENT_BINARY_DIR}/${WS_VPK_NAME} ${WS_ARTIFACTS_DIR}/${WS_VPK_NAME}
  DEPENDS ${CMAKE_CURRENT_BINARY_DIR}/${WS_VPK_NAME}
  COMMENT "Copiando ${WS_VPK_NAME} para artifacts/current"
)
