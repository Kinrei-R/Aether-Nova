/* Menus: main, ship select, settings, how-to, pause. Immediate-mode buttons and sliders. */
enum { SC_MAIN, SC_SHIP, SC_SETTINGS, SC_HOWTO, SC_PAUSE, SC_CINE };
static int g_screen = SC_MAIN, g_back = SC_MAIN, g_pick, g_confirm, g_res = 1, g_full, g_vsync = 1;
static int ui_id, ui_focus, ui_count, ui_adj;
static bool ui_click, ui_down, ui_enter, ui_moved, g_has_run, g_quit;
static SDL_Window* win;
static int p_full, p_res, p_vsync, g_last_w, g_last_h, g_reveal = -1;
typedef struct { const char* text; int theme; } Scene; /* theme: 0 planet, 1 sun, 2 flight, 3 eclipse */
static const Scene INTRO[] = {
    {"YEAR 2417. THE AETHER GATES ONCE LINKED A THOUSAND WORLDS.", 0},
    {"THEN THE SOVEREIGN WOKE. ITS CITADEL SEIZED EVERY GATE AND SEALED THE SECTORS, ONE BY ONE.", 3},
    {"FOUR SECTORS STAND BETWEEN THE LAST FREE FLEET AND THE CITADEL CORE.", 1},
    {"PILOT KINREI, YOU ARE THE LAST VANGUARD. WAKE THE BEACONS. OPEN THE GATES. END THE SOVEREIGN.", 2}};
static const Scene OUTRO[] = {
    {"THE SOVEREIGN FALLS SILENT. ACROSS THE SECTORS, THE GATES BEGIN TO GLOW.", 3},
    {"A SIGNAL ANSWERS FROM BEYOND THE RIM: GATE NETWORK RESTORED. WELCOME HOME, PILOT.", 1},
    {"THE ODYSSEY IS NOT OVER. IT HAS ONLY JUST BEGUN. TO BE CONTINUED.", 2}};
static const Scene* g_cine;
static int g_cine_n, g_cine_after;
static double g_cine_t;
static const int RES[5][2] = {{960, 640}, {1180, 780}, {1366, 768}, {1600, 900}, {1920, 1080}};

static void go(int sc) { g_screen = sc; ui_focus = 0; }
static void open_settings(int back) { g_back = back; p_full = g_full; p_res = g_res; p_vsync = g_vsync; go(SC_SETTINGS); }
static void clear_input(void) { memset(g_keys, 0, sizeof(g_keys)); g_mouse_down = false; g_pressed = 0; }
static void start_run(void) { g_has_run = true; g_state = STATE_PLAYING; clear_input(); load_sector(0, true); }
static void resume(void) { clear_input(); g_state = STATE_PLAYING; }
static void pause_game(void) { clear_input(); g_state = STATE_PAUSED; g_confirm = 0; go(SC_PAUSE); }
static void begin_cine(const Scene* s, int n, int after) {
    g_cine = s; g_cine_n = n; g_cine_after = after; g_cine_t = 0;
    clear_input(); g_state = STATE_MENU; go(SC_CINE);
}
static void end_cine(void) {
    if (!g_cine) return;
    g_cine = NULL;
    if (g_cine_after == 0) start_run(); else { g_state = STATE_MENU; go(SC_MAIN); }
}

