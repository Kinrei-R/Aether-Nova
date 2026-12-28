/* Touch controls: left side moves, right side aims and fires, round buttons for abilities. */
typedef struct { SDL_FingerID id; int role; float ox, oy, x, y; } Finger; /* role: 0 free, 1 move, 2 aim, 3 button */
typedef struct { int x, y, r; const char* label; unsigned bit; int key; } TBtn;
static bool g_touch;
static int g_touch_key;
static Finger g_fing[6];

static int tbtn_list(TBtn* b) {
    int W = WIDTH, H = HEIGHT, n = 0;
    b[n++] = (TBtn){W - 100, H - 110, 46, "DASH", BTN_DASH, 0};
    b[n++] = (TBtn){W - 215, H - 80, 36, "SHLD", BTN_SHIELD, 0};
    b[n++] = (TBtn){W - 215, H - 185, 36, "MSL", BTN_MISSILE, 0};
    b[n++] = (TBtn){W - 325, H - 80, 32, "MINE", BTN_MINE, 0};
    b[n++] = (TBtn){W - 100, H - 230, 36, "NOVA", BTN_NOVA, 0};
    b[n++] = (TBtn){W / 2 - 100, 96, 26, "F", 0, 'F'};
    b[n++] = (TBtn){W / 2 - 34, 96, 26, "M", 0, 'M'};
    b[n++] = (TBtn){W / 2 + 34, 96, 26, "B", 0, 'B'};
    b[n++] = (TBtn){W / 2 + 100, 96, 26, "II", 0, 'P'};
    return n;
}
static void touch_down(SDL_FingerID id, float x, float y) {
    if (g_state != STATE_PLAYING) return;
    for (int i = 0; i < 6; i++)
        if (!g_fing[i].role) {
            Finger* f = &g_fing[i];
            f->id = id; f->ox = f->x = x; f->oy = f->y = y;
            f->role = x < WIDTH * 0.45f ? 1 : 2;
            TBtn b[9];
            int n = tbtn_list(b);
            for (int k = 0; k < n; k++)
                if (hypotf(x - b[k].x, y - b[k].y) < b[k].r + 12) {
                    f->role = 3;
                    g_pressed |= b[k].bit;
                    if (b[k].key) g_touch_key = b[k].key;
                    break;
                }
            return;
        }
}
static void touch_move(SDL_FingerID id, float x, float y) {
    for (int i = 0; i < 6; i++) if (g_fing[i].role && g_fing[i].id == id) { g_fing[i].x = x; g_fing[i].y = y; }
}
static void touch_up(SDL_FingerID id) {
    for (int i = 0; i < 6; i++) if (g_fing[i].id == id) g_fing[i].role = 0;
}
static void touch_apply(PlayerInput* in) {
    static double aim;
    if (!g_touch) return;
    for (int i = 0; i < 6; i++) {
        Finger* f = &g_fing[i];
        float dx = f->x - f->ox, dy = f->y - f->oy, d = hypotf(dx, dy);
        if (f->role == 1 && d > 10) {
            float k = d > 70 ? 1.f : d / 70.f;
            in->move_x = dx / d * k; in->move_y = dy / d * k;
        } else if (f->role == 2) {
            if (d > 12) aim = atan2f(dy, dx);
            in->aim_angle = aim;
            in->buttons |= BTN_FIRE;
        }
    }
}
static void tcircle(int x, int y, int r, COLORREF c) {
    HPEN p = CreatePen(PS_SOLID, 2, c);
    SelectObject(g_mem_dc, p);
    SelectObject(g_mem_dc, GetStockObject(NULL_BRUSH));
    Ellipse(g_mem_dc, x - r, y - r, x + r, y + r);
    DeleteObject(p);
}
static void touch_draw(void) {
    TBtn b[9];
    int n = tbtn_list(b), busy = 0;
    SelectObject(g_mem_dc, g_font_sm);
    for (int k = 0; k < n; k++) {
        COLORREF c = (b[k].key == 'B' && g_docked_station >= 0) ? RGB(16, 185, 129) : RGB(0, 170, 190);
        tcircle(b[k].x, b[k].y, b[k].r, c);
        SetTextColor(g_mem_dc, c);
        TextOutA(g_mem_dc, b[k].x - gx_text_w(g_font_sm, b[k].label) / 2, b[k].y - 5, b[k].label, 0);
    }
    for (int i = 0; i < 6; i++) {
        Finger* f = &g_fing[i];
        if (f->role != 1 && f->role != 2) continue;
        busy |= f->role;
        COLORREF c = f->role == 1 ? RGB(0, 245, 255) : RGB(250, 204, 21);
        float dx = f->x - f->ox, dy = f->y - f->oy, d = hypotf(dx, dy);
        if (d > 70) { dx *= 70 / d; dy *= 70 / d; }
        tcircle((int)f->ox, (int)f->oy, 70, c);
        tcircle((int)(f->ox + dx), (int)(f->oy + dy), 24, c);
    }
    SetTextColor(g_mem_dc, RGB(71, 85, 105));
    if (!(busy & 1)) TextOutA(g_mem_dc, WIDTH / 8, HEIGHT - 120, "DRAG: MOVE", 0);
    if (!(busy & 2)) TextOutA(g_mem_dc, WIDTH / 2, HEIGHT - 120, "DRAG: AIM + FIRE", 0);
}
