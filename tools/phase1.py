import re, sys
if len(sys.argv) != 2: sys.exit('usage: python phase1.py aether.c')
src = open(sys.argv[1], encoding='utf-8', errors='replace').read().replace('\r\n', '\n')
def sub(old, new):
    global src
    if src.count(old) != 1: sys.exit('Anchor not found once, nothing written: ' + old)
    src = src.replace(old, new)

sub('#include <string.h>\n', '#include <string.h>\n#include <stdint.h>\n')
sub('static int g_selected_ship = 0;\n', '#include "player.h"\n')
names = r'(g_px,|g_hp,|g_fire_cd,|g_shield_cd,|g_overcharge_timer =|g_wingmen =|g_mods\[3\] =|g_skills\[6\];|g_docked_station =)'
src, n = re.subn(r'(?m)^static (?:int|double) ' + names + r'.*\n', '', src)
if n != 9: sys.exit('Unexpected declarations (%d of 9), nothing written' % n)
sub('static int g_level, g_xp, g_xp_next, g_sp, g_scrap, g_score,', 'static int g_score,')

sub('    bool active;\n    int kind; // 0 = 3D octahedron', '    bool active;\n    uint32_t id;\n    int kind; // 0 = 3D octahedron')
sub('e->kind = kind;', 'e->kind = kind;\n            e->id = ++g_next_id;')

a = src.index('static void get_move_vec('); b = src.index('static void trigger_dash(')
src = src[:a] + 'static void get_move_vec(double* dx, double* dy) {\n    *dx = g_in.move_x;\n    *dy = g_in.move_y;\n}\n\n' + src[b:]
sub('static void step_physics(double dt, double elapsed_total) {\n', '#include "input.h"\n\nstatic void step_physics(double dt, double elapsed_total) {\n    apply_actions(&g_in);\n    if (g_state != STATE_PLAYING) return;\n')
sub('double target_ang = atan2((double)g_mouse_y - (double)HEIGHT * 0.5, (double)g_mouse_x - (double)WIDTH * 0.5);', 'double target_ang = g_in.aim_angle;')
sub('(g_mouse_down || g_overcharge_timer > 0.0)', '((g_in.buttons & BTN_FIRE) || g_overcharge_timer > 0.0)')
src = src.replace('            g_state = STATE_VICTORY;\n            set_cursor_visible(true);', '            g_state = STATE_VICTORY;')
src = src.replace('        g_state = STATE_GAMEOVER;\n        set_cursor_visible(true);', '        g_state = STATE_GAMEOVER;')

a = src.index('static void render_frame('); b = src.index('static void upgrade_skill(')
r = src[a:b].replace('rand_range(', 'fx_rand(').replace('double wa = elapsed_total * 2.5', 'double wa = g_tick * FIXED_DT * 2.5')
src = src[:a] + r + src[b:]

for key, fn, btn in [('VK_SPACE', 'dash', 'DASH'), ("'Q'", 'shield', 'SHIELD'), ("'R'", 'missiles', 'MISSILE'), ("'C'", 'gravity_mine', 'MINE'), ("'E'", 'overdrive', 'NOVA')]:
    sub('if (k == %s) trigger_%s();' % (key, fn), 'if (k == %s) g_pressed |= BTN_%s;' % (key, btn))
sub('if (g_state == STATE_PLAYING) trigger_overdrive();', 'if (g_state == STATE_PLAYING) g_pressed |= BTN_NOVA;')
sub('if (g_state == STATE_PLAYING) trigger_gravity_mine();', 'if (g_state == STATE_PLAYING) g_pressed |= BTN_MINE;')

sub('step_physics(FIXED_DT, elapsed);', 'g_in = local_input_gather();\n                g_tick++;\n                step_physics(FIXED_DT, g_tick * FIXED_DT);')
sub('        render_frame(wnd_dc, elapsed);', '        events_drain();\n        set_cursor_visible(g_state != STATE_PLAYING && g_state != STATE_WARPING);\n        render_frame(wnd_dc, elapsed);')
open('aether_p1.c', 'w', encoding='utf-8').write(src)
print('Wrote aether_p1.c')
