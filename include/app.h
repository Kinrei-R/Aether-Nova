/* SDL3 entry point, events, main loop. Menus are in ui.h. */
#include <SDL3/SDL_main.h>
#include "ui.h"

static bool in_menu(void) { return g_state == STATE_MENU || g_state == STATE_PAUSED; }
static void on_key(int k) {
    if (g_state == STATE_MENU && g_screen == SC_CINE) {
        if (g_cine_t > 0.6 && (k == VK_ESCAPE || k == VK_RETURN || k == VK_SPACE)) end_cine();
        return;
    }
    if (k == VK_ESCAPE) {
        switch (g_state) {
        case STATE_MENU: if (g_screen == SC_SETTINGS) leave_settings(); else if (g_screen != SC_MAIN) go(SC_MAIN); break;
        case STATE_PAUSED:
            if (g_confirm) g_confirm = 0;
            else if (g_screen == SC_SETTINGS) leave_settings();
            else resume();
            break;
        case STATE_PLAYING: case STATE_SKILL_TREE: case STATE_MAP: case STATE_SHOP: pause_game(); break;
        case STATE_GAMEOVER: case STATE_VICTORY: clear_input(); g_state = STATE_MENU; go(SC_MAIN); break;
        default: break;
        }
        return;
    }
    if (in_menu()) {
        int n = ui_count > 0 ? ui_count : 1;
        if (k == VK_UP || k == 'W') ui_focus = (ui_focus + n - 1) % n;
        else if (k == VK_DOWN || k == 'S') ui_focus = (ui_focus + 1) % n;
        else if (k == VK_LEFT || k == 'A') ui_adj = -1;
        else if (k == VK_RIGHT || k == 'D') ui_adj = 1;
        else if (k == VK_RETURN || k == VK_SPACE) ui_enter = true;
        else if (g_state == STATE_MENU && g_screen == SC_SHIP && k >= '1' && k <= '3') g_pick = k - '1';
        else if (g_state == STATE_PAUSED && g_screen == SC_PAUSE && !g_confirm && k == 'P') resume();
        return;
    }
    switch (g_state) {
    case STATE_PLAYING:
        if (k == VK_SPACE) g_pressed |= BTN_DASH;
        else if (k == 'Q') g_pressed |= BTN_SHIELD;
        else if (k == 'R') g_pressed |= BTN_MISSILE;
        else if (k == 'C') g_pressed |= BTN_MINE;
        else if (k == 'E') g_pressed |= BTN_NOVA;
        else if (k == VK_TAB) g_banner_timer = 0.0;
        else if (k == 'F') g_state = STATE_SKILL_TREE;
        else if (k == 'M') g_state = STATE_MAP;
        else if (k == 'B' && g_docked_station >= 0) g_state = STATE_SHOP;
        else if (k == 'P') pause_game();
        if (g_state != STATE_PLAYING) clear_input();
        break;
    case STATE_SKILL_TREE:
        if (k >= '1' && k <= '6') upgrade_skill(k - '1');
        else if (k == 'F' || k == VK_SPACE) g_state = STATE_PLAYING;
        break;
    case STATE_MAP: if (k == 'M' || k == VK_SPACE) g_state = STATE_PLAYING; break;
    case STATE_SHOP:
        if (k >= '1' && k <= '3') buy_station_item(k - '1');
        else if (k == 'B' || k == VK_SPACE) g_state = STATE_PLAYING;
        break;
    case STATE_MOD_PICK: if (k >= '1' && k <= '3') pick_mod_chip(k - '1'); break;
    case STATE_GAMEOVER: case STATE_VICTORY: if (k == 'R') start_run(); break;
    default: break;
    }
}
static int row_hit(int y0, int step, int n, int below) {
    for (int i = 0; i < n; i++)
        if (g_mouse_y >= y0 + i * step - 12 && g_mouse_y <= y0 + i * step + below) return i;
    return -1;
}
static void on_click(void) {
    int i;
    if (g_touch && (g_state == STATE_SKILL_TREE || g_state == STATE_MAP || g_state == STATE_SHOP) &&
        abs(g_mouse_x - WIDTH / 2) < 80 && g_mouse_y > HEIGHT - 70 && g_mouse_y < HEIGHT - 26) { resume(); return; }
    if (g_state == STATE_SKILL_TREE) { if ((i = row_hit(225, 56, 6, 32)) >= 0) upgrade_skill(i); }
    else if (g_state == STATE_SHOP) { if ((i = row_hit(285, 68, 3, 36)) >= 0) buy_station_item(i); }
    else if (g_state == STATE_MOD_PICK) { if ((i = row_hit(275, 75, 3, 40)) >= 0) pick_mod_chip(i); }
    else if (g_state == STATE_MAP) {
        int mx = g_mouse_x - (WIDTH / 2 - 270), my = g_mouse_y - 115;
        if (mx >= 0 && mx <= 540 && my >= 0 && my <= 540) {
            g_waypoint_active = true;
            g_waypoint_x = mx / 540.0 * SECTOR_SIZE;
            g_waypoint_y = my / 540.0 * SECTOR_SIZE;
        }
    } else if (g_state == STATE_GAMEOVER || g_state == STATE_VICTORY) { if (g_touch) start_run(); }
    else g_mouse_down = true;
}
static void touch_ui(void) {
    if (g_state == STATE_PLAYING) touch_draw();
    else if (g_state == STATE_SKILL_TREE || g_state == STATE_MAP || g_state == STATE_SHOP) {
        box(WIDTH / 2 - 80, HEIGHT - 70, 160, 44, RGB(12, 44, 66), RGB(0, 245, 255));
        txt(WIDTH / 2, HEIGHT - 53, g_font_md, RGB(255, 255, 255), "CLOSE", true);
    } else if (g_state == STATE_GAMEOVER || g_state == STATE_VICTORY)
        txt(WIDTH / 2, HEIGHT / 2 + 70, g_font_md, RGB(250, 204, 21), "TAP TO RETRY", true);
}
static void set_icon(void) {
#ifndef __ANDROID__
    static Uint32 px[64 * 64];
    for (int y = 0; y < 64; y++)
        for (int x = 0; x < 64; x++) {
            float dx = x - 31.5f, dy = y - 31.5f, d = sqrtf(dx * dx + dy * dy), gl = fmaxf(0.f, 1.f - d / 30.f);
            int r = 6, g = 10 + (int)(120 * gl * gl), b = 22 + (int)(150 * gl * gl);
            bool in = x > 16 && x < 50 && fabsf(dy) < (50 - x) * 0.55f && !(x < 30 && fabsf(dy) < (30 - x) * 0.7f + 0.5f);
            if (in) { r = 0; g = 235; b = 255; }
            if (fabsf(d - 29.f) < 1.3f) { r = 0; g = 150; b = 180; }
            px[y * 64 + x] = (255u << 24) | ((Uint32)b << 16) | ((Uint32)g << 8) | (Uint32)r;
        }
    SDL_Surface* s = SDL_CreateSurfaceFrom(64, 64, SDL_PIXELFORMAT_RGBA32, px, 64 * 4);
    if (s) { SDL_SetWindowIcon(win, s); SDL_DestroySurface(s); }
#endif
}
static int to_key(SDL_Keycode c) {
    if (c >= SDLK_A && c <= SDLK_Z) return (int)c - 32;
    if (c >= SDLK_0 && c <= SDLK_9) return (int)c;
    switch (c) {
    case SDLK_SPACE: return VK_SPACE;   case SDLK_RETURN: return VK_RETURN;
    case SDLK_TAB: return VK_TAB;       case SDLK_ESCAPE: case SDLK_AC_BACK: return VK_ESCAPE;
    case SDLK_LEFT: return VK_LEFT;     case SDLK_RIGHT: return VK_RIGHT;
    case SDLK_UP: return VK_UP;         case SDLK_DOWN: return VK_DOWN;
    default: return 0;
    }
}
static void draw_prompts(void) {
    const char* s = "[ESC] Pause";
    if (g_state == STATE_PLAYING)
        s = g_docked_station >= 0 ? ">> STATION IN RANGE: [B] OPEN SHOP <<   [F] Skills  [M] Map  [P/ESC] Pause"
                                  : "[F] Skills  [M] Map  [B] Shop (fly close to a blue station)  [P/ESC] Pause";
    else if (g_state == STATE_SHOP) s = "[1-3] Buy  [B] Undock  [ESC] Pause";
    else if (g_state == STATE_SKILL_TREE) s = "[1-6] Upgrade  [F] Resume  [ESC] Pause";
    else if (g_state == STATE_MOD_PICK) s = "[1-3] Install mod chip";
    else if (g_state == STATE_MAP) s = "[M] Close map  [ESC] Pause";
    else if (g_state == STATE_GAMEOVER || g_state == STATE_VICTORY) s = "[R] Retry  [ESC] Main menu";
    txt(24, HEIGHT - 17, g_font_sm, RGB(250, 204, 21), s, false);
}
int main(int argc, char** argv) {
    (void)argc; (void)argv;
#ifdef __ANDROID__
    SDL_SetHint(SDL_HINT_ORIENTATIONS, "LandscapeLeft LandscapeRight"); /* a resizable window would otherwise unlock rotation */
    SDL_WindowFlags wflags = SDL_WINDOW_FULLSCREEN;                      /* hides the status and navigation bars */
#else
    SDL_WindowFlags wflags = SDL_WINDOW_RESIZABLE;
#endif
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO) ||
        !SDL_CreateWindowAndRenderer("KINREI // AETHER ODYSSEY 3D", WIDTH, HEIGHT, wflags, &win, &gx_ren)) {
        SDL_Log("SDL error: %s", SDL_GetError());
        return 1;
    }
    SDL_SetRenderLogicalPresentation(gx_ren, WIDTH, HEIGHT, SDL_LOGICAL_PRESENTATION_LETTERBOX);
    SDL_SetRenderDrawBlendMode(gx_ren, SDL_BLENDMODE_BLEND);
    set_icon();
    srand((unsigned)SDL_GetTicks());