static void settings_path(char* out, size_t n) {
    char* p = SDL_GetPrefPath("Kinrei", "AetherNova");
    snprintf(out, n, "%ssettings.cfg", p ? p : "");
    SDL_free(p);
}
static void settings_save(void) { /* format: version master music sfx shake res fullscreen vsync */
    char p[600];
    settings_path(p, sizeof p);
    FILE* f = fopen(p, "w");
    if (!f) return;
    fprintf(f, "1 %.2f %.2f %.2f %.2f %d %d %d\n", g_vol_master, g_vol_music, g_vol_sfx, g_shake_scale, g_res, g_full, g_vsync);
    fclose(f);
}
static void settings_load(void) {
    char p[600];
    int ver, res, full, vs;
    float a, b, c, d;
    settings_path(p, sizeof p);
    FILE* f = fopen(p, "r");
    if (!f) return;
    if (fscanf(f, "%d %f %f %f %f %d %d %d", &ver, &a, &b, &c, &d, &res, &full, &vs) == 8 && ver == 1) {
        g_vol_master = a; g_vol_music = b; g_vol_sfx = c; g_shake_scale = d;
        g_res = res >= 0 && res < 5 ? res : 1; g_full = full != 0; g_vsync = vs != 0;
    }
    fclose(f);
}
static void apply_display(void) {
    SDL_SetWindowFullscreen(win, g_full != 0);
    if (!g_full) SDL_SetWindowSize(win, RES[g_res][0], RES[g_res][1]);
    SDL_SetRenderVSync(gx_ren, g_vsync);
}
static void fit_view(void) { /* logical width follows the window shape, so fullscreen fills the screen */
    int pw, ph;
    SDL_GetWindowSizeInPixels(win, &pw, &ph);
    if (pw == g_last_w && ph == g_last_h) return;
    g_last_w = pw; g_last_h = ph;
    int w = (int)(HEIGHT * (double)pw / (double)(ph > 0 ? ph : 1));
    g_w = w < 1080 ? 1080 : (w > 1820 ? 1820 : w);
    SDL_SetRenderLogicalPresentation(gx_ren, g_w, HEIGHT, SDL_LOGICAL_PRESENTATION_LETTERBOX);
    for (int i = 0; i < MAX_STARS; i++) g_stars[i].x = fx_rand(0, g_w);
}
static void leave_settings(void) { settings_save(); go(g_back); }

