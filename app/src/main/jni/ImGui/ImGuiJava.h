

extern "C" {

JNIEXPORT void JNICALL
Java_Dzz_zukebr_cheat_GLES3JNIView_init(JNIEnv* env, jclass cls) {
if (g_Initialized) return;
if (dmz_core_api_version() != 1u) {
    jclass error = env->FindClass("java/lang/UnsatisfiedLinkError");
    if (error) env->ThrowNew(error, "DMZCore API incompatible (expected version 1)");
    return;
}
ZukeBR::ResetDmzLogoTexture();

IMGUI_CHECKVERSION();
ImGui::CreateContext();
ImGuiIO& io = ImGui::GetIO();
io.IniFilename = nullptr;


ImGuiStyle& style = ImGui::GetStyle();
static ImGuiStyle ref_saved_style;

style.WindowTitleAlign = ImVec2(0.500f, 0.500f);

style.ScaleAllSizes(g_MenuScale);
io.FontGlobalScale = g_MenuScale;

SetZukeRedTheme();   // theme global rouge/noir (plus de violet)

//ImGui::GetStyle().ScaleAllSizes(3.0f);

InitTexture();

    static ImVector<ImWchar> ranges;
    ImFontGlyphRangesBuilder builder;
    builder.AddRanges(io.Fonts->GetGlyphRangesDefault());
    builder.AddRanges(io.Fonts->GetGlyphRangesCyrillic());
    builder.BuildRanges(&ranges);

    ImFontConfig font_cfg;
    font_cfg.FontDataOwnedByAtlas = false;

    font_cfg.OversampleH = 2;
    font_cfg.OversampleV = 2;

    io.Fonts->AddFontFromMemoryCompressedTTF(
            Emb_GoogleSansData(),          // EmbeddedData.cpp
            Emb_GoogleSansSize(),
            22.0f,
            &font_cfg,
            ranges.Data
    );

    static const ImWchar icons_ranges[] = {0x0020, 0x00FF, 0x0100, 0x017F, 0xe000, 0xf538, 0xf7f9, 0xf8ff, 0x01, 0xffff, 0};

    ImFontConfig icons_config;
    icons_config.MergeMode = true;
    icons_config.PixelSnapH = true;
    icons_config.GlyphMinAdvanceX = 22.0f;
    icons_config.OversampleH = 2.5;
    icons_config.OversampleV = 2.5;
    icons_config.FontDataOwnedByAtlas = false;

    io.Fonts->AddFontFromMemoryCompressedTTF(
            Emb_FontAwesome5Data(),        // EmbeddedData.cpp
            Emb_FontAwesome5Size(),
            22.0f,
            &icons_config,
            icons_ranges
    );

    ImFontConfig icon_cfg_fa6;
    icon_cfg_fa6.MergeMode = true;
    icon_cfg_fa6.PixelSnapH = true;
    static const ImWchar icon_ranges_fa6[] = {ICON_MIN_FA, ICON_MAX_FA, 0x0};

    io.Fonts->AddFontFromMemoryCompressedBase85TTF(
            Emb_FontAwesome6Base85(),      // EmbeddedData.cpp
            22.0f,
            &icon_cfg_fa6,
            icon_ranges_fa6
    );

ImGui_ImplAndroid_Init(nullptr);
ImGui_ImplOpenGL3_Init("#version 300 es");

// Clavier natif : on lie la classe Java recue ici (GLES3JNIView) -> aucun FindClass
// depuis un thread natif. Ancien GLES3JNIView injecte = methodes absentes = repli ImGui.
KeyboardBindClass(env, cls);

g_Initialized = true;
ZukeInput::System().SetEnabled(true);
LoadTraceNote("Overlay ZUKE BR initialise");
}

JNIEXPORT void JNICALL
Java_Dzz_zukebr_cheat_GLES3JNIView_resize(JNIEnv* env, jclass clazz, jint width, jint height) {
g_Width = width;
g_Height = height;
glViewport(0, 0, width, height);
ImGui::GetIO().DisplaySize = ImVec2((float)width, (float)height);
}

JNIEXPORT void JNICALL
Java_Dzz_zukebr_cheat_GLES3JNIView_MotionEventClick(JNIEnv* env, jclass clazz, jboolean down, jfloat PosX, jfloat PosY){
ZukeInput::Event event{ZukeInput::Kind::Button};
event.x = PosX; event.y = PosY; event.down = down;
ZukeInput::System().Enqueue(event);
}

// Mouse hover or pointer movement; queued for the GL thread.
JNIEXPORT void JNICALL
Java_Dzz_zukebr_cheat_GLES3JNIView_MotionEventPos(JNIEnv* env, jclass clazz, jfloat PosX, jfloat PosY){
ZukeInput::Event event{ZukeInput::Kind::Position};
event.x = PosX; event.y = PosY;
ZukeInput::System().Enqueue(event);
}

// Legacy vertical wheel entry point.
JNIEXPORT void JNICALL
Java_Dzz_zukebr_cheat_GLES3JNIView_MotionEventScroll(JNIEnv* env, jclass clazz, jfloat delta){
ZukeInput::Event event{ZukeInput::Kind::Wheel};
event.action = 1; // legacy call keeps the current pointer position
event.vertical = delta;
ZukeInput::System().Enqueue(event);
}

JNIEXPORT void JNICALL
Java_Dzz_zukebr_cheat_GLES3JNIView_MotionEventTouch(JNIEnv*, jclass, jint action, jint fingers,
        jfloat x, jfloat y, jfloat slop) {
ZukeInput::Event event{ZukeInput::Kind::Touch};
event.action = action; event.fingers = fingers;
event.x = x; event.y = y; event.slop = slop;
ZukeInput::System().Enqueue(event);
}

JNIEXPORT void JNICALL
Java_Dzz_zukebr_cheat_GLES3JNIView_MotionEventWheel(JNIEnv*, jclass,
        jfloat x, jfloat y, jfloat horizontal, jfloat vertical) {
ZukeInput::Event event{ZukeInput::Kind::Wheel};
event.x = x; event.y = y; event.horizontal = horizontal; event.vertical = vertical;
ZukeInput::System().Enqueue(event);
}

// Retorna a hitbox combinada (Botão + Menu se estiver aberto)
JNIEXPORT jstring JNICALL
        Java_Dzz_zukebr_cheat_GLES3JNIView_getWindowRect(JNIEnv *env, jclass clazz) {
char result[256];
const ZukeInput::Bounds bounds = ZukeInput::System().ReadBounds();
if (bounds.w > 0 && bounds.h > 0) {
sprintf(result, "%d|%d|%d|%d", bounds.x, bounds.y, bounds.w, bounds.h);
} else {
sprintf(result, "0|0|0|0");
}
return env->NewStringUTF(result);
}

JNIEXPORT void JNICALL
Java_Dzz_zukebr_cheat_GLES3JNIView_step(JNIEnv* env, jclass clazz) {
if (!g_Initialized) return;


UpdateMobileScale();

ImGui_ImplOpenGL3_NewFrame();
ImGui_ImplAndroid_NewFrame(g_Width, g_Height);
ZukeInput::System().BeginFrame();
ImGui::NewFrame();

PollNativeKeyboard();   // recopie le texte du clavier natif (no-op si aucun dialogue ouvert)



    // ── DELAI 30s : la bulle (icone) ET le menu n'apparaissent qu'apres 30 secondes
    //    de jeu (ImGui::GetTime = temps depuis le demarrage du rendu). Avant, le mod
    //    reste invisible et inactif (aucune icone, menu ferme).
        OpenIcon();
        if (g_ShowMenu) {
            DrawMenu();
        }
        {   // fermeture du menu : sauvegarde auto (curseurs vitesse / camera / taille...)
            static bool s_wasShown = false;
            if (s_wasShown && !g_ShowMenu && !g_FirstSetupNeeded) SaveConfig();
            s_wasShown = g_ShowMenu;
        }
 

	if (!g_MenuFullscreen && !g_UseNativeKeyboard && !g_kbInlineActive && !g_kbOpen)
        DrawVirtualKeyboard();
	
RenderToasts();   // notifications premium (au-dessus de tout, meme menu ferme)
// Overlay de diagnostic masque volontairement ; journal interne conserve.

// 3. ATUALIZA A HITBOX (Isso vai funcionar automaticamente com a imagem!)
UpdateUnionRect();
ZukeInput::System().PublishBounds(g_UnionX, g_UnionY, g_UnionW, g_UnionH);
ZukeInput::System().EndFrame();


ImGui::Render();
glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
glClear(GL_COLOR_BUFFER_BIT);
ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}

JNIEXPORT void JNICALL
Java_Dzz_zukebr_cheat_GLES3JNIView_imgui_1Shutdown(JNIEnv* env, jclass clazz) {
if (!g_Initialized) return;
ZukeInput::System().SetEnabled(false);
ZukeBR::ResetDmzLogoTexture(true);
ImGui_ImplOpenGL3_Shutdown();
ImGui_ImplAndroid_Shutdown();
ImGui::DestroyContext();
g_Initialized = false;
}

}
