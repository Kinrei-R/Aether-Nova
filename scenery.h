/* Glow, per-sector backdrops, vignette, story lines, safe GDI delete. */
static BOOL kx_delete(HGDIOBJ o) {
    if (g_mem_dc) {
        if (GetCurrentObject(g_mem_dc, OBJ_PEN) == o) SelectObject(g_mem_dc, GetStockObject(BLACK_PEN));
        if (GetCurrentObject(g_mem_dc, OBJ_BRUSH) == o) SelectObject(g_mem_dc, GetStockObject(NULL_BRUSH));
    }
    return DeleteObject(o);
}
#define DeleteObject kx_delete

static void draw_glow(HDC hdc, int x, int y, int r, COLORREF c, int alpha) {
    static struct { COLORREF c; HDC dc; } cache[32];
    static int n = 0;
    int i = 0;
    if (r < 1 || x + r < 0 || y + r < 0 || x - r > WIDTH || y - r > HEIGHT) return;
    while (i < n && cache[i].c != c) i++;
    if (i == n) {
        if (n == 32) return;
        BITMAPINFO bi = {{sizeof(BITMAPINFOHEADER), 64, 64, 1, 32, BI_RGB, 0, 0, 0, 0, 0}};
        DWORD* px = NULL;
        HBITMAP bm = CreateDIBSection(hdc, &bi, DIB_RGB_COLORS, (void**)&px, NULL, 0);
        if (!bm) return;
        for (int p = 0; p < 4096; p++) {
            double d = hypot(p % 64 - 31.5, p / 64 - 31.5) / 31.5;
            double a = d < 1.0 ? (1.0 - d) * (1.0 - d) : 0.0;
            px[p] = ((DWORD)(a * 255) << 24) | ((DWORD)(GetRValue(c) * a) << 16)
                  | ((DWORD)(GetGValue(c) * a) << 8) | (DWORD)(GetBValue(c) * a);
        }
        cache[n].c = c;
        cache[n].dc = CreateCompatibleDC(hdc);
        SelectObject(cache[n].dc, bm);
        n++;
    }
    BLENDFUNCTION bf = {AC_SRC_OVER, 0, (BYTE)alpha, AC_SRC_ALPHA};
    AlphaBlend(hdc, x - r, y - r, r * 2, r * 2, cache[i].dc, 0, 0, 64, 64, bf);
}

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
    for (int k = 0; k < 4; k++)
        draw_glow(hdc, (k & 1) ? WIDTH : 0, (k & 2) ? HEIGHT : 0, 430, RGB(0, 0, 0), 200);
}

static const char* STORY[4] = {
    "CONTROL: The gate is dark, pilot. Wake the beacons.",
    "CONTROL: Salvagers never left this belt. Watch the rocks.",
    "CONTROL: Your signal is breaking up... keep moving.",
    "OVERLORD: You came a long way to end here."
};
