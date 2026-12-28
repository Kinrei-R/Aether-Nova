#include "touch.h"
/* Local device -> PlayerInput; commands -> simulation; state snapshot. */
static PlayerInput local_input_gather(void) {
    PlayerInput in = {0};
    in.tick = g_tick;
    in.player_id = (uint8_t)g_p->id;
    in.move_x = (g_keys['D'] || g_keys[VK_RIGHT]) - (g_keys['A'] || g_keys[VK_LEFT]);
    in.move_y = (g_keys['S'] || g_keys[VK_DOWN]) - (g_keys['W'] || g_keys[VK_UP]);
    double m = hypot(in.move_x, in.move_y);
    if (m > 0.0) { in.move_x /= m; in.move_y /= m; }
    in.aim_angle = atan2(g_mouse_y - HEIGHT * 0.5, g_mouse_x - WIDTH * 0.5);
    in.buttons = g_pressed | (g_mouse_down ? BTN_FIRE : 0);
    touch_apply(&in);
    g_pressed = 0;
    return in;
}
static void apply_actions(const PlayerInput* in) {
    if (in->buttons & BTN_DASH) trigger_dash();
    if (in->buttons & BTN_SHIELD) trigger_shield();
    if (in->buttons & BTN_MISSILE) trigger_missiles();
    if (in->buttons & BTN_MINE) trigger_gravity_mine();
    if (in->buttons & BTN_NOVA) trigger_overdrive();
}
typedef struct {
    uint32_t tick;
    Player players[MAX_PLAYERS];
    Enemy enemies[MAX_ENEMIES];
    Projectile shots[MAX_PROJECTILES];
} Snapshot;
static void sim_capture(Snapshot* s) {
    s->tick = g_tick;
    memcpy(s->players, g_players, sizeof(g_players));
    memcpy(s->enemies, g_enemies, sizeof(g_enemies));
    memcpy(s->shots, g_projectiles, sizeof(g_projectiles));
}
