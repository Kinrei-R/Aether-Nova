import glob,re
import sys,os
if len(sys.argv)!=2: sys.exit('usage: python upgrade.py yourgame.c')
src=open(sys.argv[1],encoding='utf-8',errors='replace').read().replace('\r\n','\n')
def sub(old,new):
    global src
    assert src.count(old)==1,old
    src=src.replace(old,new)
a=src.index('// PROCEDURAL 16-BIT PCM'); b=src.index('// GLOBAL ENGINE STATE')
a=src.rfind('// ====',0,a); b=src.rfind('// ====',0,b)
src=src[:a]+'#include "audio.h"\n\n'+src[b:]
a=src.index('    int desired_bgm'); b=src.index('    g_spawn_timer += dt;',a)
src=src[:a]+'    g_mus_sector = g_sector_idx;\n    g_mus_fight = (close_hostiles > 0 || sec->is_boss_sector);\n\n'+src[b:]
sub('g_font_md, g_font_sm;\n','g_font_md, g_font_sm;\n#include "scenery.h"\n')
a=src.index('            PlaySoundA(NULL, NULL, 0);'); b=src.index('            set_cursor_visible(true);',a)
src=src[:a]+'            audio_shutdown();\n'+src[b:]
src=re.sub(r' *if \(g_snd_\w+\) free\(g_snd_\w+\);\n','',src)
sub('    // 2. 3D Perspective','    draw_scenery(hdc, g_sector_idx, g_cam_x, g_cam_y, elapsed_total);\n\n    // 2. 3D Perspective')
sub('int r = (int)g_shockwaves[i].radius;','int r = (int)g_shockwaves[i].radius;\n        draw_glow(hdc, sp.x, sp.y, r, g_shockwaves[i].color, (int)(150.0 * fmax(0.0, g_shockwaves[i].life / g_shockwaves[i].max_life)));')
sub('        if (p->kind == 2) {\n            draw_3d_octahedron(hdc, p->x','        draw_glow(hdc, pp.x, pp.y, (int)(p->radius * 4), p->color, 170);\n        if (p->kind == 2) {\n            draw_3d_octahedron(hdc, p->x')
sub('        HPEN gpen = CreatePen(PS_DOT, 1, spec->dim);','        draw_glow(hdc, pp.x, pp.y, 52, spec->color, 100);\n        HPEN gpen = CreatePen(PS_DOT, 1, spec->dim);')
sub('    SetBkMode(hdc, TRANSPARENT);','    draw_vignette(hdc);\n    SetBkMode(hdc, TRANSPARENT);')
sub('    // 12. Modal Overlays','    if (g_banner_timer > 0.0 && g_state == STATE_PLAYING) {\n        SetTextColor(hdc, RGB(250, 204, 21));\n        TextOutA(hdc, 224, HEIGHT - 158, STORY[g_sector_idx], (int)strlen(STORY[g_sector_idx]));\n    }\n\n    // 12. Modal Overlays')
sub('        case WM_KEYUP:','        case WM_KILLFOCUS:\n            memset(g_keys, 0, sizeof(g_keys));\n            g_mouse_down = false;\n            if (g_state == STATE_PLAYING) { g_state = STATE_PAUSED; set_cursor_visible(true); }\n            return 0;\n        case WM_KEYUP:')
sub('while (accum >= FIXED_DT) {','while (accum >= FIXED_DT && g_state == STATE_PLAYING) {')
open('aether.c','w',encoding='utf-8').write(src)
print('Wrote aether.c')
