#include <math.h>
#include "gdi_compat.h"
enum { T_PEN, T_BRUSH, T_FONT };
struct GObj { int type, width, dot, stock, hollow; COLORREF c; float scale; };
SDL_Renderer* gx_ren;
int gx_lowfx;
static GObj s_null = {T_BRUSH, 0, 0, 1, 1, 0, 0}, s_black = {T_PEN, 1, 0, 1, 0, 0, 0};
static GObj s_dcb = {T_BRUSH, 0, 0, 1, 0, 0, 0}, s_dcp = {T_PEN, 1, 0, 1, 0, 0, 0};
static GObj *pen = &s_black, *brush = &s_null, *font;
static COLORREF text_col;
static float cur_x, cur_y;

static GObj* make(int type, COLORREF c) {
    GObj* o = SDL_calloc(1, sizeof(GObj));
    o->type = type; o->c = c;
    return o;
}
HPEN CreatePen(int style, int w, COLORREF c) { GObj* o = make(T_PEN, c); o->width = w < 1 ? 1 : w; o->dot = style == PS_DOT; return o; }
HBRUSH CreateSolidBrush(COLORREF c) { return make(T_BRUSH, c); }
HFONT CreateFontA(int h, ...) { GObj* o = make(T_FONT, 0); o->scale = h > 20 ? 1.75f : (h > 14 ? 1.1f : 0.9f); return o; }
HGDIOBJ GetStockObject(int id) { return id == NULL_BRUSH ? &s_null : id == DC_BRUSH ? &s_dcb : id == DC_PEN ? &s_dcp : &s_black; }
HGDIOBJ SelectObject(HDC h, HGDIOBJ o) {
    (void)h;
    GObj** slot = o->type == T_PEN ? &pen : o->type == T_BRUSH ? &brush : &font;
    GObj* old = *slot;
    *slot = o;
    return old;
}
void DeleteObject(HGDIOBJ o) {
    if (!o || o->stock) return;
    if (o == pen) pen = &s_black;
    if (o == brush) brush = &s_null;
    if (o == font) font = NULL;
    SDL_free(o);
}
void SetDCBrushColor(HDC h, COLORREF c) { (void)h; s_dcb.c = c; }
void SetDCPenColor(HDC h, COLORREF c) { (void)h; s_dcp.c = c; }
void SetTextColor(HDC h, COLORREF c) { (void)h; text_col = c; }
void SetBkMode(HDC h, int m) { (void)h; (void)m; }

