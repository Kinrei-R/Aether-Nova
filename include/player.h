/* Per-player state, input commands, sim-to-presentation events. */
#include <stdint.h>
#define MAX_PLAYERS 4
enum { BTN_FIRE = 1, BTN_DASH = 2, BTN_SHIELD = 4, BTN_MISSILE = 8, BTN_MINE = 16, BTN_NOVA = 32 };
typedef struct {              /* same shape for keyboard, touch or network */
    uint32_t tick, buttons;
    uint8_t player_id;
    double move_x, move_y, aim_angle;
} PlayerInput;
typedef struct {              /* plain data, no pointers */
    int id, active, ship;
    double x, y, vx, vy, angle, roll, pitch, hp, max_hp, invuln;
    double fire_cd, dash_cd, dash_active, shield_cd, shield_active, missile_cd, mine_cd;
    double overdrive, overcharge;
    int wingmen, mods[3], skills[6], level, xp, xp_next, sp, scrap, docked;
} Player;
static Player g_players[MAX_PLAYERS] = {{.id = 0, .active = 1, .docked = -1}};
static Player* g_p = &g_players[0];
static PlayerInput g_in;
static float g_shake_scale = 1.0f;
static uint32_t g_pressed, g_tick, g_next_id;

#define g_selected_ship (g_p->ship)
#define g_px (g_p->x)
#define g_py (g_p->y)
#define g_pvx (g_p->vx)
#define g_pvy (g_p->vy)
#define g_pangle (g_p->angle)
#define g_roll (g_p->roll)
#define g_pitch (g_p->pitch)
#define g_hp (g_p->hp)
#define g_max_hp (g_p->max_hp)
#define g_invuln (g_p->invuln)
#define g_fire_cd (g_p->fire_cd)
#define g_dash_cd (g_p->dash_cd)
#define g_dash_active (g_p->dash_active)
#define g_shield_cd (g_p->shield_cd)
#define g_shield_active (g_p->shield_active)
#define g_missile_cd (g_p->missile_cd)
#define g_mine_cd (g_p->mine_cd)
#define g_overdrive (g_p->overdrive)
#define g_overcharge_timer (g_p->overcharge)
#define g_wingmen (g_p->wingmen)
#define g_mods (g_p->mods)
#define g_skills (g_p->skills)
#define g_level (g_p->level)
#define g_xp (g_p->xp)
#define g_xp_next (g_p->xp_next)
#define g_sp (g_p->sp)
#define g_scrap (g_p->scrap)
#define g_docked_station (g_p->docked)

/* cosmetic randomness must not disturb the simulation's rand() */
static double fx_rand(double a, double b) {
    static uint32_t s = 7;
    s = s * 1664525u + 1013904223u;
    return a + (s >> 8) / 16777215.0 * (b - a);
}
static int g_sfx_q[32], g_sfx_n;
static void events_drain(void) {
    for (int i = 0; i < g_sfx_n; i++) play_sfx(g_sfx_q[i]);
    g_sfx_n = 0;
}
static void ev_sfx(int k) { if (g_sfx_n < 32) g_sfx_q[g_sfx_n++] = k; }
#define play_sfx(k) ev_sfx(k)