#ifdef __ANDROID__
    gx_lowfx = 1;
    g_touch = true;
#endif
    settings_load();
    apply_display();
    init_audio();
    g_font_lg = CreateFontA(26); g_font_md = CreateFontA(16); g_font_sm = CreateFontA(13);
    COLORREF sc[4] = {RGB(30, 41, 59), RGB(51, 65, 85), RGB(71, 85, 105), RGB(2, 132, 199)};
    for (int i = 0; i < MAX_STARS; i++)
        g_stars[i] = (Star){rand_range(0, WIDTH), rand_range(0, HEIGHT), rand_range(120, 950), rand_range(0.8, 1.8), sc[i % 4]};
    g_has_save = load_game();
    load_sector(0, true);
    g_state = STATE_MENU;

    Uint64 prev = SDL_GetPerformanceCounter();
    double accum = 0, elapsed = 0, fps_t = 0;
    int frames = 0;
    while (!g_quit) {
        fit_view();
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            SDL_ConvertEventToRenderCoordinates(gx_ren, &e);
            if (e.type == SDL_EVENT_QUIT) g_quit = true;
            else if (e.type == SDL_EVENT_KEY_DOWN) {
                int k = to_key(e.key.key);
                if (k) { g_keys[k] = true; if (!e.key.repeat || (in_menu() && k != VK_ESCAPE)) on_key(k); }
            } else if (e.type == SDL_EVENT_KEY_UP) g_keys[to_key(e.key.key)] = false;
            else if (e.type == SDL_EVENT_FINGER_DOWN) { g_touch = true; touch_down(e.tfinger.fingerID, e.tfinger.x, e.tfinger.y); }
            else if (e.type == SDL_EVENT_FINGER_MOTION) touch_move(e.tfinger.fingerID, e.tfinger.x, e.tfinger.y);
            else if (e.type == SDL_EVENT_FINGER_UP || e.type == SDL_EVENT_FINGER_CANCELED) touch_up(e.tfinger.fingerID);
            else if (e.type == SDL_EVENT_MOUSE_MOTION) { g_mouse_x = (int)e.motion.x; g_mouse_y = (int)e.motion.y; ui_moved = true; }
            else if (e.type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
                if (e.button.which == SDL_TOUCH_MOUSEID && g_state == STATE_PLAYING) continue;
                g_mouse_x = (int)e.button.x; g_mouse_y = (int)e.button.y;
                if (in_menu()) { if (e.button.button == SDL_BUTTON_LEFT) ui_click = ui_down = true; }
                else if (e.button.button == SDL_BUTTON_LEFT) on_click();
                else if (g_state == STATE_PLAYING) g_pressed |= e.button.button == SDL_BUTTON_RIGHT ? BTN_NOVA : BTN_MINE;
            } else if (e.type == SDL_EVENT_MOUSE_BUTTON_UP) { if (e.button.button == SDL_BUTTON_LEFT) g_mouse_down = ui_down = false; }
            else if (e.type == SDL_EVENT_WINDOW_FOCUS_LOST || e.type == SDL_EVENT_WILL_ENTER_BACKGROUND) {
                clear_input();
                if (g_state == STATE_PLAYING) pause_game();
            }
        }
        if (g_touch_key) { int k = g_touch_key; g_touch_key = 0; on_key(k); }
        Uint64 now = SDL_GetPerformanceCounter();
        double dt = (double)(now - prev) / (double)SDL_GetPerformanceFrequency();
        prev = now;
        if (dt > 0.05) dt = 0.05;
        elapsed += dt; fps_t += dt; frames++;
        if (fps_t >= 0.5) { g_fps = (int)(frames / fps_t); frames = 0; fps_t = 0; }
        if (g_state == STATE_WARPING) {
            g_warp_timer -= dt;
            if (g_warp_timer <= 0.0) {
                g_state = STATE_PLAYING;
                load_sector(g_sector_idx + 1, false);
                save_game();
                if (CH_N[g_sector_idx]) begin_cine(CHAPTERS[g_sector_idx], CH_N[g_sector_idx], 2);
            }
        } else if (g_state == STATE_PLAYING) {
            accum += dt;
            while (accum >= FIXED_DT && g_state == STATE_PLAYING) {
                g_in = local_input_gather();
                g_tick++;
                step_physics(FIXED_DT, g_tick * FIXED_DT);
                accum -= FIXED_DT;
            }
        }
        if (g_state == STATE_GAMEOVER || g_state == STATE_VICTORY) g_has_run = false;
        if (g_state == STATE_MENU) { g_mus_sector = (g_screen == SC_CINE) ? (g_cine_after == 0 ? 3 : (g_cine_after == 2 ? g_sector_idx : 0)) : 0; g_mus_fight = 0; }
        static double vt;
        static bool seen;
        if (g_state == STATE_VICTORY) {
            if (g_has_save) delete_save();
            vt += dt;
            if (vt > 4.0 && !seen) { seen = true; g_pick = g_selected_ship; begin_cine(OUTRO, 3, 1); }
        } else { vt = 0; if (g_state == STATE_PLAYING) seen = false; }
        events_drain();
        set_cursor_visible(g_state != STATE_PLAYING && g_state != STATE_WARPING);
        SDL_SetRenderDrawColor(gx_ren, 0, 0, 0, 255);
        SDL_RenderClear(gx_ren);
        if (g_state == STATE_MENU && g_screen == SC_CINE) {
            g_cine_t += dt;
            cine_draw();
            if (ui_click && g_cine_t > 0.6) end_cine();
            ui_click = ui_enter = ui_moved = false;
        } else if (g_state == STATE_MENU) menu_background(elapsed);
        else { render_frame(g_mem_dc, elapsed); if (g_state != STATE_PAUSED) { draw_prompts(); if (g_touch) touch_ui(); } }
        if (in_menu() && !(g_state == STATE_MENU && g_screen == SC_CINE)) draw_ui();
        SDL_RenderPresent(gx_ren);
        SDL_Delay(1);
    }
    settings_save();
    audio_shutdown();
    SDL_Quit();
    return 0;
}