static void color(COLORREF c) { SDL_SetRenderDrawColor(gx_ren, c & 255, (c >> 8) & 255, (c >> 16) & 255, 255); }
static SDL_Vertex vert(float x, float y, COLORREF c) {
    SDL_Vertex v = {{x, y}, {(c & 255) / 255.f, ((c >> 8) & 255) / 255.f, ((c >> 16) & 255) / 255.f, 1.f}, {0, 0}};
    return v;
}
static void segment(float x1, float y1, float x2, float y2) {
    float len = SDL_sqrtf((x2 - x1) * (x2 - x1) + (y2 - y1) * (y2 - y1));
    if (pen->width <= 1 || len < 0.01f) { SDL_RenderLine(gx_ren, x1, y1, x2, y2); return; }
    float nx = -(y2 - y1) / len * pen->width * 0.5f, ny = (x2 - x1) / len * pen->width * 0.5f;
    SDL_Vertex v[4] = {vert(x1 + nx, y1 + ny, pen->c), vert(x2 + nx, y2 + ny, pen->c),
                       vert(x2 - nx, y2 - ny, pen->c), vert(x1 - nx, y1 - ny, pen->c)};
    static const int idx[6] = {0, 1, 2, 0, 2, 3};
    SDL_RenderGeometry(gx_ren, NULL, v, 4, idx, 6);
}
static void line(float x1, float y1, float x2, float y2) {
    color(pen->c);
    if (!pen->dot) { segment(x1, y1, x2, y2); return; }
    float dx = x2 - x1, dy = y2 - y1, len = SDL_sqrtf(dx * dx + dy * dy);
    for (float d = 0; d < len && d < 2000.f; d += 8.f) {
        float e = SDL_min(d + 4.f, len);
        segment(x1 + dx * d / len, y1 + dy * d / len, x1 + dx * e / len, y1 + dy * e / len);
    }
}
static void shape(const SDL_FPoint* p, int n) {
    if (!brush->hollow)
        for (int i = 1; i + 1 < n; i++) {
            SDL_Vertex v[3] = {vert(p[0].x, p[0].y, brush->c), vert(p[i].x, p[i].y, brush->c), vert(p[i + 1].x, p[i + 1].y, brush->c)};
            SDL_RenderGeometry(gx_ren, NULL, v, 3, NULL, 0);
        }
    for (int i = 0; i < n; i++) line(p[i].x, p[i].y, p[(i + 1) % n].x, p[(i + 1) % n].y);
}
void Polygon(HDC h, const POINT* p, int n) {
    (void)h;
    SDL_FPoint f[16];
    if (n > 16) n = 16;
    for (int i = 0; i < n; i++) f[i] = (SDL_FPoint){(float)p[i].x, (float)p[i].y};
    shape(f, n);
}
void Ellipse(HDC h, int l, int t, int r, int b) {
    (void)h;
    int N = gx_lowfx ? 16 : 40;
    SDL_FPoint f[40];
    for (int i = 0; i < N; i++) {
        float a = i * 6.2831853f / N;
        f[i] = (SDL_FPoint){(l + r) * 0.5f + SDL_cosf(a) * (r - l) * 0.5f, (t + b) * 0.5f + SDL_sinf(a) * (b - t) * 0.5f};
    }
    shape(f, N);
}
void Rectangle(HDC h, int l, int t, int r, int b) {
    POINT p[4] = {{l, t}, {r - 1, t}, {r - 1, b - 1}, {l, b - 1}};
    Polygon(h, p, 4);
}
void FillRect(HDC h, const RECT* r, HBRUSH br) {
    (void)h;
    SDL_FRect f = {(float)r->left, (float)r->top, (float)(r->right - r->left), (float)(r->bottom - r->top)};
    if (f.w <= 0 || f.h <= 0) return;
    color(br->c);
    SDL_RenderFillRect(gx_ren, &f);
}
void MoveToEx(HDC h, int x, int y, POINT* old) { (void)h; (void)old; cur_x = (float)x; cur_y = (float)y; }
void LineTo(HDC h, int x, int y) { (void)h; line(cur_x, cur_y, (float)x, (float)y); cur_x = (float)x; cur_y = (float)y; }
void SetPixelV(HDC h, int x, int y, COLORREF c) { (void)h; color(c); SDL_RenderPoint(gx_ren, (float)x, (float)y); }
void TextOutA(HDC h, int x, int y, const char* s, int n) {
    (void)h;
    char buf[256];
    (void)n;
    SDL_strlcpy(buf, s, sizeof(buf));
    float k = font ? font->scale : 1.f;
    color(text_col);
    SDL_SetRenderScale(gx_ren, k, k);
    SDL_RenderDebugText(gx_ren, x / k, (y + 2) / k, buf);
    SDL_SetRenderScale(gx_ren, 1.f, 1.f);
}
int gx_text_w(HFONT f, const char* s) { return (int)(SDL_strlen(s) * 8 * (f ? f->scale : 1.f)); }
void ShowCursor(int show) { if (show) SDL_ShowCursor(); else SDL_HideCursor(); }
void gx_glow(int x, int y, int r, COLORREF c, int alpha) {
    static SDL_Texture* tex;
    if (r < 1 || alpha <= 0) return;
    if (!tex) {
        static uint8_t px[64 * 64 * 4];
        for (int i = 0; i < 4096; i++) {
            double d = hypot(i % 64 - 31.5, i / 64 - 31.5) / 31.5, a = d < 1 ? (1 - d) * (1 - d) : 0;
            px[i * 4] = px[i * 4 + 1] = px[i * 4 + 2] = 255;
            px[i * 4 + 3] = (uint8_t)(a * 255);
        }
        tex = SDL_CreateTexture(gx_ren, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STATIC, 64, 64);
        SDL_UpdateTexture(tex, NULL, px, 64 * 4);
        SDL_SetTextureBlendMode(tex, SDL_BLENDMODE_BLEND);
    }
    SDL_SetTextureColorMod(tex, c & 255, (c >> 8) & 255, (c >> 16) & 255);
    SDL_SetTextureAlphaMod(tex, (uint8_t)SDL_min(alpha, 255));
    SDL_FRect dst = {(float)(x - r), (float)(y - r), r * 2.f, r * 2.f};
    SDL_RenderTexture(gx_ren, tex, NULL, &dst);
}
