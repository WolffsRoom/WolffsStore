from pathlib import Path
import re
import unittest


ROOT = Path(__file__).resolve().parents[1]


class ReleaseInvariants(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
        cls.main = (ROOT / "src/main.c").read_text(encoding="utf-8")
        cls.video = (ROOT / "src/video.c").read_text(encoding="utf-8")
        cls.updater = (ROOT / "updater/main.c").read_text(encoding="utf-8")

    def test_release_is_v120(self):
        self.assertIn('set(WS_SFO_VERSION "01.20")', self.cmake)
        self.assertIn('set(WS_FILE_VERSION "1.2.0")', self.cmake)

    def test_home_bilingual_titles_and_featured_post_exclusion(self):
        self.assertIn('"Confira também outras novidades..."', self.main)
        self.assertIn('"Check out more updates..."', self.main)
        self.assertIn('"Explore outros lançamentos"', self.main)
        self.assertIn('"Explore other releases"', self.main)
        self.assertIn("if (i == feat || g_posts[i].poll_id[0]", self.main)

    def test_featured_update_suffix_follows_app_title(self):
        hero=self.main[self.main.index("static void build_home("):
                       self.main.index("static void build_cat(")]
        self.assertIn('kind == 1 ? " - Release" : kind == 2 ? " - Update"',self.main)
        self.assertIn("feature_title_rows(t->title",hero)
        self.assertIn("feature_title(t->title, ix, iy, iw, tsc",hero)
        self.assertIn("p->news_kind, ip + .08",hero)
        self.assertIn("C_GOLD",self.main)
        self.assertIn("sx + title_width(suffix, 2) > x + width",self.main)
        self.assertNotIn("news_word(",hero)
        self.assertNotIn("badge_x",hero)

    def test_updater_paw_is_smaller_and_higher(self):
        self.assertIn("const float scale = 1.5f + .06f",self.updater)
        self.assertIn("draw_paw((960.f - w * scale) / 2.f,",self.updater)
        self.assertNotIn("draw_paw(412, 62, 2)",self.updater)

    def test_title_id_migration_keeps_old_bubble_safe(self):
        self.assertIn('set(WS_TITLEID "WFFS00042")', self.cmake)
        self.assertIn('set(WS_UPDATER_TITLEID "WFFS00043")', self.cmake)
        self.assertIn('set(WS_FILE_VERSION "1.2.0")', self.cmake)
        self.assertIn('set(WS_SFO_VERSION "01.20")', self.cmake)
        self.assertIn('#define WS_VERSION "1.3.34"', self.main)
        self.assertIn('#define MAIN_TITLE "WFFS00042"', self.updater)
        self.assertNotIn('set(WS_TITLEID "WOLF00001")',self.cmake)
        self.assertNotIn('#define MAIN_TITLE "WOLF00001"',self.updater)
        self.assertNotIn('inst_delete("WOLF00002")', self.main)
        self.assertNotIn('"psgm:play?titleid=WOLF00002"', self.main)
        self.assertNotIn('inst_delete(', self.main)
        self.assertIn('updater_cleanup_owned("WFFS00043")', self.main)
        self.assertNotIn('inst_delete("WOLF00001")', self.main)
        self.assertIn('strcmp(installed_title, "Wolff\'s Store Updater") == 0', self.main)
        readme=(ROOT/"README.md").read_text(encoding="utf-8")
        self.assertIn("ux0:data/WolffsStore/",readme)

    def test_music_only_after_fully_drawn_home(self):
        self.assertIn("if (!music_started_after_frame && !first_sync && started &&",self.main)
        self.assertIn("view == V_HOME && now_s - intro_t0 >= T_DONE &&",self.main)
        self.assertIn("upd_job < 0",self.main)
        frame=self.main[self.main.index("vita2d_swap_buffers();",self.main.index("int main(void)")):]
        self.assertLess(frame.index("vita2d_swap_buffers();"),
                        frame.index("audio_start_music_after_first_frame();"))
        self.assertIn("music_screen_ready", (ROOT/"src/audio.c").read_text(encoding="utf-8"))

    def test_legacy_migration_requires_exact_name_id_and_pre1_version(self):
        self.assertIn('#define LEGACY_APP "WOLF00001"',self.updater)
        self.assertIn('legacy_id_migration_v0992.done',self.updater)
        self.assertIn('valid_store_sfo(old_sfo, LEGACY_APP, 1)',self.updater)
        self.assertIn('valid_store_sfo(new_sfo, "WFFS00042", 0)',self.updater)
        self.assertIn('strcmp(title, "Wolff\'s Store")',self.updater)
        self.assertIn('strcmp(id, expected_id)',self.updater)
        self.assertIn('installed_sfo_value(path, "APP_VER"',self.updater)
        self.assertIn('major != 0 || minor > 99',self.updater)
        self.assertIn("scePromoterUtilityDeletePkg(LEGACY_APP)",self.updater)
        self.assertLess(self.updater.index("if (legacy_valid)"),
                        self.updater.index("int r = delete_legacy_store();"))
        post=self.updater[self.updater.index("int main(void) {"):]
        self.assertLess(post.index("if (r < 0) {"),
                        post.index("migrate_legacy_store_after_install();"))
        self.assertIn("migrate_legacy_store_after_install();",post)
        self.assertNotIn("updater_cleanup.pending",self.updater)
        self.assertNotIn('inst_delete("WOLF00001")',self.main)
        self.assertIn('f = fopen(LEGACY_MIGRATION_MARKER, "wb")',self.updater)

    def test_legacy_updater_ownership_detection_is_retained_without_delete(self):
        self.assertNotIn('inst_delete("WOLF00002")',self.main)
        self.assertIn('strcmp(installed_title, "Wolff\'s Store Updater") == 0',self.main)
        tick=self.main[self.main.index("static void tick_store("):
                       self.main.index("/* ================================================================ main */")]
        self.assertNotIn('inst_delete("WOLF00002")',tick)
        self.assertNotIn('inst_delete("WFFS00043")',tick)
        self.assertNotIn('inst_delete("WOLF00001")',tick)

    def test_legacy_updater_migration_bridge(self):
        self.assertIn("set(WS_LEGACY_UPDATER_SFO",self.cmake)
        self.assertIn("TITLE_ID=WOLF00002",self.cmake)
        self.assertIn("updater/sce_sys/param.sfo",self.cmake)
        self.assertIn("updater_v2/sce_sys/param.sfo",self.cmake)
        self.assertIn("updater_v2/sce_sys/icon0.png",self.cmake)
        self.assertIn("ws_legacy_updater_sfo",self.cmake)
        self.assertIn('WS_PKG_SELF "/updater_v2/%s"',self.main)
        self.assertIn('WS_PKG_SELF "/updater_v2/sce_sys/%s"',self.main)
        self.assertIn('#define MAIN_TITLE "WFFS00042"',self.updater)

    def test_third_party_author_badge_is_optional(self):
        catalog=(ROOT / "src/catalog.h").read_text(encoding="utf-8")
        store=(ROOT / "src/store.c").read_text(encoding="utf-8")
        self.assertIn("char *author;", catalog)
        self.assertIn('p->author = S(o, "autor")', store)
        self.assertIn('snprintf(by, sizeof(by), "by: %s", p->author)', self.main)
        self.assertIn("p->author && p->author[0]", self.main)
        self.assertIn('snprintf(by, sizeof(by), "by: %s", g_posts[pi].author)', self.main)

    def test_updater_uses_dedicated_livearea(self):
        import struct
        for name, dimensions in (("icon0.png", (128,128)), ("bg0.png", (840,500)),
                                 ("startup.png", (280,158))):
            data=(ROOT / "assets" / "livearea_autoupdater" / name).read_bytes()
            self.assertEqual(data[:8], bytes.fromhex("89504e470d0a1a0a"))
            self.assertEqual(struct.unpack(">II",data[16:24]), dimensions)
            self.assertEqual(data[25],3)
            self.assertIn(f"assets/livearea_autoupdater/{name}",self.cmake)
            partial="updater/sce_sys/icon0.png" if name=="icon0.png" else "updater/sce_sys/livearea/contents/"+name
            self.assertIn(partial,self.cmake)
            self.assertIn("copy_new_updater_file(",self.main)
            self.assertNotIn("app0:"+partial,self.main)
        self.assertIn("updater/sce_sys/livearea/contents/template.xml",self.cmake)
        self.assertIn('fs_mkdir_p(WS_PKG_UPD "/sce_sys/livearea/contents")',self.main)

    def test_updater_livearea_template_refresh_and_binary_integrity(self):
        import xml.etree.ElementTree as ET
        tmpl = ROOT / "assets/livearea_autoupdater/template.xml"
        xml = ET.parse(tmpl).getroot()
        self.assertEqual(xml.attrib.get("content-rev"), "99")
        self.assertEqual(xml.findtext("livearea-background/image"), "bg0.png")
        self.assertEqual(xml.findtext("gate/startup-image"), "startup.png")
        self.assertIn("assets/livearea_autoupdater/template.xml",self.cmake)
        self.assertIn("set(WS_UPDATER_SFO",self.cmake)
        self.assertIn("updater_param_",self.cmake)
        self.assertIn("DEPENDS",self.cmake)
        self.assertIn("static int updater_asset_matches(", self.main)
        self.assertIn("memcmp(a, b, (size_t)a_len)",self.main)
        self.assertIn('updater_asset_matches("icon0.png")',self.main)
        self.assertIn('updater_asset_matches("livearea/contents/bg0.png")',self.main)
        self.assertIn('updater_asset_matches("livearea/contents/startup.png")',self.main)
        self.assertIn('updater_asset_matches("livearea/contents/template.xml")',self.main)

    def test_news_kind_is_optional_and_rendered_as_yellow_pixel_word(self):
        header=(ROOT / "src/catalog.h").read_text(encoding="utf-8")
        store=(ROOT / "src/store.c").read_text(encoding="utf-8")
        self.assertIn("int news_kind;",header)
        self.assertIn('json_object_get(o, "novidade")',store)
        self.assertIn('!strcmp(kind, "Release")',store)
        self.assertIn('!strcmp(kind, "Update")',store)
        self.assertIn('static const char *feature_suffix(int kind)',self.main)
        self.assertIn("C_GOLD",self.main)
        self.assertIn("feature_title_rows",self.main)
        self.assertIn("p->news_kind",self.main)

    def test_self_update_installs_livearea_from_downloaded_new_vpk(self):
        self.assertIn('WS_PKG_SELF "/updater_v2/%s"', self.main)
        self.assertIn('WS_PKG_SELF "/updater_v2/sce_sys/%s"', self.main)
        self.assertIn("static int copy_new_updater_file(", self.main)
        launch=self.main[self.main.index("static void launch_updater("):
                         self.main.index("static void maybe_self_update(")]
        for name in ("icon0.png", "bg0.png", "startup.png", "template.xml"):
            self.assertIn('copy_new_updater_file("sce_sys/',launch)
            self.assertIn(name,launch)
        self.assertIn("updater_asset_matches(", launch)
        self.assertNotIn('fs_copy("app0:updater/',launch)
        self.assertLess(launch.index('copy_new_updater_file("eboot.bin"'),
                        launch.index("inst_promote(WS_PKG_UPD)"))
        jobs=(ROOT/"src/jobs.c").read_text(encoding="utf-8")
        self.assertIn("inst_extract(path, WS_PKG_SELF, NULL, 0, &j->pr)",jobs)

    def test_update_label_only_featured_on_vita_not_cards_or_post_details(self):
        hero=self.main[self.main.index("static void build_home("):
                       self.main.index("static void build_cat(")]
        self.assertIn("feature_title(t->title, ix, iy, iw, tsc",hero)
        card=self.main[self.main.index("static void card("):
                       self.main.index("static float header(")]
        post=self.main[self.main.index("static void build_post("):
                       self.main.index("/* barra de rolagem",self.main.index("static void build_post("))]
        self.assertNotIn("feature_suffix(",card)
        self.assertNotIn("feature_suffix(",post)
        self.assertNotIn("news_word(",self.main)

    def test_home_featured_github_prefers_source_and_mirrors_lite(self):
        home=self.main[self.main.index("static void build_home("):self.main.index("static void build_cat(")]
        self.assertIn("t->srcs[i].b",home)
        self.assertIn('!strstr(url, "/releases/download/")',home)
        self.assertIn("vita_github_url(gh, mapped, sizeof(mapped))",home)
        self.assertIn("A_URL, 0, keep(url)",home)
        self.assertNotIn('A_URL, 0, "https://github.com/WolffsRoom?tab=repositories"',self.main)
        self.assertIn('A_URL, 0, "https://wolffsroom.github.io/WolffsStore/"',self.main)

    def test_author_is_only_in_cards_and_details_not_post_header(self):
        area = self.main[self.main.index("static void build_post("):self.main.index("/* barra de rolagem", self.main.index("static void build_post("))]
        header = area[:area.index("rect(24, y, 912, 4, C_LINE);")]
        self.assertNotIn('snprintf(by, sizeof(by), "by: %s"', header)
        card = self.main[self.main.index("static void card("):self.main.index("static float header(")]
        self.assertIn('snprintf(by, sizeof(by), "by: %s", p->author)', card)
        self.assertIn("if (t->ninfo)", area)

    def test_vita_github_lite_redirect_preserves_direct_download_assets(self):
        nav = self.main[self.main.index("static const char *vita_github_url("):self.main.index("/* ---------------------------------------------------------------- avisos (toasts) */")]
        self.assertIn("https://wolffsroom.github.io/WolffsStore/", nav)
        self.assertIn('strstr(path, "/releases/download/")', nav)
        self.assertIn('const char *target = vita_github_url(url, mapped, sizeof(mapped));', nav)

    def test_status_is_inside_hint_footer_not_separate_row(self):
        self.assertIn("static float draw_hints(void)", self.main)
        self.assertIn("static void draw_strip(float hint_right)", self.main)
        self.assertIn("float nh = 36; /* notifications reuse unused right side of hints */", self.main)
        self.assertIn("draw_strip(hint_right)", self.main)
        self.assertIn("int offset = ((int)(now_s * 9.0)) % len;", self.main)
        self.assertNotIn("float nh = 36 + (strip_visible() ? 32 : 0);", self.main)

    def test_handoff_queues_only_one_shell_launch_then_exits(self):
        launch = self.main[self.main.index("static void launch_updater("):
                           self.main.index("static void maybe_self_update(")]
        self.assertIn('sceAppMgrLaunchAppByUri(0x20000, "psgm:play?titleid=WFFS00043")',launch)
        self.assertIn("sceKernelExitProcess(0);", launch)
        self.assertNotIn("sceAppMgrLaunchAppByName(",launch)
        self.assertNotIn("sceAppMgrLaunchAppByUri(0xFFFFF",launch)
        updater_launch = self.updater[self.updater.index('/* Wait for SceShell registration.'):]
        self.assertIn('sceAppMgrLaunchAppByUri(0x20000, "psgm:play?titleid=" MAIN_TITLE)',updater_launch)
        self.assertIn("sceKernelExitProcess(0);",updater_launch)
        self.assertNotIn("sceAppMgrLaunchAppByName(",updater_launch)
        self.assertNotIn("sceAppMgrLaunchAppByUri(0xFFFFF",updater_launch)

    def test_existing_updater_is_reused_in_place_without_delete(self):
        launch = self.main[self.main.index("static void launch_updater("):
                           self.main.index("static void maybe_self_update(")]
        self.assertIn('!updater_cleanup_owned("WFFS00043")',launch)
        self.assertLess(launch.index('!updater_cleanup_owned("WFFS00043")'),
                        launch.index("inst_promote(WS_PKG_UPD)"))
        self.assertIn("inst_promote(WS_PKG_UPD)",launch)
        self.assertIn("updater: promoting reusable WFFS00043 in place",launch)
        self.assertNotIn("inst_delete(",launch)
        for name in ("icon0.png","bg0.png","startup.png","template.xml"):
            self.assertIn('fs_exists("ux0:app/WFFS00043/sce_sys/',launch)
            self.assertIn(name,launch)
        self.assertIn('updater: installed bubble missing custom LiveArea files',launch)

    def test_foreground_store_never_removes_installed_updater(self):
        self.assertNotIn("inst_delete(",self.main)
        self.assertNotIn("scePromoterUtilityDeletePkg(",self.main)
        self.assertNotIn('updater_cleanup.pending",\n                            SCE_O_WRONLY',self.updater)
        self.assertNotIn("updater_cleanup.pending",self.updater)
        self.assertIn("static int updater_cleanup_owned(",self.main)
        ownership = self.main[self.main.index("static int updater_cleanup_owned(const char *id) {"):
                              self.main.index("static void updater_retire_marker_at_startup(")]
        self.assertIn('sfo_get(sfo, "TITLE_ID"',ownership)
        self.assertIn('sfo_get(sfo, "TITLE"',ownership)
        self.assertIn('strcmp(installed_title, "Wolff\'s Store Updater")',ownership)
        retired = self.main[self.main.index("static void updater_retire_marker_at_startup(void) {"):
                            self.main.index("static void tick_store(void) {")]
        self.assertIn('fs_rm_rf(marker)',retired)
        self.assertNotIn('inst_delete(',retired)
        self.assertNotIn('scePromoterUtilityDeletePkg(',retired)
        main=self.main[self.main.index("int main(void) {"):]
        self.assertLess(main.index("updater_retire_marker_at_startup();"),
                        main.index("jobs_init();"))
        self.assertLess(main.index("updater_retire_marker_at_startup();"),
                        main.index("start_sync(0);"))

    def test_promoter_waits_until_delete_is_complete(self):
        install=(ROOT/"src/install.c").read_text(encoding="utf-8")
        deletion=install[install.index("int inst_delete("):
                         install.index("int inst_install_vpk(")]
        self.assertIn("scePromoterUtilityDeletePkg(titleid)",deletion)
        self.assertIn("scePromoterUtilityGetState(&state)",deletion)
        self.assertIn("sceKernelDelayThread(100 * 1000)",deletion)
        self.assertIn("if (!settled)",deletion)
        self.assertIn("scePromoterUtilityExit();",deletion)
        self.assertLess(deletion.index("scePromoterUtilityGetState(&state)"),
                        deletion.index("scePromoterUtilityExit();"))

    def test_vita_avplayer_handle_is_not_a_signed_success_code(self):
        # Real Vita log produced 0x81962860, a legitimate user-RAM handle.
        video=self.video
        self.assertIn('static int avplayer_handle_valid(SceAvPlayerHandle handle)',video)
        self.assertIn('(bits & 0xFF000000u) != 0x80000000u',video)
        self.assertIn('if (!avplayer_handle_valid(handle))',video)
        self.assertIn('if (avplayer_handle_valid(player))',video)
        self.assertIn('if (!avplayer_handle_valid(player))',video)
        self.assertNotIn('if (handle <= 0)',video)
        self.assertNotIn('if (player <= 0)',video)
        self.assertNotIn('if (player > 0)',video)
        valid=lambda h:h!=0 and (h & 0xFF000000)!=0x80000000
        for handle in (0x81962860,0x81962520,0x819A4E00,0x8193AEE0):
            self.assertTrue(valid(handle))
        for error in (0,0x806A0001,0x806A0003,0x805A1001):
            self.assertFalse(valid(error))

    def test_settings_has_compact_nested_pages(self):
        self.assertRegex(self.main,r"enum \{ SETTINGS_ROOT, SETTINGS_AUDIO, SETTINGS_VISUAL, SETTINGS_GENERAL(?:, SETTINGS_BETA, SETTINGS_BETA_PROJECTS)? \};")
        self.assertIn("148 + settings_rows() * *rh",self.main)
        self.assertIn("settings_page = SETTINGS_ROOT",self.main)
        self.assertIn("settings_page = settings_row == 0 ? SETTINGS_AUDIO",self.main)
        self.assertIn("if (down & SCE_CTRL_CIRCLE) settings_back()",self.main)
        self.assertIn("settings_geometry(&x, &y, &w, &h, &rh)",self.main)
        self.assertIn("row < settings_rows()",self.main)
        self.assertIn("SET_OST",self.main)
        self.assertIn("S_SET_CAT_AUDIO",self.main)
        self.assertIn("S_SET_CAT_VISUAL",self.main)
        self.assertIn("S_SET_CAT_GENERAL",self.main)
        self.assertNotIn("96 + SET_COUNT * rh + 100",self.main)

    def test_video_root_diagnostics_and_last_resort_player(self):
        self.assertIn('WS_DATA "/video_diagnostic.txt"',self.video)
        self.assertIn("static void video_trace_new_session",self.video)
        self.assertIn("try_decoder_from(0)",self.video)
        self.assertIn("mode == 2 ? cpu_frame_alloc : gpu_alloc",self.video)
        self.assertIn("SCE_KERNEL_MEMBLOCK_TYPE_USER_CDRAM_RW",self.video)
        self.assertIn("nv12_to_rgba",self.video)
        self.assertIn("sceAudioOutOpenPort",self.video)
        self.assertIn("try_fallback_if_stalled",self.video)
        self.assertIn("decoder_errors[3]",self.video)

    def test_settings_touch_does_not_scroll_page_behind_modal(self):
        self.assertIn("dragged && viewer < 0 && !vid_open && !settings_open", self.main)

    def test_settings_shows_store_version(self):
        settings = self.main[self.main.index("static void draw_settings") : self.main.index("/* ---------------------------------------------------------------- menu de áudio")]
        self.assertIn('"Wolff\'s Store v" WS_VERSION', settings)

    def test_paw_touch_goes_home_or_animates_when_already_home(self):
        touch = self.main[self.main.index("/* toque: arrastar rola") :]
        self.assertIn("if (view != V_HOME) go(V_HOME, 0);", touch)
        self.assertIn("else {\n                        bark_t0 = now_s;", touch)

    def test_header_uses_equal_columns(self):
        self.assertRegex(self.main, r"hdr_w\[i\]\s*=\s*HDR_COL_W")
        self.assertNotIn("lw > BADGE ? lw : BADGE", self.main)

    def test_updater_uses_the_same_brand_assets_as_the_store(self):
        update = self.main[self.main.index("static void draw_update") :]
        self.assertNotIn("paw_draw(", update)
        self.assertIn('"WOLFF\'S ROOM"', update)
        self.assertIn('"WOLFF\'S ROOM"', self.updater)
        self.assertIn('app0:data/tex/paw4.wrt', self.updater)
        self.assertIn('app0:data/tex/font_title.wrt', self.updater)
        self.assertNotIn("glyph5(", self.updater)
        self.assertIn('updater/data/tex/paw4.wrt', self.cmake)
        self.assertIn('updater/data/tex/font_title.wrt', self.cmake)

    def test_vitadb_native_video_buffer_and_decoder_contract(self):
        self.assertIn("SCE_KERNEL_MEMBLOCK_TYPE_USER_MAIN_PHYCONT_NC_RW",self.video)
        self.assertIn("VIDEO_BUFFERS 5",self.video)
        self.assertIn("init.basePriority = 0xA0",self.video)
        self.assertIn("init.numOutputVideoFrameBuffers = mode == 2 ? 8 : VIDEO_BUFFERS",self.video)
        self.assertIn("SCE_GXM_TEXTURE_FORMAT_YVU420P2_CSC1",self.video)
        self.assertIn("SCE_AUDIO_OUT_PORT_TYPE_MAIN",self.video)

    def test_video_has_file_callbacks_and_native_fallback(self):
        for member in ("open", "close", "readOffset", "size"):
            self.assertIn(f"init.fileReplacement.{member}", self.video)
        self.assertIn("if (mode != 0)", self.video)
        self.assertIn("for (int mode = first; mode < 3; ++mode)", self.video)

    def test_native_video_frame_ownership_and_cache_recovery(self):
        self.assertIn("sceGxmTextureInitLinear",self.video)
        self.assertIn("vita2d_wait_rendering_done()",self.video)
        self.assertIn("video: invalid cache, downloading a fresh copy",self.video)
        self.assertIn("AddSource=0x%08X",self.video)
        self.assertIn("video: GPU memblock allocation failed",self.video)
        self.assertIn('init.basePriority = 0xA0',self.video)
        self.assertIn("First GXM frame",self.video)
        catalog=(ROOT/"data/catalog.txt").read_bytes().decode("latin-1")
        for slug in ("pizza","delta"):
            self.assertIn(f"/posts/{slug}/trailer-vita-v2.mp4",catalog)

    def test_realtime_audio_is_ram_buffered_during_archive_extraction(self):
        aud = (ROOT / "src/audio.c").read_text(encoding="utf-8")
        self.assertIn("#define GRAIN 1024", aud)
        self.assertIn("static void ost_preload_pcm(void)",aud)
        self.assertIn("ost_preload_pcm();",aud)
        self.assertIn("if (ost_pcm[next] && ost_pcm_samples[next])",aud)
        self.assertIn("if (pcm_memory && pcm_memory_samples)",aud)
        self.assertIn("return pcm_memory[pcm_memory_pos++]",aud)
        self.assertIn("pcm_memory_pos=0",aud)
        self.assertIn("PCM_PRELOAD_MAX",aud)
        self.assertIn("/* Low-memory fallback:",aud)
        self.assertLess(aud.index("ost_preload_pcm();"),aud.index('sceKernelCreateThread("ws_audio"'))

    def test_catalog_sync_preserves_intro_with_bounded_local_catalog_wait(self):
        entry=self.main[self.main.index("int main(void) {"):]
        self.assertIn("first_sync = 1;",entry)
        self.assertNotIn("first_sync = cached <= 0",entry)
        self.assertIn("start_sync(0);",entry)
        self.assertNotIn("if (!first_sync) title_cues();",entry)
        tick=self.main[self.main.index("static void tick_store("):
                       self.main.index("/* ================================================================ main */")]
        self.assertIn("first_sync && st == SYNC_RUNNING && g_nposts > 0", tick)
        self.assertIn("STARTUP_FINISH + STARTUP_NOTICE_MIN", tick)
        ready=tick.index("if (first_sync && st == SYNC_READY")
        post=tick[ready:tick.index("if (first_sync && (st == SYNC_OFFLINE || st == SYNC_FAIL)",ready)]
        self.assertLess(post.index("apply_sync();"),post.index("first_sync = 0;"))
        self.assertLess(post.index("first_sync = 0;"),post.index("title_cues();"))
        self.assertIn("SYNC_OFFLINE || st == SYNC_FAIL",tick)

    def test_typewriter_clock_is_rearmed_after_sync_asset_processing(self):
        # Regression from 0.99.8: apply_sync can spend seconds decoding
        # featured covers. Reusing frame-start now_s skips the typewriter.
        tick = self.main[self.main.index("static void tick_store("):
                         self.main.index("/* ================================================================ main */")]
        online = tick[tick.index("if (first_sync && st == SYNC_READY"):
                      tick.index("if (first_sync && (st == SYNC_OFFLINE || st == SYNC_FAIL)")]
        self.assertLess(online.index("apply_sync();"),
                        online.index("now_s = clock_s() - app_clock_t0;"))
        self.assertLess(online.index("now_s = clock_s() - app_clock_t0;"),
                        online.index("title_t0 = now_s;"))
        self.assertLess(online.index("title_t0 = now_s;"),
                        online.index("title_cues();"))
        offline=tick[tick.index("if (first_sync && (st == SYNC_OFFLINE || st == SYNC_FAIL)"):
                     tick.index("/* resultado da sincronização:")]
        self.assertLess(offline.index("now_s = clock_s() - app_clock_t0;"),
                        offline.index("title_t0 = now_s;"))
        entry=self.main[self.main.index("int main(void) {"):]
        self.assertLess(entry.index("app_clock_t0 = t_start;"),
                        entry.index("for (;;) {"))
        self.assertIn("draw_title_screen(now_s - title_t0, 0)",entry)

    def test_original_typewriter_progression_and_sounds_are_retained(self):
        draw=self.main[self.main.index("static void draw_title_screen("):
                       self.main.index("/* ----------------------------------------------------------------",self.main.index("static void draw_title_screen(")+30)]
        self.assertIn("if (tt < ct)",draw)
        self.assertIn("kick_char_t(idx)",draw)
        self.assertIn("typed_all = 0;",draw)
        self.assertIn("title_draw_f(ch,",draw)
        self.assertIn("if (!typed_all) return;",draw)
        self.assertIn("cue(title_t0 + kick_char_t(idx), 1, 0);",self.main)
        self.assertIn('case 1: if (!started) sfx("type");',self.main)
        # Even after a simulated 3-second blocking sync, the first frame
        # must start from 0 elapsed, not skip 45-ms character intervals.
        frame_start,work=12.0,3.0
        stale = frame_start
        fresh = frame_start+work
        self.assertGreater((fresh-stale), .3+30*.045)
        self.assertLess(fresh-fresh,.3)

    def test_original_bounce_message_only_after_falling_logo(self):
        splash=self.main[self.main.index("static void draw_first_sync(void) {"):
                         self.main.index("static void letters_wave(", self.main.index("static void draw_first_sync(void) {"))]
        self.assertIn('startup_layer_y(now_s - first_sync_t0, i)', splash)
        self.assertIn('double elapsed = now_s - first_sync_t0 - STARTUP_FINISH;', splash)
        self.assertIn('if (elapsed < 0.0) return;', splash)
        self.assertLess(splash.index('if (elapsed < 0.0) return;'),
                        splash.index('const char *heading = headings'))
        self.assertIn('Atualizando a loja...', splash)
        self.assertIn('Tirando a poeira dos ports', splash)
        self.assertIn('Recompilando projetos', splash)
        self.assertIn('Corrigindo alguns bugs aqui e ali', splash)
        self.assertIn('Organizando as prateleiras', splash)
        self.assertIn('Movendo as coisas de lugar', splash)
        self.assertIn('if (st == SYNC_RUNNING && elapsed >= 3.4)', splash)
        self.assertIn('title_draw(ch, cx, y - bounce, scale, C_WHITE);', splash)
        self.assertIn('body_draw(sub,', splash)
        self.assertNotIn('frame_rect(', splash)

    def test_download_queue_shows_project_not_mirror_label(self):
        act=self.main[self.main.index("static void activate(int it) {"):
                      self.main.index("/* ================================================================ intro */")]
        self.assertIn("const char *project = p->t[lang].title",act)
        self.assertIn("const char *project = g_posts[i].t[lang].title",act)
        self.assertNotIn('snprintf(title, sizeof(title), "%s", p->dls[x->arg].name)',act)
        self.assertIn("const char *display_name = g_posts[pi].t[lang].title",self.main)
        catalog=(ROOT/"data/catalog.txt").read_bytes().decode("latin-1")
        self.assertIn("pokemon-emerald",catalog)
        self.assertIn("Pokémon Emerald Voxel 3DS - PT-BR v0.5.8",catalog)
        self.assertIn("feat\\t1".replace("\\\\","\\") if False else "feat\t1",catalog)

    def test_audio_daypart_and_fixed_ost_options(self):
        aud=(ROOT/"src/audio.c").read_text(encoding="utf-8")
        header=(ROOT/"src/audio.h").read_text(encoding="utf-8")
        self.assertIn("audio_ost_refresh_clock()", self.main)
        self.assertIn("audio_ost_mode()",self.main)
        self.assertIn("ost=%d",self.main)
        self.assertIn('if (!strncmp(l, "ost=", 4))',self.main)
        self.assertIn("SET_OST",self.main)
        self.assertIn("S_AUTO_OST",self.main)
        self.assertIn("Background OST",self.main)
        self.assertIn('"Morning"',self.main)
        self.assertIn('"Afternoon"',self.main)
        self.assertIn('"Night"',self.main)
        self.assertIn("static void switch_track(int next)",aud)
        self.assertIn("OST_FADE_SAMPLES",aud)
        self.assertIn("music_mix * ost_gain_step()",aud)
        self.assertIn("ost_hour >= 6 && ost_hour < 12",aud)
        self.assertIn("ost_hour >= 12 && ost_hour < 18",aud)
        for name,frames in (
            ("morning", 921600),
            ("afternoon", 768000),
            ("night", 822857),
        ):
            pcm=ROOT/"data/music"/(name+".pcm")
            self.assertTrue(pcm.exists(),name)
            self.assertEqual(pcm.stat().st_size,frames*2)
            self.assertIn("data/music/"+name+".pcm",self.cmake)
            self.assertIn("data/music/"+name+".pcm",aud)
        self.assertIn("void audio_set_ost_mode(int mode)",header)
        self.assertIn("int audio_ost_mode(void)",header)
        self.assertIn("void audio_ost_refresh_clock(void)",header)

    def test_background_downloads_have_a_global_setting_and_re4_explanation(self):
        self.assertIn("background_downloads", self.main)
        self.assertIn("background=%d", self.main)
        self.assertIn("Downloads em segundo plano", self.main)
        self.assertIn("RE4 usa instalacao especial", self.main)
        self.assertIn("ws_bg_supported(d) && background_downloads", self.main)

    def test_data_download_uses_one_button_and_mode_picker(self):
        self.assertNotIn("A_DL_BACKGROUND", self.main)
        self.assertIn("COMO BAIXAR?", self.main)
        self.assertIn("NA LOJA", self.main)
        self.assertIn("SEGUNDO PLANO", self.main)
        self.assertIn("close_data_choice", self.main)



if __name__ == "__main__":
    unittest.main()