static void txt(int x, int y, HFONT f, COLORREF c, const char* s, bool center) {
    SelectObject(g_mem_dc, f);
    SetTextColor(g_mem_dc, c);
    TextOutA(g_mem_dc, center ? x - gx_text_w(f, s) / 2 : x, y, s, 0);
}
static void box(int x, int y, int w, int h, COLORREF fill, COLORREF edge) {
    RECT r = {x, y, x + w, y + h};
    HBRUSH b = CreateSolidBrush(fill);
    FillRect(g_mem_dc, &r, b);
    DeleteObject(b);
    HPEN p = CreatePen(PS_SOLID, 1, edge);
    SelectObject(g_mem_dc, p);
    SelectObject(g_mem_dc, GetStockObject(NULL_BRUSH));
    Rectangle(g_mem_dc, x, y, x + w, y + h);
    DeleteObject(p);
}
static bool button(int x, int y, int w, int h, const char* s, bool on) {
    int id = ui_id++;
    bool hover = on && g_mouse_x >= x && g_mouse_x < x + w && g_mouse_y >= y && g_mouse_y < y + h;
    if (hover && ui_moved) ui_focus = id;
    bool f = id == ui_focus && on, act = on && ((hover && ui_click) || (f && ui_enter));
    box(x, y, w, h, f ? RGB(12, 44, 66) : RGB(7, 11, 20), f ? RGB(0, 245, 255) : RGB(30, 41, 59));
    txt(x + w / 2, y + h / 2 - 5, g_font_md, !on ? RGB(71, 85, 105) : (f ? RGB(255, 255, 255) : RGB(203, 213, 225)), s, true);
    if (act) play_sfx(g_snd_warp);
    return act;
}
static int choice(int x, int y, int w, const char* s) {
    int id = ui_id;
    int d = button(x, y, w, 40, s, true) ? 1 : 0;
    if (id == ui_focus && ui_adj) d = ui_adj;
    return d;
}
static void slider(int x, int y, int w, const char* label, float* v) {
    int id = ui_id++, tx = x + 230, tw = w - 310;
    bool hover = g_mouse_x >= tx && g_mouse_x <= tx + tw && g_mouse_y >= y - 8 && g_mouse_y <= y + 28;
    if (hover && ui_moved) ui_focus = id;
    if (hover && ui_down) { *v = (g_mouse_x - tx) / (float)tw; ui_focus = id; }
    if (id == ui_focus && ui_adj) *v += ui_adj * 0.05f;
    *v = *v < 0 ? 0 : (*v > 1 ? 1 : *v);
    bool f = id == ui_focus;
    char b[16];
    snprintf(b, sizeof b, "%d%%", (int)(*v * 100 + 0.5f));
    txt(x, y + 2, g_font_md, f ? RGB(0, 245, 255) : RGB(203, 213, 225), label, false);
    box(tx, y + 4, tw, 14, RGB(7, 11, 20), f ? RGB(0, 245, 255) : RGB(51, 65, 85));
    RECT r = {tx + 1, y + 5, tx + 1 + (int)((tw - 2) * *v), y + 17};
    HBRUSH br = CreateSolidBrush(RGB(0, 190, 210));
    FillRect(g_mem_dc, &r, br);
    DeleteObject(br);
    txt(tx + tw + 14, y + 2, g_font_md, RGB(250, 204, 21), b, false);
}
static void wrapf(int x, int y, const char* s, int cols, COLORREF c, HFONT f, int dy) {
    char line[96];
    while (*s) {
        int len = (int)strlen(s), cut = len <= cols ? len : cols;
        if (len > cols) { while (cut > 0 && s[cut] != ' ') cut--; if (!cut) cut = cols; }
        int shown = g_reveal < 0 || g_reveal >= cut ? cut : g_reveal;
        if (g_reveal >= 0) g_reveal -= shown;
        snprintf(line, sizeof line, "%.*s", shown, s);
        txt(x, y, f, c, line, false);
        y += dy; s += cut;
        while (*s == ' ') s++;
    }
}
static void wrap(int x, int y, const char* s, int cols, COLORREF c) { wrapf(x, y, s, cols, c, g_font_sm, 16); }
static void menu_background(double t) {
    draw_scenery(g_mem_dc, 0, HALF_SECTOR, HALF_SECTOR, t);
    for (int i = 0; i < MAX_STARS; i++)
        SetPixelV(g_mem_dc, (int)fmod(g_stars[i].x + t * (6.0 + g_stars[i].z * 0.04), WIDTH), (int)g_stars[i].y, g_stars[i].color);
    draw_vignette(g_mem_dc);
}
static void cine_draw(void) {
    const double T = 7.0;
    int i = (int)(g_cine_t / T);
    if (i >= g_cine_n) { end_cine(); return; }
    double t = g_cine_t, u = t - i * T;
    int th = g_cine[i].theme, cx = WIDTH / 2, bar = (int)(SDL_min(t, 1.5) / 1.5 * 90);
    for (int k = 0; k < MAX_STARS; k++)
        SetPixelV(g_mem_dc, (int)fmod(g_stars[k].x + t * (20.0 + g_stars[k].z * 0.12), WIDTH), (int)g_stars[k].y, g_stars[k].color);
    draw_scenery(g_mem_dc, th == 2 ? 2 : th, HALF_SECTOR, HALF_SECTOR, t);
    if (th == 2) {
        double x = -80 + u / T * (WIDTH + 160), y = HEIGHT * 0.5 + sin(t * 1.3) * 26, pc = g_cam_x, py = g_cam_y;
        g_cam_x = x; g_cam_y = y;
        gx_glow((int)x - 55, (int)y, 70, SHIPS[g_pick].color, 170);
        draw_3d_player_ship(g_mem_dc, x, y, 0.0, sin(t) * 0.3, 0.0, 2.6, SHIPS[g_pick].dim, SHIPS[g_pick].dim, SHIPS[g_pick].color, 0, 0);
        g_cam_x = pc; g_cam_y = py;
    }
    draw_vignette(g_mem_dc);
    double fade = u < 0.8 ? 1.0 - u / 0.8 : (u > T - 0.8 ? 1.0 - (T - u) / 0.8 : 0.0);
    if (i == 0 && t < 2.0) fade = SDL_max(fade, 1.0 - t / 2.0);
    SDL_SetRenderDrawColor(gx_ren, 0, 0, 0, (Uint8)(fade * 255));
    SDL_FRect f = {0, 0, (float)WIDTH, (float)HEIGHT};
    SDL_RenderFillRect(gx_ren, &f);
    SDL_SetRenderDrawColor(gx_ren, 0, 0, 0, 255);
    SDL_FRect top = {0, 0, (float)WIDTH, (float)bar}, bot = {0, (float)(HEIGHT - bar), (float)WIDTH, (float)bar};
    SDL_RenderFillRect(gx_ren, &top);
    SDL_RenderFillRect(gx_ren, &bot);
    if (bar >= 90) {
        g_reveal = (int)(u * 28);
        wrapf(cx - 352, HEIGHT - 82, g_cine[i].text, 78, RGB(226, 232, 240), g_font_md, 22);
        g_reveal = -1;
        txt(WIDTH - 24 - gx_text_w(g_font_sm, "[ENTER] Skip"), 38, g_font_sm, RGB(100, 116, 139), "[ENTER] Skip", false);
    }
}
static void draw_ui(void) {
    static const char* HOW[] = {
        "WASD / arrows ...... thrust        MOUSE ...... aim, hold left button to fire",
        "SPACE dash   Q shield   R missiles   C or middle click: gravity mine",
        "E or right click ... NOVA (needs a full overdrive bar)",
        "F skill tree   M star map (click to set waypoint)   P pause   ESC pause menu",
        "",
        "GOAL: decrypt 3 green beacons, then fly into the warp gate at the sector centre.",
        "Blue stations sell repairs, overcharge and wingmen: fly close and press B.",
        "Beacons also give weapon mods. Clear 4 sectors and destroy the Citadel Overlord."};
    int cx = WIDTH / 2;
    ui_id = 0;
    if (g_state == STATE_PAUSED) {
        SDL_SetRenderDrawColor(gx_ren, 0, 0, 0, 170);
        SDL_FRect d = {0, 0, WIDTH, HEIGHT};
        SDL_RenderFillRect(gx_ren, &d);
    }
    if (g_state == STATE_MENU && g_screen == SC_MAIN) {
        txt(cx, 92, g_font_sm, RGB(148, 163, 184), "KINREI INTERACTIVE PRESENTS", true);
        txt(cx, 120, g_font_lg, RGB(255, 255, 255), "AETHER NOVA 3D", true);
        if (button(cx - 150, 230, 300, 46, "NEW GAME", true)) go(SC_SHIP);
        if (button(cx - 150, 288, 300, 46, "CONTINUE", g_has_run)) resume();
        if (button(cx - 150, 346, 300, 46, "SETTINGS", true)) open_settings(SC_MAIN);
        if (button(cx - 150, 404, 300, 46, "HOW TO PLAY", true)) go(SC_HOWTO);
        button(cx - 150, 462, 300, 46, "MULTIPLAYER (COMING SOON)", false);
#ifndef __ANDROID__
        if (button(cx - 150, 520, 300, 46, "QUIT", true)) g_quit = true;
#endif
        txt(WIDTH - 20 - gx_text_w(g_font_sm, "v1.0.0"), HEIGHT - 40, g_font_sm, RGB(100, 116, 139), "v1.0.0", false);
    } else if (g_state == STATE_MENU && g_screen == SC_SHIP) {
        txt(cx, 70, g_font_lg, RGB(255, 255, 255), "SELECT YOUR SHIP", true);
        if (ui_adj) g_pick = (g_pick + ui_adj + 3) % 3;
        for (int i = 0; i < 3; i++) {
            int x = cx + (i - 1) * 320 - 145;
            bool sel = i == g_pick;
            if (ui_click && g_mouse_x >= x && g_mouse_x <= x + 290 && g_mouse_y >= 130 && g_mouse_y <= 520) g_pick = i;
            box(x, 130, 290, 390, sel ? RGB(10, 18, 34) : RGB(7, 11, 20), sel ? SHIPS[i].color : RGB(30, 41, 59));
            txt(x + 20, 148, g_font_md, SHIPS[i].color, SHIPS[i].name, false);
            txt(x + 20, 174, g_font_sm, RGB(148, 163, 184), SHIPS[i].role, false);
            double pc = g_cam_x, py = g_cam_y;
            g_cam_x = (double)WIDTH * 0.5; g_cam_y = (double)HEIGHT * 0.5;

            draw_3d_player_ship(g_mem_dc, x + 145, 300, -M_PI * 0.5, sin(SDL_GetTicks() / 450.0 + i) * 0.55, 0.25, 1.9,
                                SHIPS[i].dim, SHIPS[i].dim, SHIPS[i].color, 0, 0);
            g_cam_x = pc; g_cam_y = py;
            wrap(x + 20, 400, SHIPS[i].desc, 36, RGB(203, 213, 225));
            char b[64];
            snprintf(b, sizeof b, "HULL %d   DMG %d   RATE %.1f/s", (int)SHIPS[i].hp, (int)SHIPS[i].damage, 1.0 / SHIPS[i].fire_rate);
            txt(x + 20, 480, g_font_sm, RGB(250, 204, 21), b, false);
        }
        if (button(cx - 270, 570, 250, 46, "LAUNCH", true)) { g_selected_ship = g_pick; begin_cine(INTRO, 4, 0); }
        if (button(cx + 20, 570, 250, 46, "BACK", true)) go(SC_MAIN);
    } else if (g_screen == SC_SETTINGS) {
        int x = cx - 270, w = 540;
        txt(cx, 70, g_font_lg, RGB(255, 255, 255), "SETTINGS", true);
        slider(x, 150, w, "MASTER VOLUME", &g_vol_master);
        slider(x, 200, w, "MUSIC VOLUME", &g_vol_music);
        slider(x, 250, w, "EFFECTS VOLUME", &g_vol_sfx);
        slider(x, 300, w, "SCREEN SHAKE", &g_shake_scale);
#ifndef __ANDROID__
        char b[64];
        if (choice(x, 350, w, p_full ? "WINDOW MODE: FULLSCREEN" : "WINDOW MODE: WINDOWED")) p_full = !p_full;
        snprintf(b, sizeof b, "WINDOW SIZE: %dx%d%s", RES[p_res][0], RES[p_res][1], p_full ? " (windowed only)" : "");
        int d = choice(x, 400, w, b);
        if (d) p_res = (p_res + d + 5) % 5;
        if (choice(x, 450, w, p_vsync ? "VSYNC: ON" : "VSYNC: OFF")) p_vsync = !p_vsync;
        bool dirty = p_full != g_full || p_res != g_res || p_vsync != g_vsync;
        if (button(cx - 270, 530, 250, 46, dirty ? "APPLY CHANGES" : "APPLY", dirty)) {
            g_full = p_full; g_res = p_res; g_vsync = p_vsync;
            apply_display();
            settings_save();
        }
        if (button(cx + 20, 530, 250, 46, "BACK", true)) leave_settings();
#else
        if (button(cx - 125, 530, 250, 46, "BACK", true)) leave_settings();
#endif
    } else if (g_screen == SC_HOWTO) {
        txt(cx, 70, g_font_lg, RGB(255, 255, 255), "HOW TO PLAY", true);
        for (int i = 0; i < 8; i++) txt(cx - 400, 150 + i * 34, g_font_md, RGB(203, 213, 225), HOW[i], false);
        if (button(cx - 125, 500, 250, 46, "BACK", true)) go(SC_MAIN);
    } else if (g_state == STATE_PAUSED && g_confirm) {
        box(cx - 260, 250, 520, 200, RGB(5, 8, 17), RGB(250, 204, 21));
        txt(cx, 280, g_font_md, RGB(255, 255, 255), "Return to main menu?", true);
        txt(cx, 312, g_font_sm, RGB(250, 204, 21), "Unsaved progress will be lost.", true);
        if (button(cx - 220, 370, 200, 46, "YES", true)) { g_has_run = false; g_confirm = 0; g_state = STATE_MENU; go(SC_MAIN); }
        if (button(cx + 20, 370, 200, 46, "NO", true)) g_confirm = 0;
    } else if (g_state == STATE_PAUSED) {
        txt(cx, 150, g_font_lg, RGB(0, 245, 255), "PAUSED", true);
        if (button(cx - 150, 230, 300, 46, "RESUME", true)) resume();
        if (button(cx - 150, 288, 300, 46, "RESTART", true)) start_run();
        if (button(cx - 150, 346, 300, 46, "SETTINGS", true)) open_settings(SC_PAUSE);
        if (button(cx - 150, 404, 300, 46, "MAIN MENU", true)) { g_confirm = 1; ui_focus = 0; }
    }
    const char* h = "[UP/DOWN] Select   [LEFT/RIGHT] Adjust   [ENTER] Confirm   [ESC] Back";
    txt(24, HEIGHT - 17, g_font_sm, RGB(250, 204, 21), h, false);
    ui_count = ui_id;
    ui_click = ui_enter = ui_moved = false;
    ui_adj = 0;
}
