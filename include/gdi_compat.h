/* The subset of Win32 drawing the game uses, implemented on SDL3. */
#pragma once
#include <SDL3/SDL.h>
#include <stdint.h>
typedef uint32_t COLORREF, DWORD;
typedef int LONG, BOOL;
typedef unsigned int UINT;
typedef void *HDC, *HBITMAP;
typedef struct GObj GObj;
typedef GObj *HPEN, *HBRUSH, *HFONT, *HGDIOBJ;
typedef struct { LONG x, y; } POINT;
typedef struct { LONG left, top, right, bottom; } RECT;
#define RGB(r,g,b) ((COLORREF)((r) | ((g) << 8) | ((b) << 16)))
#define TRUE 1
#define FALSE 0
#define TRANSPARENT 1
enum { PS_SOLID, PS_DOT = 2 };
enum { NULL_BRUSH, BLACK_PEN, DC_BRUSH, DC_PEN };
enum { VK_TAB = 9, VK_RETURN = 13, VK_ESCAPE = 27, VK_SPACE = 32, VK_LEFT = 37, VK_UP, VK_RIGHT, VK_DOWN };
#define BitBlt(...) ((void)0) /* app.h presents the frame */
extern SDL_Renderer* gx_ren;
HPEN CreatePen(int style, int width, COLORREF c);
HBRUSH CreateSolidBrush(COLORREF c);
HFONT CreateFontA(int height, ...);
HGDIOBJ GetStockObject(int id);
HGDIOBJ SelectObject(HDC, HGDIOBJ);
void DeleteObject(HGDIOBJ);
void SetDCBrushColor(HDC, COLORREF);
void SetDCPenColor(HDC, COLORREF);
void SetTextColor(HDC, COLORREF);
void SetBkMode(HDC, int);
void Polygon(HDC, const POINT*, int);
void Ellipse(HDC, int, int, int, int);
void Rectangle(HDC, int, int, int, int);
void FillRect(HDC, const RECT*, HBRUSH);
void MoveToEx(HDC, int, int, POINT*);
void LineTo(HDC, int, int);
void SetPixelV(HDC, int, int, COLORREF);
void TextOutA(HDC, int, int, const char*, int);
void ShowCursor(int show);
extern int gx_lowfx;
int gx_text_w(HFONT f, const char* s);
void gx_glow(int x, int y, int r, COLORREF c, int alpha);
