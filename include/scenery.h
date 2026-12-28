/* Sector backdrops, vignette, story lines. */
#define draw_glow(h, x, y, r, c, a) do { if (!gx_lowfx) gx_glow(x, y, r, c, a); } while (0)

static void disc(HDC hdc, int x, int y, int r, COLORREF fill, COLORREF edge) {
    SelectObject(hdc, GetStockObject(DC_BRUSH));
    SelectObject(hdc, GetStockObject(DC_PEN));
    SetDCBrushColor(hdc, fill);
    SetDCPenColor(hdc, edge);
    Ellipse(hdc, x - r, y - r, x + r, y + r);
}

static void draw_scenery(HDC hdc, int s, double cx, double cy, double t) {
    int x = 900 - (int)((cx - HALF_SECTOR) * 0.06), y = 250 - (int)((cy - HALF_SECTOR) * 0.06);
    if (s == 0) {                       /* ringed ice world */
        draw_glow(hdc, x, y, 230, RGB(0, 150, 200), 150);
        disc(hdc, x, y, 110, RGB(8, 30, 52), RGB(0, 150, 190));
        SelectObject(hdc, GetStockObject(NULL_BRUSH));
        SetDCPenColor(hdc, RGB(40, 120, 150));
        for (int k = 0; k < 3; k++) Ellipse(hdc, x - 200 - k * 12, y - 34 - k * 3, x + 200 + k * 12, y + 34 + k * 3);
    } else if (s == 1) {                /* dying sun and dust */
        draw_glow(hdc, x, y, 420, RGB(245, 130, 20), 110);
        draw_glow(hdc, x, y, 130, RGB(255, 220, 140), 255);
        draw_glow(hdc, x - 600, y + 380, 380, RGB(120, 70, 30), 100);
    } else if (s == 2) {                /* ion nebula */
        for (int k = 0; k < 5; k++)
            draw_glow(hdc, x - 180 * k + (int)(sin(t * 0.2 + k) * 40), y + (k % 2) * 260, 280,
                      (k % 2) ? RGB(60, 40, 190) : RGB(150, 40, 180), 100);
        if (fmod(t, 4.0) < 0.12) draw_glow(hdc, x - 300, y, 500, RGB(200, 190, 255), 120);
    } else {                            /* eclipse over the citadel */
        draw_glow(hdc, x, y, 360, RGB(255, 30, 70), 170);
        SelectObject(hdc, GetStockObject(DC_PEN));
        SetDCPenColor(hdc, RGB(110, 20, 45));
        for (int k = 0; k < 16; k++) {
            double a = k * TAU / 16 + t * 0.08;
            MoveToEx(hdc, x, y, NULL);
            LineTo(hdc, x + (int)(cos(a) * 280), y + (int)(sin(a) * 280));
        }
        disc(hdc, x, y, 120, RGB(10, 2, 6), RGB(255, 60, 90));
    }
}

static void draw_vignette(HDC hdc) {
    if (gx_lowfx) return;
    for (int k = 0; k < 4; k++)
        draw_glow(hdc, (k & 1) ? WIDTH : 0, (k & 2) ? HEIGHT : 0, 430, RGB(0, 0, 0), 200);
}

static void draw_station(HDC hdc, int x, int y, double spin, double t, bool docked) {
    if (x < -220 || x > WIDTH + 220 || y < -220 || y > HEIGHT + 220) return;
    draw_glow(hdc, x, y, docked ? 200 : 130, RGB(56, 189, 248), docked ? 120 : 55);
    HPEN ring = CreatePen(PS_SOLID, 3, RGB(14, 116, 144));
    SelectObject(hdc, ring);
    SelectObject(hdc, GetStockObject(NULL_BRUSH));
    Ellipse(hdc, x - 84, y - 84, x + 84, y + 84);
    for (int k = 0; k < 4; k++) {
        double a = spin * 0.5 + k * TAU / 4;
        int ex = x + (int)(cos(a) * 84), ey = y + (int)(sin(a) * 84);
        MoveToEx(hdc, x + (int)(cos(a) * 28), y + (int)(sin(a) * 28), NULL);
        LineTo(hdc, ex, ey);
        bool on = fmod(t * 2.0 + k * 0.5, 2.0) < 1.0;
        disc(hdc, ex, ey, 9, on ? RGB(250, 204, 21) : RGB(69, 26, 3), RGB(56, 189, 248));
    }
    DeleteObject(ring);
    disc(hdc, x, y, 30, RGB(12, 74, 110), RGB(56, 189, 248));
    disc(hdc, x, y, 11, docked ? RGB(16, 185, 129) : RGB(56, 189, 248), RGB(255, 255, 255));
    if (docked) {
        SelectObject(hdc, g_font_sm);
        SetTextColor(hdc, RGB(16, 185, 129));
        TextOutA(hdc, x - 86, y - 122, "DOCKING RANGE: PRESS [B]", 0);
    }
}

static const char* BEACON_LINES[4][3] = {
    {"BEACON: 'THE GATES WERE BUILT TO CONNECT US.'", "BEACON: 'THE SOVEREIGN WAS OUR LAST CREATION.'", "BEACON: 'GATE KEY ACCEPTED. GO, PILOT.'"},
    {"LOG: 'WE HID THE SECOND KEY IN THE WRECKS.'", "LOG: 'THE SOVEREIGN FEARS WHAT IT CANNOT COUNT.'", "LOG: 'IF YOU READ THIS, WE FAILED. FINISH IT.'"},
    {"STATIC: '...THE CITADEL CORE IS ITS HEART...'", "STATIC: '...DESTROY THE CORE, FREE THE GATES...'", "STATIC: '...KINREI... KEEP... GOING...'"},
    {"...", "...", "..."}};
static const char* STORY[4] = {
    "CONTROL: The gate is dark, pilot. Wake the beacons.",
    "CONTROL: Salvagers never left this belt. Watch the rocks.",
    "CONTROL: Your signal is breaking up... keep moving.",
    "OVERLORD: You came a long way to end here."
};
