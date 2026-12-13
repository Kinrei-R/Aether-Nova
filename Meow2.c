#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <mmsystem.h>
#include <math.h>
#include <stdlib.h>
#include <stdio.h>
#include <stdbool.h>
#include <string.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif
#define TAU (M_PI * 2.0)

// ============================================================================
// ENGINE & WORLD CONSTANTS
// ============================================================================
#define WIDTH 1180
#define HEIGHT 780
#define SECTOR_SIZE 5400.0
#define HALF_SECTOR (SECTOR_SIZE * 0.5)
#define FOV 760.0
#define FIXED_DT (1.0 / 60.0)

#define MAX_PARTICLES 320
#define MAX_PROJECTILES 240
#define MAX_ENEMIES 55
#define MAX_SHOCKWAVES 24
#define MAX_TEXTS 36
#define MAX_LANDMARKS 22
#define MAX_ASTEROIDS 50
#define MAX_SCRAP 100
#define MAX_STARS 140
#define MAX_TRAILS 48

// ============================================================================
// 3D MATH & DATA STRUCTURES
// ============================================================================
typedef struct {
    double x, y, z;
} Vec3;

typedef enum {
    STATE_MENU,
    STATE_PLAYING,
    STATE_SKILL_TREE,
    STATE_MAP,
    STATE_SHOP,
    STATE_MOD_PICK,
    STATE_WARPING,
    STATE_PAUSED,
    STATE_GAMEOVER,
    STATE_VICTORY
} GameState;

typedef struct {
    const char* name;
    const char* subtitle;
    COLORREF bg_col;
    COLORREF grid_col;
    COLORREF accent_col;
    int relics_needed;
    int asteroid_count;
    bool has_emp;
    bool is_boss_sector;
} SectorTheme;

typedef struct {
    const char* name;
    const char* role;
    const char* desc;
    COLORREF color;
    COLORREF dim;
    double hp;
    double accel;
    double turn_speed;
    double fire_rate;
    double damage;
    double bullet_speed;
    double dash_cd;
    int spread;
    bool pierce;
} ShipSpec;

typedef struct {
    bool active;
    Vec3 pos;
    Vec3 vel;
    double life, max_life, size;
    COLORREF color;
} Particle;

typedef struct {
    double x, y, life;
} TrailNode;

typedef struct {
    bool active;
    double x, y, radius, max_radius;
    double life, max_life;
    COLORREF color;
} Shockwave;

typedef struct {
    bool active;
    double x, y, vy, life;
    char text[56];
    COLORREF color;
} FloatingText;

typedef struct {
    bool active;
    int kind; // 0 = standard, 1 = homing missile, 2 = gravity mine
    double x, y, vx, vy;
    double radius, damage, life;
    bool friendly, pierce;
    int bounces;
    COLORREF color;
    int last_hit_idx;
} Projectile;

typedef struct {
    bool active;
    int kind; // 0 = 3D octahedron chaser, 1 = 3D bipyramid sniper, 2 = 3D dreadnought, 3 = ace rival, 4 = citadel overlord
    double x, y, vx, vy;
    double angle, rx, ry, rz, aim_angle;
    double flash_timer, ai_timer, slow_timer, dash_cd;
    double radius, hp, max_hp, speed;
    int xp_val, score_val, scrap_val;
    bool charging;
    COLORREF color, dim;
} Enemy;

typedef struct {
    double x, y, z;
    int kind; // 0 = 3D Relic Beacon, 1 = 3D Orbital Station, 2 = 3D Monolith
    double radius, rx, ry, rz;
    bool decrypted;
} Landmark;

typedef struct {
    bool active;
    double x, y, vx, vy;
    double radius, hp, max_hp;
    double rx, ry, rz, vrx, vry, vrz;
} Asteroid;

typedef struct {
    bool active;
    double x, y, vx, vy;
    int value;
    double life;
} ScrapShard;

typedef struct {
    double x, y, z, r;
    COLORREF color;
} Star;

// ============================================================================
// 4 CAMPAIGN SECTORS, ARMORY & UPGRADES
// ============================================================================
static const SectorTheme SECTORS[4] = {
    {
        "SECTOR 01 // EXOSKELETON PERIMETER",
        "OBJECTIVE: Decrypt 3 Relic Beacons to ignite the 3D Warp Gate.",
        RGB(3, 6, 14), RGB(12, 24, 44), RGB(0, 245, 255),
        3, 10, false, false
    },
    {
        "SECTOR 02 // KESSLER ASTEROID BELT",
        "OBJECTIVE: Mine 3D Asteroids for Scrap & decrypt 3 Relic Beacons.",
        RGB(14, 10, 6), RGB(38, 26, 14), RGB(245, 158, 11),
        3, 44, false, false
    },
    {
        "SECTOR 03 // ION STORM NEBULA",
        "OBJECTIVE: Survive EMP Lightning (2x Overdrive) & decrypt 3 Beacons.",
        RGB(14, 5, 26), RGB(34, 14, 58), RGB(192, 132, 252),
        3, 14, true, false
    },
    {
        "SECTOR 04 // THE SOVEREIGN CITADEL",
        "FINAL OBJECTIVE: Destroy the 3D Citadel Overlord at Sector Core!",
        RGB(20, 4, 10), RGB(48, 12, 24), RGB(255, 42, 95),
        0, 8, false, true
    }
};

static const ShipSpec SHIPS[3] = {
    {
        "VANGUARD MK-IV", "INTERCEPTOR // BALANCED",
        "Twin rapid pulse cannons, agile 3D roll thrusters & balanced hull.",
        RGB(0, 245, 255), RGB(12, 74, 110),
        125.0, 2350.0, 9.2, 0.095, 21.0, 940.0, 0.92, 1, false
    },
    {
        "SPECTRE-X RAIL", "RECON // PIERCING RAILGUN",
        "Hyper-velocity rail slugs pierce entire enemy formations.",
        RGB(56, 189, 248), RGB(30, 58, 138),
        105.0, 2800.0, 11.5, 0.155, 42.0, 1300.0, 0.68, 1, true
    },
    {
        "BASTION-9 SIEGE", "DREADNOUGHT // TRIPLE SCATTER",
        "Heavy armored hull firing a wide 3-way plasma barrage.",
        RGB(245, 158, 11), RGB(69, 26, 3),
        180.0, 2050.0, 7.4, 0.145, 19.0, 840.0, 1.15, 3, false
    }
};

static const char* MOD_NAMES[3] = {
    "RICOCHET AMPLIFIER",
    "CRYO-LATTICE ROUNDS",
    "VAMPIRIC SIPHON CORE"
};

static const char* MOD_DESCS[3] = {
    "Primary projectiles bounce off 3D asteroids (+2 bounces).",
    "Primary hits chill hostiles, slowing movement & rotation by 40%.",
    "Every 8th hostile eliminated restores +14 Hull Integrity."
};

// ============================================================================
// PROCEDURAL 16-BIT PCM AUDIO SYNTHESIZER (WINMM)
// ============================================================================
#define SAMPLE_RATE 22050
static BYTE* g_snd_laser = NULL;
static BYTE* g_snd_boom = NULL;
static BYTE* g_snd_warp = NULL;
static BYTE* g_snd_bgm_explore = NULL;
static BYTE* g_snd_bgm_battle = NULL;
static int g_bgm_mode = 0; // 0 = none, 1 = explore, 2 = battle
static double g_bgm_timer = 0.0;

static BYTE* build_wav_buffer(int num_samples, int kind) {
    int data_bytes = num_samples * 2;
    BYTE* buf = (BYTE*)calloc(1, 44 + data_bytes);
    if (!buf) return NULL;

    memcpy(buf, "RIFF", 4);
    *(DWORD*)(buf + 4) = 36 + data_bytes;
    memcpy(buf + 8, "WAVEfmt ", 8);
    *(DWORD*)(buf + 16) = 16;
    *(WORD*)(buf + 20) = 1; // PCM
    *(WORD*)(buf + 22) = 1; // Mono
    *(DWORD*)(buf + 24) = SAMPLE_RATE;
    *(DWORD*)(buf + 28) = SAMPLE_RATE * 2;
    *(WORD*)(buf + 32) = 2;
    *(WORD*)(buf + 34) = 16;
    memcpy(buf + 36, "data", 4);
    *(DWORD*)(buf + 40) = data_bytes;

    short* pcm = (short*)(buf + 44);
    double phase = 0.0;
    for (int i = 0; i < num_samples; i++) {
        double t = (double)i / (double)SAMPLE_RATE;
        double dur = (double)num_samples / (double)SAMPLE_RATE;
        double env = 1.0 - (t / dur);
        double sample = 0.0;

        if (kind == 0) {
            double freq = 880.0 - 660.0 * (t / dur);
            phase += TAU * freq / SAMPLE_RATE;
            sample = (sin(phase) > 0.0 ? 0.35 : -0.35) * env * env;
        } else if (kind == 1) {
            double noise = ((double)rand() / (double)RAND_MAX) * 2.0 - 1.0;
            phase += TAU * (95.0 * env + 30.0) / SAMPLE_RATE;
            sample = (noise * 0.65 + sin(phase) * 0.35) * env * env;
        } else if (kind == 2) {
            int step = (int)(t * 14.0) % 4;
            double freqs[4] = {330.0, 440.0, 554.37, 659.25};
            phase += TAU * freqs[step] / SAMPLE_RATE;
            sample = sin(phase) * 0.45 * env;
        } else if (kind == 3) {
            double notes[4] = {110.0, 130.81, 98.0, 110.0};
            int idx = (int)(t / 1.0) % 4;
            double f = notes[idx];
            phase += TAU * f / SAMPLE_RATE;
            double sub = sin(phase) * 0.22 + sin(phase * 2.0) * 0.08;
            double pulse = 0.7 + 0.3 * sin(TAU * 2.0 * t);
            sample = sub * pulse;
        } else if (kind == 4) {
            double bass_notes[8] = {110.0, 110.0, 130.81, 146.83, 110.0, 110.0, 164.81, 146.83};
            int idx = (int)(t * 4.0) % 8;
            double beat_env = 1.0 - fmod(t * 4.0, 1.0);
            phase += TAU * bass_notes[idx] / SAMPLE_RATE;
            double saw = fmod(phase / TAU, 1.0) * 2.0 - 1.0;
            sample = saw * 0.24 * beat_env;
        }

        if (sample > 0.95) sample = 0.95;
        if (sample < -0.95) sample = -0.95;
        pcm[i] = (short)(sample * 32767.0);
    }
    return buf;
}

static void init_audio(void) {
    g_snd_laser = build_wav_buffer((int)(SAMPLE_RATE * 0.11), 0);
    g_snd_boom = build_wav_buffer((int)(SAMPLE_RATE * 0.34), 1);
    g_snd_warp = build_wav_buffer((int)(SAMPLE_RATE * 0.48), 2);
    g_snd_bgm_explore = build_wav_buffer(SAMPLE_RATE * 4, 3);
    g_snd_bgm_battle = build_wav_buffer(SAMPLE_RATE * 2, 4);
}

static void play_sfx(BYTE* wav) {
    if (wav) PlaySoundA((LPCSTR)wav, NULL, SND_MEMORY | SND_ASYNC | SND_NOSTOP);
}

// ============================================================================
// GLOBAL ENGINE STATE
// ============================================================================
static GameState g_state = STATE_MENU;
static int g_selected_ship = 0;
static int g_sector_idx = 0;
static bool g_keys[256] = {0};
static int g_mouse_x = WIDTH / 2;
static int g_mouse_y = HEIGHT / 2;
static bool g_mouse_down = false;
static bool g_cursor_hidden = false;

static double g_px, g_py, g_pvx, g_pvy, g_pangle, g_roll, g_pitch;
static double g_hp, g_max_hp, g_invuln;
static double g_fire_cd, g_dash_cd, g_dash_active;
static double g_shield_cd, g_shield_active, g_missile_cd, g_mine_cd, g_overdrive;
static double g_overcharge_timer = 0.0;
static int g_wingmen = 0;
static int g_mods[3] = {0, 0, 0};

static double g_cam_x, g_cam_y, g_shake, g_hitstop, g_dmg_flash;
static int g_level, g_xp, g_xp_next, g_sp, g_scrap, g_score, g_high_score = 0;
static int g_combo = 0, g_kills = 0, g_sector_relics = 0, g_total_relics = 0;
static double g_combo_timer = 0.0;
static int g_skills[6];
static double g_banner_timer = 0.0, g_spawn_timer = 0.0, g_trail_timer = 0.0, g_warp_timer = 0.0;
static int g_fps = 60;

static bool g_gate_open = false;
static double g_gate_x = HALF_SECTOR, g_gate_y = HALF_SECTOR, g_gate_spin = 0.0;
static bool g_waypoint_active = false;
static double g_waypoint_x = HALF_SECTOR, g_waypoint_y = HALF_SECTOR;
static int g_docked_station = -1;

static bool g_escort_active = false;
static double g_escort_x, g_escort_y, g_escort_hp, g_escort_timer, g_event_cd;
static double g_emp_timer = 5.0, g_emp_warn = 0.0, g_emp_x, g_emp_y;
static int g_next_rival_lvl = 3;

static Particle g_particles[MAX_PARTICLES];
static TrailNode g_trails[MAX_TRAILS];
static int g_trail_head = 0;
static Projectile g_projectiles[MAX_PROJECTILES];
static Enemy g_enemies[MAX_ENEMIES];
static Shockwave g_shockwaves[MAX_SHOCKWAVES];
static FloatingText g_texts[MAX_TEXTS];
static Landmark g_landmarks[MAX_LANDMARKS];
static Asteroid g_asteroids[MAX_ASTEROIDS];
static ScrapShard g_scrap_items[MAX_SCRAP];
static Star g_stars[MAX_STARS];

static HDC g_mem_dc = NULL;
static HBITMAP g_mem_bmp = NULL;
static HFONT g_font_lg, g_font_md, g_font_sm;

// ============================================================================
// 3D ROTATION & PERSPECTIVE PROJECTION HELPERS
// ============================================================================
static double rand_range(double min_v, double max_v) {
    return min_v + ((double)rand() / (double)RAND_MAX) * (max_v - min_v);
}

static Vec3 rotate_3d(Vec3 v, double rx, double ry, double rz) {
    double cx = cos(rx), sx = sin(rx);
    double y1 = v.y * cx - v.z * sx;
    double z1 = v.y * sx + v.z * cx;

    double cy = cos(ry), sy = sin(ry);
    double x2 = v.x * cy + z1 * sy;
    double z2 = -v.x * sy + z1 * cy;

    double cz = cos(rz), sz = sin(rz);
    double x3 = x2 * cz - y1 * sz;
    double y3 = x2 * sz + y1 * cz;
    return (Vec3){x3, y3, z2};
}

static POINT project_3d(Vec3 world_pt, double sx, double sy) {
    double z_depth = FOV + world_pt.z;
    if (z_depth < 60.0) z_depth = 60.0;
    double scale = FOV / z_depth;
    POINT pt;
    pt.x = (LONG)((double)WIDTH * 0.5 + (world_pt.x - g_cam_x) * scale + sx);
    pt.y = (LONG)((double)HEIGHT * 0.5 + (world_pt.y - g_cam_y) * scale + sy);
    return pt;
}

static void draw_3d_poly_bloom(HDC hdc, POINT* pts, int count, COLORREF fill, COLORREF glow, COLORREF core) {
    HPEN gpen = CreatePen(PS_SOLID, 5, glow);
    HBRUSH fbr = CreateSolidBrush(fill);
    SelectObject(hdc, gpen);
    SelectObject(hdc, fbr);
    Polygon(hdc, pts, count);
    DeleteObject(gpen);
    DeleteObject(fbr);

    HPEN cpen = CreatePen(PS_SOLID, 1, core);
    SelectObject(hdc, cpen);
    SelectObject(hdc, GetStockObject(NULL_BRUSH));
    Polygon(hdc, pts, count);
    DeleteObject(cpen);
}

static void set_cursor_visible(bool visible) {
    if (visible && g_cursor_hidden) {
        ShowCursor(TRUE);
        g_cursor_hidden = false;
    } else if (!visible && !g_cursor_hidden) {
        ShowCursor(FALSE);
        g_cursor_hidden = true;
    }
}

static void add_shake(double amt) {
    g_shake += amt;
    if (g_shake > 24.0) g_shake = 24.0;
}

static void spawn_burst(double x, double y, COLORREF col, int count, double smin, double smax, double sz) {
    for (int n = 0; n < count; n++) {
        for (int i = 0; i < MAX_PARTICLES; i++) {
            if (!g_particles[i].active) {
                double a = rand_range(0.0, TAU);
                double s = rand_range(smin, smax);
                double lf = rand_range(0.24, 0.58);
                g_particles[i] = (Particle){
                    true, {x, y, rand_range(-15.0, 15.0)},
                    {cos(a) * s, sin(a) * s, rand_range(40.0, 260.0)},
                    lf, lf, sz, col
                };
                break;
            }
        }
    }
}

static void spawn_shockwave(double x, double y, double max_r, double life, COLORREF col) {
    for (int i = 0; i < MAX_SHOCKWAVES; i++) {
        if (!g_shockwaves[i].active) {
            g_shockwaves[i] = (Shockwave){true, x, y, 8.0, max_r, life, life, col};
            break;
        }
    }
}

static void add_text(double x, double y, const char* str, COLORREF col, double life) {
    for (int i = 0; i < MAX_TEXTS; i++) {
        if (!g_texts[i].active) {
            g_texts[i].active = true;
            g_texts[i].x = x;
            g_texts[i].y = y;
            g_texts[i].vy = -44.0;
            g_texts[i].life = life;
            g_texts[i].color = col;
            snprintf(g_texts[i].text, sizeof(g_texts[i].text), "%s", str);
            break;
        }
    }
}

static void spawn_scrap(double x, double y, int total_val) {
    int pieces = (total_val >= 30) ? 5 : ((total_val >= 12) ? 3 : 2);
    int per_piece = (total_val / pieces > 0) ? (total_val / pieces) : 1;
    for (int n = 0; n < pieces; n++) {
        for (int i = 0; i < MAX_SCRAP; i++) {
            if (!g_scrap_items[i].active) {
                double a = rand_range(0.0, TAU);
                double s = rand_range(60.0, 190.0);
                g_scrap_items[i] = (ScrapShard){
                    true, x, y, cos(a) * s, sin(a) * s, per_piece, 25.0
                };
                break;
            }
        }
    }
}

static void gain_xp(int amount) {
    g_xp += amount;
    while (g_xp >= g_xp_next) {
        g_xp -= g_xp_next;
        g_level++;
        g_sp++;
        g_xp_next = (int)((double)g_xp_next * 1.24);
        g_hp += g_max_hp * 0.35;
        if (g_hp > g_max_hp) g_hp = g_max_hp;
        add_shake(8.5);
        spawn_shockwave(g_px, g_py, 190.0, 0.45, RGB(16, 185, 129));
        char buf[56];
        snprintf(buf, sizeof(buf), "LEVEL UP! PILOT LVL %d (+1 SP)", g_level);
        add_text(g_px, g_py - 38.0, buf, RGB(16, 185, 129), 1.25);
    }
}

// ============================================================================
// SECTOR INITIALIZATION & ENEMY SPAWNERS
// ============================================================================
static void spawn_enemy_unit(int kind, double x, double y, double scale) {
    for (int i = 0; i < MAX_ENEMIES; i++) {
        if (!g_enemies[i].active) {
            Enemy* e = &g_enemies[i];
            e->active = true;
            e->kind = kind;
            e->x = fmax(160.0, fmin(SECTOR_SIZE - 160.0, x));
            e->y = fmax(160.0, fmin(SECTOR_SIZE - 160.0, y));
            e->vx = 0.0;
            e->vy = 0.0;
            e->angle = rand_range(0.0, TAU);
            e->rx = rand_range(0.0, TAU);
            e->ry = rand_range(0.0, TAU);
            e->rz = rand_range(0.0, TAU);
            e->flash_timer = 0.0;
            e->ai_timer = rand_range(0.5, 1.8);
            e->slow_timer = 0.0;
            e->dash_cd = 2.5;
            e->charging = false;

            if (kind == 0) {
                e->radius = 18.0;
                e->max_hp = 38.0 * scale;
                e->speed = fmin(340.0, 185.0 + (double)g_level * 8.5);
                e->xp_val = 28;
                e->score_val = 100;
                e->scrap_val = 7;
                e->color = RGB(255, 42, 95);
                e->dim = RGB(76, 5, 25);
            } else if (kind == 1) {
                e->radius = 22.0;
                e->max_hp = 58.0 * scale;
                e->speed = 115.0;
                e->xp_val = 52;
                e->score_val = 240;
                e->scrap_val = 14;
                e->color = RGB(251, 191, 36);
                e->dim = RGB(69, 26, 3);
            } else if (kind == 2) {
                e->radius = 56.0;
                e->max_hp = 820.0 * scale;
                e->speed = 92.0;
                e->xp_val = 340;
                e->score_val = 2000;
                e->scrap_val = 45;
                e->color = RGB(192, 132, 252);
                e->dim = RGB(46, 16, 101);
            } else if (kind == 3) {
                e->radius = 22.0;
                e->max_hp = 260.0 * scale;
                e->speed = 290.0;
                e->xp_val = 220;
                e->score_val = 1400;
                e->scrap_val = 35;
                e->color = RGB(244, 63, 94);
                e->dim = RGB(136, 19, 55);
            } else {
                e->radius = 84.0;
                e->max_hp = 2800.0;
                e->speed = 78.0;
                e->xp_val = 1200;
                e->score_val = 12000;
                e->scrap_val = 160;
                e->color = RGB(255, 42, 95);
                e->dim = RGB(80, 7, 36);
            }
            e->hp = e->max_hp;
            break;
        }
    }
}

static void spawn_patrol(int count) {
    const SectorTheme* sec = &SECTORS[g_sector_idx];
    double scale = (1.0 + (double)(g_level - 1) * 0.20) * (1.0 + (double)g_sector_idx * 0.22);

    for (int n = 0; n < count; n++) {
        double a = rand_range(0.0, TAU);
        double d = rand_range(620.0, 940.0);
        int kind = ((g_level >= 2 || g_sector_idx >= 1) && (n % 3 == 0)) ? 1 : 0;
        spawn_enemy_unit(kind, g_px + cos(a) * d, g_py + sin(a) * d, scale);
    }

    bool boss_exists = false;
    for (int i = 0; i < MAX_ENEMIES; i++) {
        if (g_enemies[i].active && (g_enemies[i].kind == 2 || g_enemies[i].kind == 4)) boss_exists = true;
    }
    if (!sec->is_boss_sector && (g_level >= 2 || g_sector_idx >= 1) && !boss_exists && rand_range(0.0, 1.0) < 0.35) {
        double a = rand_range(0.0, TAU);
        spawn_enemy_unit(2, g_px + cos(a) * 840.0, g_py + sin(a) * 840.0, scale);
        add_text(g_px, g_py - 56.0, "WARNING: 3D DREADNOUGHT DETECTED", RGB(192, 132, 252), 1.5);
    }
}

static void load_sector(int sector_index, bool reset_player) {
    g_sector_idx = sector_index % 4;
    const SectorTheme* sec = &SECTORS[g_sector_idx];
    const ShipSpec* spec = &SHIPS[g_selected_ship];

    for (int i = 0; i < MAX_PARTICLES; i++) g_particles[i].active = false;
    for (int i = 0; i < MAX_PROJECTILES; i++) g_projectiles[i].active = false;
    for (int i = 0; i < MAX_ENEMIES; i++) g_enemies[i].active = false;
    for (int i = 0; i < MAX_SHOCKWAVES; i++) g_shockwaves[i].active = false;
    for (int i = 0; i < MAX_TEXTS; i++) g_texts[i].active = false;
    for (int i = 0; i < MAX_TRAILS; i++) g_trails[i].life = 0.0;
    for (int i = 0; i < MAX_SCRAP; i++) g_scrap_items[i].active = false;
    for (int i = 0; i < MAX_ASTEROIDS; i++) g_asteroids[i].active = false;

    if (reset_player) {
        for (int i = 0; i < 6; i++) g_skills[i] = 0;
        for (int i = 0; i < 3; i++) g_mods[i] = 0;
        g_level = 1;
        g_xp = 0;
        g_xp_next = 120;
        g_sp = 1;
        g_scrap = 30;
        g_score = 0;
        g_combo = 0;
        g_combo_timer = 0.0;
        g_kills = 0;
        g_total_relics = 0;
        g_wingmen = 0;
        g_overcharge_timer = 0.0;
        g_max_hp = spec->hp;
        g_hp = g_max_hp;
        g_overdrive = 50.0;
        g_next_rival_lvl = 3;
    } else {
        g_hp = fmin(g_max_hp, g_hp + g_max_hp * 0.40);
    }

    g_sector_relics = 0;
    g_gate_open = false;
    g_gate_x = HALF_SECTOR;
    g_gate_y = HALF_SECTOR;
    g_waypoint_active = false;
    g_docked_station = -1;
    g_escort_active = false;
    g_event_cd = 16.0;
    g_emp_timer = 5.5;
    g_emp_warn = 0.0;
    g_banner_timer = 6.0;
    g_spawn_timer = 0.0;
    g_trail_timer = 0.0;

    g_px = 1100.0;
    g_py = HALF_SECTOR;
    g_pvx = 0.0;
    g_pvy = 0.0;
    g_pangle = 0.0;
    g_roll = 0.0;
    g_pitch = 0.0;
    g_invuln = 1.2;
    g_cam_x = g_px;
    g_cam_y = g_py;
    g_shake = 0.0;
    g_hitstop = 0.0;
    g_dmg_flash = 0.0;

    for (int i = 0; i < MAX_LANDMARKS; i++) {
        double a = ((double)i / (double)MAX_LANDMARKS) * TAU + rand_range(-0.2, 0.2);
        double dist = rand_range(850.0, HALF_SECTOR - 420.0);
        double lx = HALF_SECTOR + cos(a) * dist;
        double ly = HALF_SECTOR + sin(a) * dist;
        if (hypot(lx - g_px, ly - g_py) < 420.0) lx += 520.0;

        int kind = 2;
        if (!sec->is_boss_sector && i < 4) kind = 0;
        else if (i >= 4 && i < 9) kind = 1;

        g_landmarks[i] = (Landmark){
            lx, ly, (kind == 2) ? 180.0 : 0.0,
            kind, (kind == 0) ? 46.0 : ((kind == 1) ? 88.0 : 75.0),
            rand_range(0.0, TAU), rand_range(0.0, TAU), rand_range(0.0, TAU), false
        };
    }

    for (int i = 0; i < sec->asteroid_count && i < MAX_ASTEROIDS; i++) {
        double ax = rand_range(400.0, SECTOR_SIZE - 400.0);
        double ay = rand_range(400.0, SECTOR_SIZE - 400.0);
        if (hypot(ax - g_px, ay - g_py) < 420.0 || hypot(ax - HALF_SECTOR, ay - HALF_SECTOR) < 520.0) continue;
        double r = rand_range(28.0, 56.0);
        g_asteroids[i] = (Asteroid){
            true, ax, ay, rand_range(-24.0, 24.0), rand_range(-24.0, 24.0),
            r, r * 2.2, r * 2.2,
            rand_range(0.0, TAU), rand_range(0.0, TAU), rand_range(0.0, TAU),
            rand_range(-1.4, 1.4), rand_range(-1.4, 1.4), rand_range(-1.4, 1.4)
        };
    }

    if (sec->is_boss_sector) {
        spawn_enemy_unit(4, HALF_SECTOR + 650.0, HALF_SECTOR, 1.0);
        g_waypoint_active = true;
        g_waypoint_x = HALF_SECTOR + 650.0;
        g_waypoint_y = HALF_SECTOR;
    } else if (g_state == STATE_PLAYING) {
        spawn_patrol(6);
    }
}

// ============================================================================
// COMBAT & ABILITY ACTIONS
// ============================================================================
static void get_move_vec(double* dx, double* dy) {
    *dx = 0.0;
    *dy = 0.0;
    if (g_keys['W'] || g_keys[VK_UP]) *dy -= 1.0;
    if (g_keys['S'] || g_keys[VK_DOWN]) *dy += 1.0;
    if (g_keys['A'] || g_keys[VK_LEFT]) *dx -= 1.0;
    if (g_keys['D'] || g_keys[VK_RIGHT]) *dx += 1.0;
    double m = hypot(*dx, *dy);
    if (m > 0.0) {
        *dx /= m;
        *dy /= m;
    }
}

static void trigger_dash(void) {
    if (g_dash_cd > 0.0) return;
    double mx, my;
    get_move_vec(&mx, &my);
    if (mx == 0.0 && my == 0.0) {
        mx = cos(g_pangle);
        my = sin(g_pangle);
    }
    double mult = 1.0 + (double)g_skills[1] * 0.12;
    g_pvx = mx * 1040.0 * mult;
    g_pvy = my * 1040.0 * mult;
    g_dash_cd = SHIPS[g_selected_ship].dash_cd * pow(0.88, (double)g_skills[1]);
    g_dash_active = 0.20;
    g_pitch = 0.65;
    g_invuln = 0.32;
    add_shake(5.5);
    play_sfx(g_snd_warp);
    spawn_shockwave(g_px, g_py, 85.0, 0.26, SHIPS[g_selected_ship].color);
    spawn_burst(g_px, g_py, SHIPS[g_selected_ship].color, 16, 55.0, 230.0, 3.2);
}

static void trigger_shield(void) {
    if (g_shield_cd > 0.0) return;
    g_shield_active = 2.8 + (double)g_skills[3] * 0.45;
    g_shield_cd = fmax(4.2, 8.8 - (double)g_skills[3] * 0.65);
    add_shake(4.5);
    play_sfx(g_snd_warp);
    spawn_shockwave(g_px, g_py, 90.0, 0.30, RGB(0, 245, 255));
    add_text(g_px, g_py - 28.0, "AEGIS 3D DEFLECTOR ONLINE", RGB(0, 245, 255), 0.75);
}

static void trigger_missiles(void) {
    if (g_missile_cd > 0.0) return;
    g_missile_cd = fmax(2.6, 6.2 - (double)g_skills[4] * 0.5);
    int count = 6 + g_skills[4] * 2;
    double dmg = 28.0 + (double)g_skills[4] * 8.5;
    add_shake(6.0);
    play_sfx(g_snd_laser);

    for (int n = 0; n < count; n++) {
        for (int i = 0; i < MAX_PROJECTILES; i++) {
            if (!g_projectiles[i].active) {
                double spread = ((double)n - (double)(count - 1) * 0.5) * 0.28;
                double a = g_pangle + spread;
                g_projectiles[i] = (Projectile){
                    true, 1, g_px, g_py, cos(a) * 480.0, sin(a) * 480.0,
                    4.2, dmg, 2.7, true, false, 0, RGB(250, 204, 21), -1
                };
                break;
            }
        }
    }
    char buf[32];
    snprintf(buf, sizeof(buf), "SWARM SALVO x%d", count);
    add_text(g_px, g_py - 28.0, buf, RGB(250, 204, 21), 0.75);
}

static void trigger_gravity_mine(void) {
    if (g_mine_cd > 0.0) return;
    g_mine_cd = 5.0;
    for (int i = 0; i < MAX_PROJECTILES; i++) {
        if (!g_projectiles[i].active) {
            g_projectiles[i] = (Projectile){
                true, 2, g_px - cos(g_pangle) * 20.0, g_py - sin(g_pangle) * 20.0,
                0.0, 0.0, 12.0, 150.0 + (double)g_skills[0] * 22.0,
                3.2, true, true, 0, RGB(168, 85, 247), -1
            };
            spawn_shockwave(g_px, g_py, 55.0, 0.25, RGB(168, 85, 247));
            add_text(g_px, g_py - 28.0, "SINGULARITY MINE DEPLOYED", RGB(168, 85, 247), 0.75);
            break;
        }
    }
}

static void damage_enemy(int idx, double dmg, double hx, double hy, bool apply_cryo) {
    Enemy* e = &g_enemies[idx];
    e->hp -= dmg;
    e->flash_timer = 0.06;
    if (apply_cryo && g_mods[1] > 0) e->slow_timer = 2.8;
    spawn_burst(hx, hy, RGB(255, 255, 255), 4, 55.0, 175.0, 2.4);

    char dstr[16];
    snprintf(dstr, sizeof(dstr), "%d", (int)dmg);
    add_text(hx + rand_range(-10.0, 10.0), hy - 10.0, dstr, RGB(226, 232, 240), 0.52);

    if (e->hp <= 0.0 && e->active) {
        e->active = false;
        g_kills++;
        g_combo = (g_combo < 8) ? (g_combo + 1) : 8;
        g_combo_timer = 3.6;
        play_sfx(g_snd_boom);

        if (g_mods[2] > 0 && (g_kills % 8 == 0)) {
            g_hp = fmin(g_max_hp, g_hp + 14.0 * (double)g_mods[2]);
            add_text(g_px, g_py - 42.0, "VAMPIRIC SIPHON +14 HP", RGB(244, 63, 94), 0.85);
        }

        int mult = (g_combo > 1) ? g_combo : 1;
        g_score += e->score_val * mult;
        if (g_score > g_high_score) g_high_score = g_score;
        gain_xp(e->xp_val + (mult - 1) * 6);
        spawn_scrap(e->x, e->y, e->scrap_val);

        double od_mult = SECTORS[g_sector_idx].has_emp ? 2.0 : 1.0;
        double siphon = (1.0 + (double)g_skills[5] * 0.25) * od_mult;
        g_overdrive = fmin(100.0, g_overdrive + ((e->kind >= 2) ? 38.0 : 14.0) * siphon);

        bool is_boss = (e->kind == 2 || e->kind == 4);
        g_hitstop = is_boss ? 0.05 : 0.014;
        add_shake(is_boss ? 18.0 : 5.2);
        spawn_shockwave(e->x, e->y, is_boss ? 210.0 : 62.0, 0.38, e->color);
        spawn_burst(e->x, e->y, e->color, is_boss ? 48 : 16, 75.0, 380.0, 4.0);

        char xstr[36];
        if (mult > 1) snprintf(xstr, sizeof(xstr), "+%d XP (%dx)", e->xp_val, mult);
        else snprintf(xstr, sizeof(xstr), "+%d XP", e->xp_val);
        add_text(e->x, e->y - 16.0, xstr, RGB(16, 185, 129), 0.78);

        if (e->kind == 4) {
            g_state = STATE_VICTORY;
            set_cursor_visible(true);
        }
    }
}

static void trigger_overdrive(void) {
    if (g_overdrive < 100.0) return;
    g_overdrive = 0.0;
    g_invuln = 0.75;
    g_hitstop = 0.05;
    add_shake(19.0);
    play_sfx(g_snd_boom);
    double rad = 500.0 + (double)g_skills[5] * 55.0;
    COLORREF col = SHIPS[g_selected_ship].color;
    spawn_shockwave(g_px, g_py, rad, 0.48, col);
    spawn_shockwave(g_px, g_py, rad * 0.68, 0.35, RGB(255, 255, 255));
    spawn_burst(g_px, g_py, col, 42, 150.0, 540.0, 4.5);
    add_text(g_px, g_py - 34.0, "SINGULARITY NOVA!", col, 0.88);

    for (int i = 0; i < MAX_PROJECTILES; i++) {
        if (g_projectiles[i].active && !g_projectiles[i].friendly) {
            g_projectiles[i].active = false;
        }
    }
    double dmg = 210.0 + (double)g_skills[0] * 32.0;
    for (int i = 0; i < MAX_ENEMIES; i++) {
        if (g_enemies[i].active && hypot(g_enemies[i].x - g_px, g_enemies[i].y - g_py) < rad) {
            damage_enemy(i, dmg, g_enemies[i].x, g_enemies[i].y, false);
        }
    }
}

static void damage_player(double dmg) {
    g_hp = fmax(0.0, g_hp - dmg);
    g_invuln = 0.85;
    g_hitstop = 0.045;
    g_dmg_flash = 0.32;
    g_combo = 0;
    add_shake(14.0);
    play_sfx(g_snd_boom);
    spawn_shockwave(g_px, g_py, 95.0, 0.30, RGB(255, 42, 95));
    spawn_burst(g_px, g_py, RGB(255, 42, 95), 22, 90.0, 320.0, 3.2);

    char buf[16];
    snprintf(buf, sizeof(buf), "-%d", (int)dmg);
    add_text(g_px, g_py - 24.0, buf, RGB(255, 42, 95), 0.75);

    if (g_hp <= 0.0) {
        g_state = STATE_GAMEOVER;
        set_cursor_visible(true);
    }
}

// ============================================================================
// PHYSICS, 3D ROTATION & ADAPTIVE AUDIO SIMULATION
// ============================================================================
static void step_physics(double dt, double elapsed_total) {
    if (g_hitstop > 0.0) {
        g_hitstop -= dt;
        return;
    }

    const ShipSpec* spec = &SHIPS[g_selected_ship];
    const SectorTheme* sec = &SECTORS[g_sector_idx];

    g_shake = fmax(0.0, g_shake - 45.0 * dt);
    g_dmg_flash = fmax(0.0, g_dmg_flash - 2.4 * dt);
    if (g_banner_timer > 0.0) g_banner_timer -= dt;
    if (g_overcharge_timer > 0.0) g_overcharge_timer -= dt;
    if (g_combo_timer > 0.0) {
        g_combo_timer -= dt;
        if (g_combo_timer <= 0.0) g_combo = 0;
    }

    g_invuln = fmax(0.0, g_invuln - dt);
    g_dash_cd = fmax(0.0, g_dash_cd - dt);
    g_dash_active = fmax(0.0, g_dash_active - dt);
    g_shield_cd = fmax(0.0, g_shield_cd - dt);
    g_shield_active = fmax(0.0, g_shield_active - dt);
    g_missile_cd = fmax(0.0, g_missile_cd - dt);
    g_mine_cd = fmax(0.0, g_mine_cd - dt);
    g_fire_cd = fmax(0.0, g_fire_cd - dt);
    g_gate_spin += dt * 1.4;

    if (g_skills[2] > 0 && g_hp < g_max_hp && !sec->has_emp) {
        g_hp = fmin(g_max_hp, g_hp + (double)g_skills[2] * 1.6 * dt);
    }

    double target_ang = atan2((double)g_mouse_y - (double)HEIGHT * 0.5, (double)g_mouse_x - (double)WIDTH * 0.5);
    double diff = fmod(target_ang - g_pangle + M_PI, TAU);
    if (diff < 0.0) diff += TAU;
    diff -= M_PI;

    double turn_rate = spec->turn_speed * (1.0 + (double)g_skills[1] * 0.08);
    double step = fmax(-turn_rate * dt, fmin(turn_rate * dt, diff * 10.5 * dt));
    g_pangle = fmod(g_pangle + step, TAU);

    double target_roll = fmax(-0.85, fmin(0.85, diff * 1.45));
    g_roll += (target_roll - g_roll) * 11.0 * dt;
    g_pitch += (0.0 - g_pitch) * 6.0 * dt;

    double mx, my;
    get_move_vec(&mx, &my);
    double accel = (g_dash_active <= 0.0) ? (spec->accel * (1.0 + (double)g_skills[1] * 0.12)) : 430.0;
    g_pvx += mx * accel * dt;
    g_pvy += my * accel * dt;

    double fric = (g_dash_active <= 0.0) ? 0.87 : 0.95;
    g_pvx *= fric;
    g_pvy *= fric;

    g_px = fmax(80.0, fmin(SECTOR_SIZE - 80.0, g_px + g_pvx * dt));
    g_py = fmax(80.0, fmin(SECTOR_SIZE - 80.0, g_py + g_pvy * dt));

    if (g_gate_open && hypot(g_px - g_gate_x, g_py - g_gate_y) < 75.0) {
        g_state = STATE_WARPING;
        g_warp_timer = 1.45;
        play_sfx(g_snd_warp);
        return;
    }

    g_trail_timer += dt;
    if (g_trail_timer >= 0.025) {
        g_trail_timer = 0.0;
        g_trails[g_trail_head] = (TrailNode){
            g_px - cos(g_pangle) * 14.0,
            g_py - sin(g_pangle) * 14.0,
            0.35
        };
        g_trail_head = (g_trail_head + 1) % MAX_TRAILS;
    }
    for (int i = 0; i < MAX_TRAILS; i++) {
        if (g_trails[i].life > 0.0) g_trails[i].life -= dt;
    }

    double lead_x = g_px + cos(g_pangle) * 60.0;
    double lead_y = g_py + sin(g_pangle) * 60.0;
    g_cam_x += (lead_x - g_cam_x) * 8.5 * dt;
    g_cam_y += (lead_y - g_cam_y) * 8.5 * dt;

    if ((g_mouse_down || g_overcharge_timer > 0.0) && g_fire_cd <= 0.0) {
        double oc_mult = (g_overcharge_timer > 0.0) ? 0.45 : 1.0;
        g_fire_cd = spec->fire_rate * pow(0.90, (double)g_skills[0]) * oc_mult;
        double dmg = spec->damage * (1.0 + (double)g_skills[0] * 0.18);
        double nose_x = g_px + cos(g_pangle) * 24.0;
        double nose_y = g_py + sin(g_pangle) * 24.0;
        play_sfx(g_snd_laser);

        for (int s = 0; s < spec->spread; s++) {
            for (int i = 0; i < MAX_PROJECTILES; i++) {
                if (!g_projectiles[i].active) {
                    double off = (spec->spread == 1) ? 0.0 : ((double)s - (double)(spec->spread - 1) * 0.5) * 0.13;
                    double a = g_pangle + off + rand_range(-0.02, 0.02);
                    g_projectiles[i] = (Projectile){
                        true, 0, nose_x, nose_y,
                        cos(a) * spec->bullet_speed, sin(a) * spec->bullet_speed,
                        4.5, dmg, 1.8, true, spec->pierce, g_mods[0] * 2,
                        (g_mods[1] > 0) ? RGB(125, 211, 252) : spec->color, -1
                    };
                    break;
                }
            }
        }
        g_pvx -= cos(g_pangle) * 14.0;
        g_pvy -= sin(g_pangle) * 14.0;

        for (int w = 0; w < g_wingmen; w++) {
            double wa = elapsed_total * 2.5 + (double)w * (TAU / (double)g_wingmen);
            double wx = g_px + cos(wa) * 44.0;
            double wy = g_py + sin(wa) * 44.0;
            for (int i = 0; i < MAX_PROJECTILES; i++) {
                if (!g_projectiles[i].active) {
                    g_projectiles[i] = (Projectile){
                        true, 0, wx, wy,
                        cos(g_pangle) * 900.0, sin(g_pangle) * 900.0,
                        3.5, dmg * 0.45, 1.4, true, false, 0, RGB(16, 185, 129), -1
                    };
                    break;
                }
            }
        }
    }

    if (sec->has_emp) {
        if (g_emp_warn <= 0.0) {
            g_emp_timer -= dt;
            if (g_emp_timer <= 0.0) {
                g_emp_timer = 5.0;
                g_emp_warn = 1.25;
                g_emp_x = g_px + g_pvx * 0.35 + rand_range(-90.0, 90.0);
                g_emp_y = g_py + g_pvy * 0.35 + rand_range(-90.0, 90.0);
            }
        } else {
            g_emp_warn -= dt;
            if (g_emp_warn <= 0.0) {
                spawn_shockwave(g_emp_x, g_emp_y, 145.0, 0.35, RGB(192, 132, 252));
                spawn_burst(g_emp_x, g_emp_y, RGB(192, 132, 252), 24, 90.0, 320.0, 3.2);
                add_shake(10.0);
                play_sfx(g_snd_boom);
                if (g_invuln <= 0.0 && g_shield_active <= 0.0 && hypot(g_px - g_emp_x, g_py - g_emp_y) < 145.0) {
                    damage_player(16.0);
                }
            }
        }
    }

    g_docked_station = -1;
    for (int i = 0; i < MAX_LANDMARKS; i++) {
        g_landmarks[i].rx += dt * 0.65;
        g_landmarks[i].ry += dt * 0.85;
        g_landmarks[i].rz += dt * 0.45;
        double d = hypot(g_px - g_landmarks[i].x, g_py - g_landmarks[i].y);
        if (g_landmarks[i].kind == 0 && !g_landmarks[i].decrypted) {
            if (d < g_landmarks[i].radius + 46.0) {
                g_landmarks[i].decrypted = true;
                g_sector_relics++;
                g_total_relics++;
                gain_xp(120);
                g_score += 700;
                g_overdrive = fmin(100.0, g_overdrive + 45.0);
                play_sfx(g_snd_warp);
                spawn_shockwave(g_landmarks[i].x, g_landmarks[i].y, 190.0, 0.45, RGB(16, 185, 129));

                if (g_sector_relics >= sec->relics_needed && !g_gate_open) {
                    g_gate_open = true;
                    g_waypoint_active = true;
                    g_waypoint_x = g_gate_x;
                    g_waypoint_y = g_gate_y;
                    add_text(g_px, g_py - 46.0, "3D WARP GATE IGNITED AT SECTOR CORE!", RGB(0, 245, 255), 1.8);
                } else {
                    g_state = STATE_MOD_PICK;
                    g_mouse_down = false;
                    set_cursor_visible(true);
                }
            }
        } else if (g_landmarks[i].kind == 1 && d < g_landmarks[i].radius + 65.0) {
            g_docked_station = i;
        }
    }

    if (g_level >= g_next_rival_lvl) {
        g_next_rival_lvl += 3;
        double a = rand_range(0.0, TAU);
        spawn_enemy_unit(3, g_px + cos(a) * 760.0, g_py + sin(a) * 760.0, 1.0 + (double)g_level * 0.15);
        add_text(g_px, g_py - 54.0, "ALERT: ACE RIVAL INTERCEPTOR ON VECTOR!", RGB(244, 63, 94), 1.6);
    }

    if (!g_escort_active && !sec->is_boss_sector) {
        g_event_cd -= dt;
        if (g_event_cd <= 0.0) {
            g_event_cd = 42.0;
            double a = rand_range(0.0, TAU);
            g_escort_active = true;
            g_escort_x = fmax(500.0, fmin(SECTOR_SIZE - 500.0, g_px + cos(a) * 1050.0));
            g_escort_y = fmax(500.0, fmin(SECTOR_SIZE - 500.0, g_py + sin(a) * 1050.0));
            g_escort_hp = 220.0;
            g_escort_timer = 20.0;
            if (!g_gate_open) {
                g_waypoint_active = true;
                g_waypoint_x = g_escort_x;
                g_waypoint_y = g_escort_y;
            }
            add_text(g_px, g_py - 48.0, "DISTRESS SIGNAL: DEFEND FREIGHTER!", RGB(56, 189, 248), 1.8);
            for (int k = 0; k < 4; k++) {
                double ea = rand_range(0.0, TAU);
                spawn_enemy_unit(0, g_escort_x + cos(ea) * 280.0, g_escort_y + sin(ea) * 280.0, 1.0 + (double)g_level * 0.15);
            }
        }
    } else if (g_escort_active) {
        g_escort_timer -= dt;
        for (int e = 0; e < MAX_ENEMIES; e++) {
            if (g_enemies[e].active && hypot(g_enemies[e].x - g_escort_x, g_enemies[e].y - g_escort_y) < 42.0) {
                g_escort_hp -= 14.0 * dt;
            }
        }
        if (g_escort_hp <= 0.0) {
            g_escort_active = false;
            spawn_burst(g_escort_x, g_escort_y, RGB(255, 42, 95), 32, 80.0, 320.0, 4.0);
            add_text(g_px, g_py - 44.0, "FREIGHTER LOST!", RGB(255, 42, 95), 1.5);
        } else if (g_escort_timer <= 0.0) {
            g_escort_active = false;
            g_sp++;
            gain_xp(250);
            g_scrap += 120;
            g_score += 2500;
            play_sfx(g_snd_warp);
            spawn_shockwave(g_escort_x, g_escort_y, 220.0, 0.5, RGB(56, 189, 248));
            add_text(g_px, g_py - 44.0, "FREIGHTER SAVED! +250 XP, +120 SCRAP, +1 SP", RGB(56, 189, 248), 1.8);
        }
    }

    for (int i = 0; i < MAX_ASTEROIDS; i++) {
        Asteroid* a = &g_asteroids[i];
        if (!a->active) continue;
        a->x += a->vx * dt;
        a->y += a->vy * dt;
        a->rx += a->vrx * dt;
        a->ry += a->vry * dt;
        a->rz += a->vrz * dt;
        if (a->x < 120.0 || a->x > SECTOR_SIZE - 120.0) a->vx = -a->vx;
        if (a->y < 120.0 || a->y > SECTOR_SIZE - 120.0) a->vy = -a->vy;

        double dp = hypot(g_px - a->x, g_py - a->y);
        if (dp < a->radius + 14.0) {
            double ang = atan2(g_py - a->y, g_px - a->x);
            g_px = a->x + cos(ang) * (a->radius + 15.0);
            g_py = a->y + sin(ang) * (a->radius + 15.0);
            g_pvx = cos(ang) * 260.0;
            g_pvy = sin(ang) * 260.0;
        }
    }

    for (int i = 0; i < MAX_SCRAP; i++) {
        ScrapShard* s = &g_scrap_items[i];
        if (!s->active) continue;
        s->life -= dt;
        if (s->life <= 0.0) {
            s->active = false;
            continue;
        }
        double dx = g_px - s->x;
        double dy = g_py - s->y;
        double d = hypot(dx, dy);
        if (d < 240.0 && d > 1.0) {
            s->vx += (dx / d) * 1450.0 * dt;
            s->vy += (dy / d) * 1450.0 * dt;
        }
        s->vx *= 0.93;
        s->vy *= 0.93;
        s->x += s->vx * dt;
        s->y += s->vy * dt;
        if (d < 26.0) {
            s->active = false;
            g_scrap += s->value;
            g_score += s->value * 10;
        }
    }

    for (int i = 0; i < MAX_PROJECTILES; i++) {
        Projectile* p = &g_projectiles[i];
        if (!p->active) continue;
        p->life -= dt;
        if (p->life <= 0.0) {
            if (p->kind == 2) {
                spawn_shockwave(p->x, p->y, 190.0, 0.40, RGB(168, 85, 247));
                spawn_burst(p->x, p->y, RGB(168, 85, 247), 26, 80.0, 340.0, 3.6);
                add_shake(10.0);
                play_sfx(g_snd_boom);
                for (int e = 0; e < MAX_ENEMIES; e++) {
                    if (g_enemies[e].active && hypot(g_enemies[e].x - p->x, g_enemies[e].y - p->y) < 190.0) {
                        damage_enemy(e, p->damage, g_enemies[e].x, g_enemies[e].y, false);
                    }
                }
            }
            p->active = false;
            continue;
        }

        if (p->kind == 1) {
            int best = -1;
            double best_d2 = 1e18;
            for (int e = 0; e < MAX_ENEMIES; e++) {
                if (!g_enemies[e].active) continue;
                double d2 = (g_enemies[e].x - p->x) * (g_enemies[e].x - p->x) + (g_enemies[e].y - p->y) * (g_enemies[e].y - p->y);
                if (d2 < best_d2) {
                    best_d2 = d2;
                    best = e;
                }
            }
            if (best >= 0) {
                double desired = atan2(g_enemies[best].y - p->y, g_enemies[best].x - p->x);
                double cur = atan2(p->vy, p->vx);
                double d_ang = fmod(desired - cur + M_PI, TAU);
                if (d_ang < 0.0) d_ang += TAU;
                d_ang -= M_PI;
                double na = cur + fmax(-6.8 * dt, fmin(6.8 * dt, d_ang));
                double spd = hypot(p->vx, p->vy) + 230.0 * dt;
                p->vx = cos(na) * spd;
                p->vy = sin(na) * spd;
            }
        } else if (p->kind == 2) {
            for (int e = 0; e < MAX_ENEMIES; e++) {
                if (!g_enemies[e].active || g_enemies[e].kind >= 2) continue;
                double dx = p->x - g_enemies[e].x;
                double dy = p->y - g_enemies[e].y;
                double d = hypot(dx, dy);
                if (d > 12.0 && d < 260.0) {
                    g_enemies[e].x += (dx / d) * 195.0 * dt;
                    g_enemies[e].y += (dy / d) * 195.0 * dt;
                }
            }
            continue;
        }

        p->x += p->vx * dt;
        p->y += p->vy * dt;

        bool hit_rock = false;
        for (int a = 0; a < MAX_ASTEROIDS; a++) {
            Asteroid* ast = &g_asteroids[a];
            if (!ast->active) continue;
            if (hypot(p->x - ast->x, p->y - ast->y) < p->radius + ast->radius) {
                if (p->friendly) {
                    ast->hp -= p->damage;
                    spawn_burst(p->x, p->y, RGB(148, 163, 184), 4, 40.0, 140.0, 2.0);
                    if (ast->hp <= 0.0) {
                        ast->active = false;
                        play_sfx(g_snd_boom);
                        spawn_burst(ast->x, ast->y, RGB(148, 163, 184), 18, 60.0, 240.0, 3.2);
                        spawn_scrap(ast->x, ast->y, 16);
                    }
                }
                if (p->bounces > 0) {
                    p->bounces--;
                    double n_ang = atan2(p->y - ast->y, p->x - ast->x);
                    double spd = hypot(p->vx, p->vy);
                    p->vx = cos(n_ang) * spd;
                    p->vy = sin(n_ang) * spd;
                } else {
                    p->active = false;
                }
                hit_rock = true;
                break;
            }
        }
        if (hit_rock) continue;

        if (p->friendly) {
            for (int e = 0; e < MAX_ENEMIES; e++) {
                if (!g_enemies[e].active || p->last_hit_idx == e) continue;
                if (hypot(p->x - g_enemies[e].x, p->y - g_enemies[e].y) < p->radius + g_enemies[e].radius) {
                    p->last_hit_idx = e;
                    damage_enemy(e, p->damage, p->x, p->y, (p->kind == 0));
                    if (!p->pierce) {
                        p->active = false;
                        break;
                    }
                }
            }
        } else {
            double dp = hypot(p->x - g_px, p->y - g_py);
            if (g_shield_active > 0.0 && dp < 48.0) {
                p->friendly = true;
                p->vx = -p->vx * 1.45;
                p->vy = -p->vy * 1.45;
                p->damage *= (1.8 + (double)g_skills[3] * 0.4);
                p->color = RGB(0, 245, 255);
                spawn_burst(p->x, p->y, RGB(0, 245, 255), 5, 45.0, 145.0, 2.2);
            } else if (g_invuln <= 0.0 && dp < p->radius + 12.0) {
                p->active = false;
                damage_player(14.0);
            }
        }
    }

    int active_enemies = 0;
    int close_hostiles = 0;
    for (int i = 0; i < MAX_ENEMIES; i++) {
        Enemy* e = &g_enemies[i];
        if (!e->active) continue;

        double dx = g_px - e->x;
        double dy = g_py - e->y;
        double dist = fmax(1.0, hypot(dx, dy));
        if (dist > 2500.0 && e->kind != 4) {
            e->active = false;
            continue;
        }
        active_enemies++;
        if (dist < 850.0) close_hostiles++;

        e->flash_timer = fmax(0.0, e->flash_timer - dt);
        e->slow_timer = fmax(0.0, e->slow_timer - dt);
        double spd_mult = (e->slow_timer > 0.0) ? 0.60 : 1.0;

        e->rx += dt * 1.8 * spd_mult;
        e->ry += dt * 2.2 * spd_mult;
        e->rz += dt * 1.3 * spd_mult;
        double nx = dx / dist, ny = dy / dist;
        e->angle = atan2(dy, dx);

        if (e->kind == 0) {
            e->vx += nx * e->speed * spd_mult * 4.5 * dt;
            e->vy += ny * e->speed * spd_mult * 4.5 * dt;
            e->vx *= 0.92;
            e->vy *= 0.92;
            e->x += e->vx * dt;
            e->y += e->vy * dt;
        } else if (e->kind == 1) {
            double mdir = (dist > 330.0) ? 1.0 : ((dist < 245.0) ? -0.8 : 0.0);
            double strafe = sin(elapsed_total * 2.0 + (double)i) * 0.65;
            e->x += (nx * mdir - ny * strafe) * e->speed * spd_mult * dt;
            e->y += (ny * mdir + nx * strafe) * e->speed * spd_mult * dt;

            e->ai_timer -= dt * spd_mult;
            if (e->ai_timer <= 0.68 && !e->charging) {
                e->charging = true;
                e->aim_angle = e->angle;
            }
            if (e->ai_timer <= 0.0) {
                e->charging = false;
                e->ai_timer = rand_range(2.2, 3.2);
                for (int p = 0; p < MAX_PROJECTILES; p++) {
                    if (!g_projectiles[p].active) {
                        g_projectiles[p] = (Projectile){
                            true, 0, e->x + cos(e->aim_angle) * 22.0, e->y + sin(e->aim_angle) * 22.0,
                            cos(e->aim_angle) * 560.0, sin(e->aim_angle) * 560.0,
                            5.0, 16.0, 2.2, false, false, 0, RGB(251, 191, 36), -1
                        };
                        break;
                    }
                }
            }
        } else if (e->kind == 3) {
            double strafe = cos(elapsed_total * 2.8) * 0.85;
            e->vx += (nx * 0.6 - ny * strafe) * e->speed * spd_mult * 4.0 * dt;
            e->vy += (ny * 0.6 + nx * strafe) * e->speed * spd_mult * 4.0 * dt;
            e->vx *= 0.91;
            e->vy *= 0.91;
            e->x += e->vx * dt;
            e->y += e->vy * dt;
            e->dash_cd -= dt;
            if (e->dash_cd <= 0.0 && dist < 400.0) {
                e->dash_cd = 3.2;
                e->vx = -ny * 680.0;
                e->vy = nx * 680.0;
                spawn_shockwave(e->x, e->y, 60.0, 0.25, e->color);
            }
            e->ai_timer -= dt * spd_mult;
            if (e->ai_timer <= 0.0) {
                e->ai_timer = 0.55;
                for (int s = -1; s <= 1; s += 2) {
                    for (int p = 0; p < MAX_PROJECTILES; p++) {
                        if (!g_projectiles[p].active) {
                            double a = e->angle + (double)s * 0.08;
                            g_projectiles[p] = (Projectile){
                                true, 0, e->x, e->y, cos(a) * 640.0, sin(a) * 640.0,
                                4.5, 13.0, 1.8, false, false, 0, e->color, -1
                            };
                            break;
                        }
                    }
                }
            }
        } else if (e->kind == 2 || e->kind == 4) {
            double orb = elapsed_total * 0.65 + (double)i;
            double rad_orb = (e->kind == 4) ? 260.0 : 295.0;
            double tx = ((e->kind == 4) ? HALF_SECTOR + 650.0 : g_px) + cos(orb) * rad_orb;
            double ty = ((e->kind == 4) ? HALF_SECTOR : g_py) + sin(orb) * rad_orb;
            e->x += (tx - e->x) * 1.45 * spd_mult * dt;
            e->y += (ty - e->y) * 1.45 * spd_mult * dt;
            e->ai_timer -= dt * spd_mult;
            if (e->ai_timer <= 0.0) {
                e->ai_timer = (e->kind == 4) ? 0.65 : ((e->hp > e->max_hp * 0.5) ? 1.15 : 0.78);
                int shots = (e->kind == 4) ? 14 : ((e->hp > e->max_hp * 0.5) ? 7 : 11);
                double arc = (e->kind == 4) ? TAU : 1.1;
                double base_a = (e->kind == 4) ? e->rz : (e->angle - 0.55);
                for (int s = 0; s < shots; s++) {
                    for (int p = 0; p < MAX_PROJECTILES; p++) {
                        if (!g_projectiles[p].active) {
                            double a = base_a + (arc * (double)s / (double)shots);
                            g_projectiles[p] = (Projectile){
                                true, 0, e->x, e->y, cos(a) * 355.0, sin(a) * 355.0,
                                6.0, 15.0, 2.6, false, false, 0, e->color, -1
                            };
                            break;
                        }
                    }
                }
            }
        }

        if (g_invuln <= 0.0 && g_shield_active <= 0.0 && dist < e->radius + 13.0) {
            damage_player(18.0);
            g_pvx = -nx * 440.0;
            g_pvy = -ny * 440.0;
        }
    }

    int desired_bgm = (close_hostiles > 0 || sec->is_boss_sector) ? 2 : 1;
    g_bgm_timer -= dt;
    if (desired_bgm != g_bgm_mode || g_bgm_timer <= 0.0) {
        g_bgm_mode = desired_bgm;
        g_bgm_timer = (desired_bgm == 2) ? 2.0 : 4.0;
        BYTE* track = (desired_bgm == 2) ? g_snd_bgm_battle : g_snd_bgm_explore;
        if (track) PlaySoundA((LPCSTR)track, NULL, SND_MEMORY | SND_ASYNC | SND_NOSTOP);
    }

    g_spawn_timer += dt;
    if (!sec->is_boss_sector && (active_enemies < 5 || g_spawn_timer >= 9.0)) {
        g_spawn_timer = 0.0;
        spawn_patrol(4 + (g_level > 6 ? 6 : g_level));
    }

    for (int i = 0; i < MAX_PARTICLES; i++) {
        if (!g_particles[i].active) continue;
        g_particles[i].pos.x += g_particles[i].vel.x * dt;
        g_particles[i].pos.y += g_particles[i].vel.y * dt;
        g_particles[i].pos.z += g_particles[i].vel.z * dt;
        g_particles[i].vel.x *= 0.92;
        g_particles[i].vel.y *= 0.92;
        g_particles[i].life -= dt;
        if (g_particles[i].life <= 0.0) g_particles[i].active = false;
    }

    for (int i = 0; i < MAX_SHOCKWAVES; i++) {
        if (!g_shockwaves[i].active) continue;
        g_shockwaves[i].life -= dt;
        double prog = 1.0 - (g_shockwaves[i].life / g_shockwaves[i].max_life);
        g_shockwaves[i].radius = g_shockwaves[i].max_radius * (1.0 - pow(1.0 - prog, 3.0));
        if (g_shockwaves[i].life <= 0.0) g_shockwaves[i].active = false;
    }

    for (int i = 0; i < MAX_TEXTS; i++) {
        if (!g_texts[i].active) continue;
        g_texts[i].y += g_texts[i].vy * dt;
        g_texts[i].life -= dt;
        if (g_texts[i].life <= 0.0) g_texts[i].active = false;
    }
}

// ============================================================================
// TRUE 3D WIREFRAME / SOLID-FACETED MESH RENDERERS
// ============================================================================
static void draw_3d_octahedron(HDC hdc, double wx, double wy, double wz, double r, double rx, double ry, double rz, COLORREF fill, COLORREF glow, COLORREF core, double sx, double sy) {
    Vec3 local[6] = {
        {0, 0, -r * 1.25}, {0, 0, r * 1.25},
        {r, 0, 0}, {-r, 0, 0}, {0, r, 0}, {0, -r, 0}
    };
    POINT p[6];
    for (int i = 0; i < 6; i++) {
        Vec3 rot = rotate_3d(local[i], rx, ry, rz);
        p[i] = project_3d((Vec3){wx + rot.x, wy + rot.y, wz + rot.z}, sx, sy);
    }
    POINT eq[4] = {p[2], p[4], p[3], p[5]};
    draw_3d_poly_bloom(hdc, eq, 4, fill, glow, core);

    HPEN pen = CreatePen(PS_SOLID, 1, core);
    SelectObject(hdc, pen);
    for (int i = 2; i < 6; i++) {
        MoveToEx(hdc, p[0].x, p[0].y, NULL); LineTo(hdc, p[i].x, p[i].y);
        MoveToEx(hdc, p[1].x, p[1].y, NULL); LineTo(hdc, p[i].x, p[i].y);
    }
    DeleteObject(pen);
}

static void draw_3d_cube(HDC hdc, double wx, double wy, double wz, double r, double rx, double ry, double rz, COLORREF col, double sx, double sy) {
    Vec3 local[8] = {
        {-r, -r, -r}, {r, -r, -r}, {r, r, -r}, {-r, r, -r},
        {-r, -r,  r}, {r, -r,  r}, {r, r,  r}, {-r, r,  r}
    };
    POINT p[8];
    for (int i = 0; i < 8; i++) {
        Vec3 rot = rotate_3d(local[i], rx, ry, rz);
        p[i] = project_3d((Vec3){wx + rot.x, wy + rot.y, wz + rot.z}, sx, sy);
    }
    int edges[12][2] = {
        {0,1},{1,2},{2,3},{3,0}, {4,5},{5,6},{6,7},{7,4}, {0,4},{1,5},{2,6},{3,7}
    };
    HPEN pen = CreatePen(PS_SOLID, 1, col);
    SelectObject(hdc, pen);
    for (int e = 0; e < 12; e++) {
        MoveToEx(hdc, p[edges[e][0]].x, p[edges[e][0]].y, NULL);
        LineTo(hdc, p[edges[e][1]].x, p[edges[e][1]].y);
    }
    DeleteObject(pen);
}

static void draw_3d_player_ship(HDC hdc, double wx, double wy, double yaw, double roll, double pitch, double scale, COLORREF fill, COLORREF glow, COLORREF core, double sx, double sy) {
    Vec3 local[6] = {
        { 26.0 * scale,   0.0,          0.0},
        {-16.0 * scale,  20.0 * scale,  2.0 * scale},
        {-16.0 * scale, -20.0 * scale,  2.0 * scale},
        { -9.0 * scale,   0.0,          0.0},
        { -6.0 * scale,   0.0,        -11.0 * scale},
        { -4.0 * scale,   0.0,          8.0 * scale}
    };
    POINT p[6];
    for (int i = 0; i < 6; i++) {
        Vec3 rot = rotate_3d(local[i], roll, pitch, yaw);
        p[i] = project_3d((Vec3){wx + rot.x, wy + rot.y, rot.z}, sx, sy);
    }
    POINT wing_poly[4] = {p[0], p[1], p[3], p[2]};
    draw_3d_poly_bloom(hdc, wing_poly, 4, fill, glow, core);

    HPEN cpen = CreatePen(PS_SOLID, 1, RGB(255, 255, 255));
    SelectObject(hdc, cpen);
    MoveToEx(hdc, p[0].x, p[0].y, NULL); LineTo(hdc, p[4].x, p[4].y); LineTo(hdc, p[3].x, p[3].y);
    MoveToEx(hdc, p[1].x, p[1].y, NULL); LineTo(hdc, p[4].x, p[4].y); LineTo(hdc, p[2].x, p[2].y);
    DeleteObject(cpen);
}

static void draw_2d_arrow(HDC hdc, double cx, double cy, double angle, double r, COLORREF fill, COLORREF edge) {
    POINT pts[4] = {
        {(LONG)(cx + cos(angle) * r * 1.5), (LONG)(cy + sin(angle) * r * 1.5)},
        {(LONG)(cx + cos(angle + 2.4) * r * 1.2), (LONG)(cy + sin(angle + 2.4) * r * 1.2)},
        {(LONG)(cx + cos(angle + M_PI) * r * 0.5), (LONG)(cy + sin(angle + M_PI) * r * 0.5)},
        {(LONG)(cx + cos(angle - 2.4) * r * 1.2), (LONG)(cy + sin(angle - 2.4) * r * 1.2)}
    };
    HPEN pen = CreatePen(PS_SOLID, 1, edge);
    HBRUSH br = CreateSolidBrush(fill);
    SelectObject(hdc, pen);
    SelectObject(hdc, br);
    Polygon(hdc, pts, 4);
    DeleteObject(pen);
    DeleteObject(br);
}

// ============================================================================
// MAIN FRAME RENDERER
// ============================================================================
static void render_frame(HDC target_dc, double elapsed_total) {
    HDC hdc = g_mem_dc;
    double sx = (g_shake > 0.2) ? rand_range(-g_shake, g_shake) : 0.0;
    double sy = (g_shake > 0.2) ? rand_range(-g_shake, g_shake) : 0.0;
    const SectorTheme* sec = &SECTORS[g_sector_idx];

    RECT full = {0, 0, WIDTH, HEIGHT};
    HBRUSH bg_br = CreateSolidBrush((g_dmg_flash > 0.05) ? RGB(36, 7, 16) : sec->bg_col);
    FillRect(hdc, &full, bg_br);
    DeleteObject(bg_br);

    // 1. 3D Deep-Space Parallax Starfield
    for (int i = 0; i < MAX_STARS; i++) {
        double scale = FOV / (FOV + g_stars[i].z);
        double px = fmod(g_stars[i].x - g_cam_x * scale * 0.45 + sx * 0.3, (double)WIDTH);
        double py = fmod(g_stars[i].y - g_cam_y * scale * 0.45 + sy * 0.3, (double)HEIGHT);
        if (px < 0.0) px += (double)WIDTH;
        if (py < 0.0) py += (double)HEIGHT;
        SetPixelV(hdc, (int)px, (int)py, g_stars[i].color);
        if (g_stars[i].r > 1.2) {
            SetPixelV(hdc, (int)px + 1, (int)py, g_stars[i].color);
            SetPixelV(hdc, (int)px, (int)py + 1, g_stars[i].color);
        }
    }

    // 2. 3D Perspective Sub-Plane Grid (z = +180)
    HPEN grid_pen = CreatePen(PS_SOLID, 1, sec->grid_col);
    SelectObject(hdc, grid_pen);
    double step_g = 160.0;
    double start_gx = floor((g_cam_x - 1100.0) / step_g) * step_g;
    double end_gx = g_cam_x + 1100.0;
    double start_gy = floor((g_cam_y - 900.0) / step_g) * step_g;
    double end_gy = g_cam_y + 900.0;
    for (double gx = start_gx; gx <= end_gx; gx += step_g) {
        POINT p1 = project_3d((Vec3){gx, start_gy, 180.0}, sx, sy);
        POINT p2 = project_3d((Vec3){gx, end_gy, 180.0}, sx, sy);
        MoveToEx(hdc, p1.x, p1.y, NULL);
        LineTo(hdc, p2.x, p2.y);
    }
    for (double gy = start_gy; gy <= end_gy; gy += step_g) {
        POINT p1 = project_3d((Vec3){start_gx, gy, 180.0}, sx, sy);
        POINT p2 = project_3d((Vec3){end_gx, gy, 180.0}, sx, sy);
        MoveToEx(hdc, p1.x, p1.y, NULL);
        LineTo(hdc, p2.x, p2.y);
    }
    DeleteObject(grid_pen);

    // 3. 3D Warp Gate at Sector Center
    if (g_gate_open) {
        for (int ring = 0; ring < 3; ring++) {
            double r = 72.0 - (double)ring * 18.0;
            double z_off = (double)ring * 35.0;
            draw_3d_cube(hdc, g_gate_x, g_gate_y, z_off, r,
                         g_gate_spin + ring * 0.4, g_gate_spin * 1.3, g_gate_spin * 0.7,
                         (ring == 0) ? sec->accent_col : RGB(255, 255, 255), sx, sy);
        }
    }

    // 4. 3D Landmarks
    int nearest_relic = -1;
    double nearest_relic_dist = 1e18;
    for (int i = 0; i < MAX_LANDMARKS; i++) {
        Landmark* lm = &g_landmarks[i];
        if (lm->kind == 0 && !lm->decrypted) {
            double d = hypot(lm->x - g_px, lm->y - g_py);
            if (d < nearest_relic_dist) {
                nearest_relic_dist = d;
                nearest_relic = i;
            }
        }
        POINT scr = project_3d((Vec3){lm->x, lm->y, lm->z}, sx, sy);
        if (scr.x < -180 || scr.x > WIDTH + 180 || scr.y < -180 || scr.y > HEIGHT + 180) continue;

        if (lm->kind == 0) {
            COLORREF col = lm->decrypted ? RGB(51, 65, 85) : RGB(16, 185, 129);
            draw_3d_cube(hdc, lm->x, lm->y, 0.0, lm->radius * 0.75, lm->rx, lm->ry, lm->rz, col, sx, sy);
            if (!lm->decrypted) {
                draw_3d_octahedron(hdc, lm->x, lm->y, 0.0, lm->radius * 0.42, -lm->rx * 1.5, lm->ry * 1.5, 0.0,
                                   RGB(6, 78, 59), RGB(6, 95, 70), RGB(16, 185, 129), sx, sy);
            }
        } else if (lm->kind == 1) {
            draw_3d_octahedron(hdc, lm->x, lm->y, 20.0, lm->radius * 0.75, 0.3, lm->ry * 0.4, lm->rz * 0.3,
                               RGB(12, 74, 110), RGB(14, 116, 144), RGB(56, 189, 248), sx, sy);
            HPEN dpen = CreatePen(PS_DOT, 1, RGB(56, 189, 248));
            SelectObject(hdc, dpen);
            SelectObject(hdc, GetStockObject(NULL_BRUSH));
            Ellipse(hdc, scr.x - 110, scr.y - 110, scr.x + 110, scr.y + 110);
            DeleteObject(dpen);
        } else {
            draw_3d_cube(hdc, lm->x, lm->y, lm->z, lm->radius, lm->rx * 0.2, lm->ry * 0.2, lm->rz * 0.2, RGB(30, 41, 59), sx, sy);
        }
    }

    if (g_state == STATE_PLAYING && nearest_relic >= 0 && nearest_relic_dist > 440.0) {
        double ang = atan2(g_landmarks[nearest_relic].y - g_py, g_landmarks[nearest_relic].x - g_px);
        draw_2d_arrow(hdc, (double)WIDTH * 0.5 + cos(ang) * 230.0, (double)HEIGHT * 0.5 + sin(ang) * 230.0,
                      ang, 7.0, RGB(6, 78, 59), RGB(16, 185, 129));
    }
    if (g_state == STATE_PLAYING && g_waypoint_active && hypot(g_waypoint_x - g_px, g_waypoint_y - g_py) > 300.0) {
        double ang = atan2(g_waypoint_y - g_py, g_waypoint_x - g_px);
        draw_2d_arrow(hdc, (double)WIDTH * 0.5 + cos(ang) * 255.0, (double)HEIGHT * 0.5 + sin(ang) * 255.0,
                      ang, 8.5, RGB(113, 63, 18), RGB(250, 204, 21));
    }

    // 5. 3D Tumbling Asteroids, Freighter & EMP Warning
    for (int i = 0; i < MAX_ASTEROIDS; i++) {
        Asteroid* ast = &g_asteroids[i];
        if (!ast->active) continue;
        POINT scr = project_3d((Vec3){ast->x, ast->y, 0.0}, sx, sy);
        if (scr.x < -100 || scr.x > WIDTH + 100 || scr.y < -100 || scr.y > HEIGHT + 100) continue;
        draw_3d_octahedron(hdc, ast->x, ast->y, 0.0, ast->radius, ast->rx, ast->ry, ast->rz,
                           RGB(30, 41, 59), RGB(51, 65, 85), RGB(148, 163, 184), sx, sy);
    }

    if (g_escort_active) {
        draw_3d_player_ship(hdc, g_escort_x, g_escort_y, elapsed_total * 0.5, 0.2, 0.0, 1.35,
                            RGB(12, 74, 110), RGB(14, 116, 144), RGB(56, 189, 248), sx, sy);
    }

    if (g_emp_warn > 0.0) {
        POINT scr = project_3d((Vec3){g_emp_x, g_emp_y, 0.0}, sx, sy);
        HPEN epen = CreatePen(PS_DOT, 2, RGB(192, 132, 252));
        SelectObject(hdc, epen);
        SelectObject(hdc, GetStockObject(NULL_BRUSH));
        Ellipse(hdc, scr.x - 145, scr.y - 145, scr.x + 145, scr.y + 145);
        DeleteObject(epen);
    }

    // 6. Magnetic Scrap Shards & Shockwaves
    HBRUSH scr_br = CreateSolidBrush(RGB(250, 204, 21));
    for (int i = 0; i < MAX_SCRAP; i++) {
        if (!g_scrap_items[i].active) continue;
        POINT sp = project_3d((Vec3){g_scrap_items[i].x, g_scrap_items[i].y, 0.0}, sx, sy);
        RECT sr = {sp.x - 3, sp.y - 3, sp.x + 4, sp.y + 4};
        FillRect(hdc, &sr, scr_br);
    }
    DeleteObject(scr_br);

    for (int i = 0; i < MAX_SHOCKWAVES; i++) {
        if (!g_shockwaves[i].active) continue;
        POINT sp = project_3d((Vec3){g_shockwaves[i].x, g_shockwaves[i].y, 0.0}, sx, sy);
        int r = (int)g_shockwaves[i].radius;
        HPEN spen = CreatePen(PS_SOLID, 2, g_shockwaves[i].color);
        SelectObject(hdc, spen);
        SelectObject(hdc, GetStockObject(NULL_BRUSH));
        Ellipse(hdc, sp.x - r, sp.y - r, sp.x + r, sp.y + r);
        DeleteObject(spen);
    }

    // 7. 3D Enemies & Bosses
    Enemy* active_boss = NULL;
    for (int i = 0; i < MAX_ENEMIES; i++) {
        Enemy* e = &g_enemies[i];
        if (!e->active) continue;
        if (e->kind == 2 || e->kind == 4) active_boss = e;

        POINT ep = project_3d((Vec3){e->x, e->y, 0.0}, sx, sy);
        if (ep.x < -160 || ep.x > WIDTH + 160 || ep.y < -160 || ep.y > HEIGHT + 160) continue;

        COLORREF edge = (e->flash_timer > 0.0) ? RGB(255, 255, 255)
                      : ((e->slow_timer > 0.0) ? RGB(125, 211, 252) : e->color);
        COLORREF fill = (e->flash_timer > 0.0) ? RGB(255, 255, 255) : e->dim;

        if (e->kind == 1 && e->charging) {
            HPEN lpen = CreatePen(PS_DOT, 1, RGB(239, 68, 68));
            SelectObject(hdc, lpen);
            MoveToEx(hdc, ep.x, ep.y, NULL);
            LineTo(hdc, (int)((double)ep.x + cos(e->aim_angle) * 950.0), (int)((double)ep.y + sin(e->aim_angle) * 950.0));
            DeleteObject(lpen);
        }

        if (e->kind == 3) {
            draw_3d_player_ship(hdc, e->x, e->y, e->angle, 0.35, 0.0, 1.15, fill, e->dim, edge, sx, sy);
        } else if (e->kind == 2 || e->kind == 4) {
            draw_3d_octahedron(hdc, e->x, e->y, 0.0, e->radius, e->rx * 0.4, e->ry * 0.4, e->rz, fill, e->dim, edge, sx, sy);
            draw_3d_cube(hdc, e->x, e->y, 0.0, e->radius * 0.92, -e->rx, e->ry, -e->rz, edge, sx, sy);
        } else {
            draw_3d_octahedron(hdc, e->x, e->y, 0.0, e->radius, e->rx, e->ry, e->rz, fill, e->dim, edge, sx, sy);
        }
    }

    // 8. 2-Pass Bloom Projectiles & Gravity Mines
    for (int i = 0; i < MAX_PROJECTILES; i++) {
        Projectile* p = &g_projectiles[i];
        if (!p->active) continue;
        POINT pp = project_3d((Vec3){p->x, p->y, 0.0}, sx, sy);
        if (p->kind == 2) {
            draw_3d_octahedron(hdc, p->x, p->y, 0.0, 14.0, elapsed_total * 4.0, elapsed_total * 3.0, 0.0,
                               RGB(59, 7, 100), RGB(88, 28, 135), p->color, sx, sy);
        } else {
            int tx = (int)((double)pp.x - p->vx * 0.025);
            int ty = (int)((double)pp.y - p->vy * 0.025);
            HPEN gpen = CreatePen(PS_SOLID, (int)(p->radius * 2.4), p->color);
            SelectObject(hdc, gpen);
            MoveToEx(hdc, tx, ty, NULL);
            LineTo(hdc, pp.x, pp.y);
            DeleteObject(gpen);

            HPEN cpen = CreatePen(PS_SOLID, 1, RGB(255, 255, 255));
            SelectObject(hdc, cpen);
            MoveToEx(hdc, tx, ty, NULL);
            LineTo(hdc, pp.x, pp.y);
            DeleteObject(cpen);
        }
    }

    // 9. Player Engine Trail, Wingmen & True 3D Spaceship
    const ShipSpec* spec = &SHIPS[g_selected_ship];
    if (g_state != STATE_MENU) {
        HPEN tpen = CreatePen(PS_SOLID, 2, spec->dim);
        SelectObject(hdc, tpen);
        for (int i = 0; i < MAX_TRAILS; i++) {
            if (g_trails[i].life > 0.0) {
                POINT tp = project_3d((Vec3){g_trails[i].x, g_trails[i].y, 0.0}, sx, sy);
                Ellipse(hdc, tp.x - 2, tp.y - 2, tp.x + 2, tp.y + 2);
            }
        }
        DeleteObject(tpen);

        for (int w = 0; w < g_wingmen; w++) {
            double wa = elapsed_total * 2.5 + (double)w * (TAU / (double)g_wingmen);
            draw_3d_player_ship(hdc, g_px + cos(wa) * 46.0, g_py + sin(wa) * 46.0, g_pangle, g_roll, 0.0, 0.45,
                                RGB(6, 78, 59), RGB(6, 95, 70), RGB(16, 185, 129), sx, sy);
        }
    }

    if (g_state != STATE_MENU && (g_invuln <= 0.0 || ((int)(g_invuln * 20.0) % 2 == 0))) {
        POINT pp = project_3d((Vec3){g_px, g_py, 0.0}, sx, sy);

        HPEN gpen = CreatePen(PS_DOT, 1, spec->dim);
        SelectObject(hdc, gpen);
        MoveToEx(hdc, (int)((double)pp.x + cos(g_pangle) * 24.0), (int)((double)pp.y + sin(g_pangle) * 24.0), NULL);
        LineTo(hdc, (int)((double)pp.x + cos(g_pangle) * 150.0), (int)((double)pp.y + sin(g_pangle) * 150.0));
        DeleteObject(gpen);

        if (g_shield_active > 0.0) {
            draw_3d_cube(hdc, g_px, g_py, 0.0, 34.0, elapsed_total * 2.2, elapsed_total * 1.7, 0.0, RGB(0, 245, 255), sx, sy);
        }

        HPEN fpen = CreatePen(PS_SOLID, 5, spec->color);
        SelectObject(hdc, fpen);
        MoveToEx(hdc, (int)((double)pp.x - cos(g_pangle) * 10.0), (int)((double)pp.y - sin(g_pangle) * 10.0), NULL);
        LineTo(hdc, (int)((double)pp.x - cos(g_pangle) * (22.0 + rand_range(0.0, 10.0))),
                    (int)((double)pp.y - sin(g_pangle) * (22.0 + rand_range(0.0, 10.0))));
        DeleteObject(fpen);

        draw_3d_player_ship(hdc, g_px, g_py, g_pangle, g_roll, g_pitch, 1.0, RGB(6, 24, 38), spec->dim, spec->color, sx, sy);

        HPEN rpen = CreatePen(PS_SOLID, 1, spec->color);
        SelectObject(hdc, rpen);
        SelectObject(hdc, GetStockObject(NULL_BRUSH));
        Ellipse(hdc, g_mouse_x - 11, g_mouse_y - 11, g_mouse_x + 11, g_mouse_y + 11);
        MoveToEx(hdc, g_mouse_x - 16, g_mouse_y, NULL); LineTo(hdc, g_mouse_x - 6, g_mouse_y);
        MoveToEx(hdc, g_mouse_x + 6, g_mouse_y, NULL);  LineTo(hdc, g_mouse_x + 16, g_mouse_y);
        MoveToEx(hdc, g_mouse_x, g_mouse_y - 16, NULL); LineTo(hdc, g_mouse_x, g_mouse_y - 6);
        MoveToEx(hdc, g_mouse_x, g_mouse_y + 6, NULL);  LineTo(hdc, g_mouse_x, g_mouse_y + 16);
        DeleteObject(rpen);
    }

    // 10. 3D Particles & Floating Text
    for (int i = 0; i < MAX_PARTICLES; i++) {
        Particle* pt = &g_particles[i];
        if (!pt->active) continue;
        POINT pp = project_3d(pt->pos, sx, sy);
        HPEN ptpen = CreatePen(PS_SOLID, 2, pt->color);
        SelectObject(hdc, ptpen);
        MoveToEx(hdc, (int)((double)pp.x - pt->vel.x * 0.025), (int)((double)pp.y - pt->vel.y * 0.025), NULL);
        LineTo(hdc, pp.x, pp.y);
        DeleteObject(ptpen);
    }

    SetBkMode(hdc, TRANSPARENT);
    SelectObject(hdc, g_font_sm);
    for (int i = 0; i < MAX_TEXTS; i++) {
        if (!g_texts[i].active) continue;
        POINT tp = project_3d((Vec3){g_texts[i].x, g_texts[i].y, 0.0}, sx, sy);
        SetTextColor(hdc, g_texts[i].color);
        TextOutA(hdc, tp.x - 22, tp.y, g_texts[i].text, (int)strlen(g_texts[i].text));
    }

    // 11. Tactical HUD & Radar Minimap
    char buf[196];
    SetTextColor(hdc, RGB(148, 163, 184));
    TextOutA(hdc, 24, 18, "HULL INTEGRITY", 14);
    RECT hp_bg = {24, 36, 254, 48};
    HBRUSH dark_br = CreateSolidBrush(RGB(17, 24, 39));
    FillRect(hdc, &hp_bg, dark_br);
    RECT hp_fg = {24, 36, 24 + (LONG)(230.0 * (g_hp / g_max_hp)), 48};
    HBRUSH hp_br = CreateSolidBrush(g_hp > 35.0 ? spec->color : RGB(255, 42, 95));
    FillRect(hdc, &hp_fg, hp_br);
    DeleteObject(hp_br);

    snprintf(buf, sizeof(buf), "PILOT LVL %02d  (%d/%d XP)", g_level, g_xp, g_xp_next);
    SetTextColor(hdc, RGB(16, 185, 129));
    TextOutA(hdc, 24, 54, buf, (int)strlen(buf));
    RECT xp_bg = {24, 72, 254, 80};
    FillRect(hdc, &xp_bg, dark_br);
    RECT xp_fg = {24, 72, 24 + (LONG)(230.0 * ((double)g_xp / (double)g_xp_next)), 80};
    HBRUSH xp_br = CreateSolidBrush(RGB(16, 185, 129));
    FillRect(hdc, &xp_fg, xp_br);
    DeleteObject(xp_br);
    DeleteObject(dark_br);

    if (sec->is_boss_sector) {
        snprintf(buf, sizeof(buf), "SP: %d [F]  |  SCRAP: %d  |  FINAL CITADEL ASSAULT", g_sp, g_scrap);
    } else {
        snprintf(buf, sizeof(buf), "SP: %d [F]  |  SCRAP: %d  |  BEACONS: %d/%d (%s)",
                 g_sp, g_scrap, g_sector_relics, sec->relics_needed, g_gate_open ? "WARP GATE OPEN" : "SEALED");
    }
    SetTextColor(hdc, g_sp > 0 ? RGB(250, 204, 21) : RGB(148, 163, 184));
    TextOutA(hdc, 24, 88, buf, (int)strlen(buf));

    int hud_y = 108;
    if (g_combo > 1) {
        snprintf(buf, sizeof(buf), "COMBO CHAIN: %dx MULTIPLIER", g_combo);
        SetTextColor(hdc, RGB(250, 204, 21));
        TextOutA(hdc, 24, hud_y, buf, (int)strlen(buf));
        hud_y += 20;
    }
    if (g_escort_active) {
        snprintf(buf, sizeof(buf), "FREIGHTER ESCORT: %.1fs REMAINING (HP: %d)", g_escort_timer, (int)g_escort_hp);
        SetTextColor(hdc, RGB(56, 189, 248));
        TextOutA(hdc, 24, hud_y, buf, (int)strlen(buf));
    }
    if (g_docked_station >= 0 && g_state == STATE_PLAYING) {
        SetTextColor(hdc, RGB(56, 189, 248));
        TextOutA(hdc, WIDTH / 2 - 175, HEIGHT - 76, "ORBITAL STATION IN RANGE: PRESS [B] TO TRADE", 44);
    }

    snprintf(
        buf, sizeof(buf),
        "[SPACE] DASH: %.1fs | [Q] SHIELD: %.1fs | [R] MISSILES: %.1fs | [C] MINE: %.1fs | [E] NOVA: %d%% | [M] STAR MAP",
        g_dash_cd, g_shield_cd, g_missile_cd, g_mine_cd, (int)g_overdrive
    );
    SetTextColor(hdc, spec->color);
    TextOutA(hdc, 24, HEIGHT - 34, buf, (int)strlen(buf));

    snprintf(buf, sizeof(buf), "KINREI // %s  |  SCORE: %07d  |  FPS: %d", sec->name, g_score, g_fps);
    SetTextColor(hdc, RGB(248, 250, 252));
    TextOutA(hdc, WIDTH / 2 - 285, 18, buf, (int)strlen(buf));

    if (active_boss != NULL) {
        RECT bbg = {WIDTH / 2 - 200, 46, WIDTH / 2 + 200, 56};
        HBRUSH bdark = CreateSolidBrush(RGB(17, 24, 39));
        FillRect(hdc, &bbg, bdark);
        DeleteObject(bdark);
        RECT bfg = {WIDTH / 2 - 200, 46, WIDTH / 2 - 200 + (LONG)(400.0 * (active_boss->hp / active_boss->max_hp)), 56};
        HBRUSH bpurp = CreateSolidBrush(active_boss->color);
        FillRect(hdc, &bfg, bpurp);
        DeleteObject(bpurp);
    }

    // Radar Minimap
    int rx1 = WIDTH - 156, ry1 = 22, rx2 = WIDTH - 22, ry2 = 156;
    int rcx = (rx1 + rx2) / 2, rcy = (ry1 + ry2) / 2;
    RECT rbox = {rx1, ry1, rx2, ry2};
    HBRUSH rbg = CreateSolidBrush(RGB(6, 10, 18));
    FillRect(hdc, &rbox, rbg);
    DeleteObject(rbg);
    HPEN rpen = CreatePen(PS_SOLID, 1, RGB(30, 41, 59));
    SelectObject(hdc, rpen);
    SelectObject(hdc, GetStockObject(NULL_BRUSH));
    Rectangle(hdc, rx1, ry1, rx2, ry2);
    DeleteObject(rpen);

    for (int i = 0; i < MAX_LANDMARKS; i++) {
        if ((g_landmarks[i].kind == 0 && !g_landmarks[i].decrypted) || g_landmarks[i].kind == 1) {
            double dx = (g_landmarks[i].x - g_px) / 2000.0;
            double dy = (g_landmarks[i].y - g_py) / 2000.0;
            if (fabs(dx) <= 1.0 && fabs(dy) <= 1.0) {
                RECT b = {rcx + (LONG)(dx * 62.0) - 2, rcy + (LONG)(dy * 62.0) - 2, rcx + (LONG)(dx * 62.0) + 3, rcy + (LONG)(dy * 62.0) + 3};
                HBRUSH eb = CreateSolidBrush(g_landmarks[i].kind == 0 ? RGB(16, 185, 129) : RGB(56, 189, 248));
                FillRect(hdc, &b, eb);
                DeleteObject(eb);
            }
        }
    }
    for (int i = 0; i < MAX_ENEMIES; i++) {
        if (!g_enemies[i].active) continue;
        double dx = (g_enemies[i].x - g_px) / 2000.0;
        double dy = (g_enemies[i].y - g_py) / 2000.0;
        if (fabs(dx) <= 1.0 && fabs(dy) <= 1.0) {
            RECT b = {rcx + (LONG)(dx * 62.0) - 2, rcy + (LONG)(dy * 62.0) - 2, rcx + (LONG)(dx * 62.0) + 3, rcy + (LONG)(dy * 62.0) + 3};
            HBRUSH eb = CreateSolidBrush(g_enemies[i].color);
            FillRect(hdc, &b, eb);
            DeleteObject(eb);
        }
    }
    RECT pb = {rcx - 2, rcy - 2, rcx + 3, rcy + 3};
    HBRUSH wb = CreateSolidBrush(RGB(255, 255, 255));
    FillRect(hdc, &pb, wb);
    DeleteObject(wb);

    if (g_banner_timer > 0.0 && g_state == STATE_PLAYING) {
        RECT cbox = {210, HEIGHT - 135, WIDTH - 210, HEIGHT - 72};
        HBRUSH cbg = CreateSolidBrush(RGB(7, 11, 20));
        FillRect(hdc, &cbox, cbg);
        DeleteObject(cbg);
        SetTextColor(hdc, sec->accent_col);
        TextOutA(hdc, 224, HEIGHT - 126, sec->name, (int)strlen(sec->name));
        SetTextColor(hdc, RGB(226, 232, 240));
        TextOutA(hdc, 224, HEIGHT - 104, sec->subtitle, (int)strlen(sec->subtitle));
    }

    // 12. Modal Overlays
    if (g_state == STATE_WARPING) {
        for (int k = 0; k < 40; k++) {
            double a = (double)k * (TAU / 40.0) + elapsed_total * 2.0;
            HPEN wpen = CreatePen(PS_SOLID, 2, sec->accent_col);
            SelectObject(hdc, wpen);
            MoveToEx(hdc, WIDTH / 2 + (int)(cos(a) * 40.0), HEIGHT / 2 + (int)(sin(a) * 40.0), NULL);
            LineTo(hdc, WIDTH / 2 + (int)(cos(a) * 650.0), HEIGHT / 2 + (int)(sin(a) * 650.0));
            DeleteObject(wpen);
        }
        SelectObject(hdc, g_font_lg);
        SetTextColor(hdc, RGB(255, 255, 255));
        TextOutA(hdc, WIDTH / 2 - 190, HEIGHT / 2 - 15, "HYPERDRIVE JUMP IN PROGRESS...", 30);
    } else if (g_state == STATE_MENU) {
        RECT mbox = {70, 70, WIDTH - 70, HEIGHT - 70};
        HBRUSH mbg = CreateSolidBrush(RGB(5, 8, 17));
        FillRect(hdc, &mbox, mbg);
        DeleteObject(mbg);

        SelectObject(hdc, g_font_sm);
        SetTextColor(hdc, RGB(148, 163, 184));
        TextOutA(hdc, WIDTH / 2 - 115, 86, "KINREI INTERACTIVE PRESENTS", 27);

        SelectObject(hdc, g_font_lg);
        SetTextColor(hdc, RGB(255, 255, 255));
        TextOutA(hdc, WIDTH / 2 - 205, 112, "AETHER ODYSSEY 3D // C ENGINE", 29);

        SelectObject(hdc, g_font_md);
        SetTextColor(hdc, RGB(0, 245, 255));
        TextOutA(hdc, WIDTH / 2 - 245, 160, "CLICK OR PRESS [1 - 3] TO SELECT SHIP, THEN [SPACE]", 51);

        for (int i = 0; i < 3; i++) {
            int cx = WIDTH / 2 + (i - 1) * 320;
            bool sel = (i == g_selected_ship);
            RECT card = {cx - 145, 230, cx + 145, 470};
            HBRUSH cbr = CreateSolidBrush(sel ? RGB(10, 18, 34) : RGB(7, 11, 20));
            FillRect(hdc, &card, cbr);
            DeleteObject(cbr);

            HPEN cpen = CreatePen(PS_SOLID, sel ? 2 : 1, sel ? SHIPS[i].color : RGB(30, 41, 59));
            SelectObject(hdc, cpen);
            SelectObject(hdc, GetStockObject(NULL_BRUSH));
            Rectangle(hdc, card.left, card.top, card.right, card.bottom);
            DeleteObject(cpen);

            double prev_cam_x = g_cam_x, prev_cam_y = g_cam_y;
            g_cam_x = (double)cx;
            g_cam_y = 330.0;
            draw_3d_player_ship(hdc, (double)cx, 330.0, -M_PI * 0.5, sin(elapsed_total * 2.2 + i) * 0.55, 0.25, 1.35,
                                SHIPS[i].dim, SHIPS[i].dim, SHIPS[i].color, 0.0, 0.0);
            g_cam_x = prev_cam_x;
            g_cam_y = prev_cam_y;

            SelectObject(hdc, g_font_md);
            SetTextColor(hdc, SHIPS[i].color);
            snprintf(buf, sizeof(buf), "[%d] %s", i + 1, SHIPS[i].name);
            TextOutA(hdc, cx - 125, 248, buf, (int)strlen(buf));

            SelectObject(hdc, g_font_sm);
            SetTextColor(hdc, RGB(148, 163, 184));
            TextOutA(hdc, cx - 125, 275, SHIPS[i].role, (int)strlen(SHIPS[i].role));
            SetTextColor(hdc, RGB(203, 213, 225));
            TextOutA(hdc, cx - 130, 395, SHIPS[i].desc, (int)strlen(SHIPS[i].desc));
        }

        SelectObject(hdc, g_font_sm);
        SetTextColor(hdc, RGB(148, 163, 184));
        TextOutA(hdc, WIDTH / 2 - 380, 535, "[WASD] Thrust | [MOUSE] Steer & Fire | [SPACE] Dash | [Q] Shield | [R] Missiles | [C] Mine | [E] Nova | [M] Map | [B] Station", 124);
    } else if (g_state == STATE_SKILL_TREE) {
        RECT sbox = {120, 95, WIDTH - 120, HEIGHT - 95};
        HBRUSH sbg = CreateSolidBrush(RGB(5, 8, 17));
        FillRect(hdc, &sbox, sbg);
        DeleteObject(sbg);

        SelectObject(hdc, g_font_lg);
        SetTextColor(hdc, RGB(255, 255, 255));
        TextOutA(hdc, WIDTH / 2 - 195, 120, "6-BRANCH SKILL MATRIX [1 - 6]", 29);

        SelectObject(hdc, g_font_md);
        snprintf(buf, sizeof(buf), "AVAILABLE SKILL POINTS: %d   (Click Row or Press [1-6], [F] to Resume)", g_sp);
        SetTextColor(hdc, RGB(250, 204, 21));
        TextOutA(hdc, WIDTH / 2 - 285, 165, buf, (int)strlen(buf));

        const char* names[6] = {
            "[1] WEAPON OVERCLOCK (+18% DMG & Fire Rate)",
            "[2] ION THRUSTERS (+12% Thrust & Turn Speed)",
            "[3] NANITE HULL (+30 Max HP & Passive Regen)",
            "[4] AEGIS REFLECTOR [Q] (+0.45s Shield Duration)",
            "[5] SWARM SALVO [R] (+2 Homing Missiles)",
            "[6] SINGULARITY NOVA [E] (+25% Overdrive Gain)"
        };
        for (int i = 0; i < 6; i++) {
            int y = 225 + i * 56;
            snprintf(buf, sizeof(buf), "%s  -->  RANK %d / 6", names[i], g_skills[i]);
            SetTextColor(hdc, g_sp > 0 && g_skills[i] < 6 ? RGB(16, 185, 129) : RGB(226, 232, 240));
            TextOutA(hdc, 180, y, buf, (int)strlen(buf));
        }
    } else if (g_state == STATE_MAP) {
        int mx1 = WIDTH / 2 - 270, my1 = 115, mx2 = WIDTH / 2 + 270, my2 = 655;
        RECT mbox = {mx1 - 35, 70, mx2 + 35, HEIGHT - 65};
        HBRUSH mbg = CreateSolidBrush(RGB(5, 8, 17));
        FillRect(hdc, &mbox, mbg);
        DeleteObject(mbg);

        SelectObject(hdc, g_font_lg);
        SetTextColor(hdc, RGB(255, 255, 255));
        TextOutA(hdc, WIDTH / 2 - 190, 82, "SECTOR TACTICAL STAR CHART [M]", 30);

        HPEN bpen = CreatePen(PS_SOLID, 1, RGB(51, 65, 85));
        SelectObject(hdc, bpen);
        SelectObject(hdc, GetStockObject(NULL_BRUSH));
        Rectangle(hdc, mx1, my1, mx2, my2);
        DeleteObject(bpen);

        for (int i = 0; i < MAX_LANDMARKS; i++) {
            if (g_landmarks[i].kind == 2) continue;
            int lx = mx1 + (int)((g_landmarks[i].x / SECTOR_SIZE) * 540.0);
            int ly = my1 + (int)((g_landmarks[i].y / SECTOR_SIZE) * 540.0);
            COLORREF col = (g_landmarks[i].kind == 0)
                ? (g_landmarks[i].decrypted ? RGB(71, 85, 105) : RGB(16, 185, 129))
                : RGB(56, 189, 248);
            RECT dot = {lx - 4, ly - 4, lx + 5, ly + 5};
            HBRUSH dbr = CreateSolidBrush(col);
            FillRect(hdc, &dot, dbr);
            DeleteObject(dbr);
        }

        if (g_gate_open) {
            int gx = mx1 + (int)((g_gate_x / SECTOR_SIZE) * 540.0);
            int gy = my1 + (int)((g_gate_y / SECTOR_SIZE) * 540.0);
            RECT gdot = {gx - 6, gy - 6, gx + 7, gy + 7};
            HBRUSH gbr = CreateSolidBrush(RGB(0, 245, 255));
            FillRect(hdc, &gdot, gbr);
            DeleteObject(gbr);
        }

        if (g_waypoint_active) {
            int wx = mx1 + (int)((g_waypoint_x / SECTOR_SIZE) * 540.0);
            int wy = my1 + (int)((g_waypoint_y / SECTOR_SIZE) * 540.0);
            RECT wdot = {wx - 5, wy - 5, wx + 6, wy + 6};
            HBRUSH wbr = CreateSolidBrush(RGB(250, 204, 21));
            FillRect(hdc, &wdot, wbr);
            DeleteObject(wbr);
        }

        int px = mx1 + (int)((g_px / SECTOR_SIZE) * 540.0);
        int py = my1 + (int)((g_py / SECTOR_SIZE) * 540.0);
        RECT pdot = {px - 4, py - 4, px + 5, py + 5};
        HBRUSH pbr = CreateSolidBrush(RGB(255, 255, 255));
        FillRect(hdc, &pdot, pbr);
        DeleteObject(pbr);

        SelectObject(hdc, g_font_sm);
        SetTextColor(hdc, RGB(226, 232, 240));
        TextOutA(hdc, WIDTH / 2 - 260, HEIGHT - 90, "CLICK ANYWHERE ON CHART TO SET WAYPOINT  |  GREEN=RELIC  BLUE=STATION  CYAN=WARP GATE", 85);
    } else if (g_state == STATE_SHOP) {
        RECT sbox = {150, 140, WIDTH - 150, HEIGHT - 140};
        HBRUSH sbg = CreateSolidBrush(RGB(5, 8, 17));
        FillRect(hdc, &sbox, sbg);
        DeleteObject(sbg);

        SelectObject(hdc, g_font_lg);
        SetTextColor(hdc, RGB(56, 189, 248));
        TextOutA(hdc, WIDTH / 2 - 190, 165, "ORBITAL STATION SUPPLY DEPOT", 28);

        SelectObject(hdc, g_font_md);
        snprintf(buf, sizeof(buf), "AVAILABLE SCRAP: %d   (Click Option or Press [1-3], [B/ESC] to Undock)", g_scrap);
        SetTextColor(hdc, RGB(250, 204, 21));
        TextOutA(hdc, WIDTH / 2 - 275, 210, buf, (int)strlen(buf));

        const char* items[3] = {
            "[1] NANITE HULL PATCH (Restore +60% Max Hull)  -->  30 SCRAP",
            "[2] OVERCHARGE CAPACITOR (25s Unlimited Rapid Fire)  -->  50 SCRAP",
            "[3] AUTONOMOUS WINGMAN DRONE (Max 3 Orbiting Gunships)  -->  80 SCRAP"
        };
        for (int i = 0; i < 3; i++) {
            int y = 285 + i * 68;
            SetTextColor(hdc, RGB(226, 232, 240));
            TextOutA(hdc, 210, y, items[i], (int)strlen(items[i]));
        }
    } else if (g_state == STATE_MOD_PICK) {
        RECT mbox = {130, 140, WIDTH - 130, HEIGHT - 140};
        HBRUSH mbg = CreateSolidBrush(RGB(5, 8, 17));
        FillRect(hdc, &mbox, mbg);
        DeleteObject(mbg);

        SelectObject(hdc, g_font_lg);
        SetTextColor(hdc, RGB(16, 185, 129));
        TextOutA(hdc, WIDTH / 2 - 210, 165, "RELIC DECRYPTED // INSTALL MOD CHIP", 35);

        SelectObject(hdc, g_font_md);
        SetTextColor(hdc, RGB(250, 204, 21));
        TextOutA(hdc, WIDTH / 2 - 215, 210, "CLICK A WEAPON MOD CHIP OR PRESS [1 - 3]", 40);

        for (int i = 0; i < 3; i++) {
            int y = 275 + i * 75;
            snprintf(buf, sizeof(buf), "[%d] %s (LVL %d) - %s", i + 1, MOD_NAMES[i], g_mods[i], MOD_DESCS[i]);
            SetTextColor(hdc, RGB(226, 232, 240));
            TextOutA(hdc, 165, y, buf, (int)strlen(buf));
        }
    } else if (g_state == STATE_PAUSED) {
        SelectObject(hdc, g_font_lg);
        SetTextColor(hdc, RGB(0, 245, 255));
        TextOutA(hdc, WIDTH / 2 - 170, HEIGHT / 2 - 20, "SYSTEM PAUSED [PRESS P]", 23);
    } else if (g_state == STATE_GAMEOVER) {
        SelectObject(hdc, g_font_lg);
        SetTextColor(hdc, RGB(255, 42, 95));
        TextOutA(hdc, WIDTH / 2 - 230, HEIGHT / 2 - 36, "SIGNAL LOST // PRESS [R] TO REDEPLOY", 35);
        SelectObject(hdc, g_font_md);
        snprintf(buf, sizeof(buf), "FINAL SCORE: %07d  |  HOSTILES ELIMINATED: %d  |  HIGH SCORE: %07d", g_score, g_kills, g_high_score);
        SetTextColor(hdc, RGB(226, 232, 240));
        TextOutA(hdc, WIDTH / 2 - 300, HEIGHT / 2 + 12, buf, (int)strlen(buf));
    } else if (g_state == STATE_VICTORY) {
        SelectObject(hdc, g_font_lg);
        SetTextColor(hdc, RGB(16, 185, 129));
        TextOutA(hdc, WIDTH / 2 - 255, HEIGHT / 2 - 36, "CITADEL LIBERATED! PRESS [R] FOR NEW RUN", 40);
        SelectObject(hdc, g_font_md);
        snprintf(buf, sizeof(buf), "VICTORY SCORE: %07d  |  TOTAL RELICS: %d  |  HIGH SCORE: %07d", g_score, g_total_relics, g_high_score);
        SetTextColor(hdc, RGB(250, 204, 21));
        TextOutA(hdc, WIDTH / 2 - 285, HEIGHT / 2 + 12, buf, (int)strlen(buf));
    }

    BitBlt(target_dc, 0, 0, WIDTH, HEIGHT, hdc, 0, 0, SRCCOPY);
}

// ============================================================================
// WIN32 WINDOW PROCEDURE & HIGH-PRECISION LOOP
// ============================================================================
static void upgrade_skill(int idx) {
    if (idx >= 0 && idx < 6 && g_sp > 0 && g_skills[idx] < 6) {
        g_sp--;
        g_skills[idx]++;
        if (idx == 2) {
            g_max_hp += 30.0;
            g_hp = fmin(g_max_hp, g_hp + 50.0);
        }
    }
}

static void buy_station_item(int idx) {
    if (idx == 0 && g_scrap >= 30 && g_hp < g_max_hp) {
        g_scrap -= 30;
        g_hp = fmin(g_max_hp, g_hp + g_max_hp * 0.60);
        add_text(g_px, g_py - 30.0, "HULL REPAIRED (+60%)", RGB(16, 185, 129), 1.0);
    } else if (idx == 1 && g_scrap >= 50) {
        g_scrap -= 50;
        g_overcharge_timer = 25.0;
        add_text(g_px, g_py - 30.0, "OVERCHARGE CAPACITOR ACTIVE (25s)!", RGB(250, 204, 21), 1.2);
    } else if (idx == 2 && g_scrap >= 80 && g_wingmen < 3) {
        g_scrap -= 80;
        g_wingmen++;
        add_text(g_px, g_py - 30.0, "WINGMAN DRONE DEPLOYED!", RGB(56, 189, 248), 1.2);
    }
}

static void pick_mod_chip(int idx) {
    if (idx >= 0 && idx < 3) {
        g_mods[idx]++;
        g_state = STATE_PLAYING;
        set_cursor_visible(false);
        add_text(g_px, g_py - 36.0, MOD_NAMES[idx], RGB(16, 185, 129), 1.2);
    }
}

static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
        case WM_MOUSEMOVE:
            g_mouse_x = (short)LOWORD(lp);
            g_mouse_y = (short)HIWORD(lp);
            return 0;
        case WM_LBUTTONDOWN:
            if (g_state == STATE_MENU) {
                for (int i = 0; i < 3; i++) {
                    int cx = WIDTH / 2 + (i - 1) * 320;
                    if (g_mouse_x >= cx - 145 && g_mouse_x <= cx + 145 && g_mouse_y >= 230 && g_mouse_y <= 470) {
                        if (g_selected_ship == i) {
                            g_state = STATE_PLAYING;
                            set_cursor_visible(false);
                            load_sector(0, true);
                        } else {
                            g_selected_ship = i;
                        }
                    }
                }
            } else if (g_state == STATE_SKILL_TREE) {
                for (int i = 0; i < 6; i++) {
                    int y = 225 + i * 56;
                    if (g_mouse_y >= y - 10 && g_mouse_y <= y + 32 && g_mouse_x >= 160 && g_mouse_x <= WIDTH - 160) {
                        upgrade_skill(i);
                    }
                }
            } else if (g_state == STATE_MAP) {
                int mx1 = WIDTH / 2 - 270, my1 = 115, mx2 = WIDTH / 2 + 270, my2 = 655;
                if (g_mouse_x >= mx1 && g_mouse_x <= mx2 && g_mouse_y >= my1 && g_mouse_y <= my2) {
                    g_waypoint_active = true;
                    g_waypoint_x = ((double)(g_mouse_x - mx1) / 540.0) * SECTOR_SIZE;
                    g_waypoint_y = ((double)(g_mouse_y - my1) / 540.0) * SECTOR_SIZE;
                }
            } else if (g_state == STATE_SHOP) {
                for (int i = 0; i < 3; i++) {
                    int y = 285 + i * 68;
                    if (g_mouse_y >= y - 12 && g_mouse_y <= y + 36) buy_station_item(i);
                }
            } else if (g_state == STATE_MOD_PICK) {
                for (int i = 0; i < 3; i++) {
                    int y = 275 + i * 75;
                    if (g_mouse_y >= y - 12 && g_mouse_y <= y + 40) pick_mod_chip(i);
                }
            } else {
                g_mouse_down = true;
            }
            return 0;
        case WM_LBUTTONUP:
            g_mouse_down = false;
            return 0;
        case WM_RBUTTONDOWN:
            if (g_state == STATE_PLAYING) trigger_overdrive();
            return 0;
        case WM_MBUTTONDOWN:
            if (g_state == STATE_PLAYING) trigger_gravity_mine();
            return 0;
        case WM_KEYDOWN: {
            UINT k = (UINT)wp;
            if (k < 256) g_keys[k] = true;

            if (g_state == STATE_MENU) {
                if (k == '1' || k == '2' || k == '3') g_selected_ship = (int)(k - '1');
                else if (k == VK_SPACE || k == VK_RETURN) {
                    g_state = STATE_PLAYING;
                    set_cursor_visible(false);
                    load_sector(0, true);
                }
            } else if (g_state == STATE_PLAYING) {
                if (k == VK_SPACE) trigger_dash();
                else if (k == 'Q') trigger_shield();
                else if (k == 'R') trigger_missiles();
                else if (k == 'C') trigger_gravity_mine();
                else if (k == 'E') trigger_overdrive();
                else if (k == VK_TAB) g_banner_timer = 0.0;
                else if (k == 'F') {
                    g_state = STATE_SKILL_TREE;
                    g_mouse_down = false;
                    set_cursor_visible(true);
                } else if (k == 'M') {
                    g_state = STATE_MAP;
                    g_mouse_down = false;
                    set_cursor_visible(true);
                } else if (k == 'B' && g_docked_station >= 0) {
                    g_state = STATE_SHOP;
                    g_mouse_down = false;
                    set_cursor_visible(true);
                } else if (k == 'P') {
                    g_state = STATE_PAUSED;
                    set_cursor_visible(true);
                }
            } else if (g_state == STATE_SKILL_TREE) {
                if (k >= '1' && k <= '6') upgrade_skill((int)(k - '1'));
                else if (k == 'F' || k == VK_ESCAPE || k == VK_SPACE) {
                    g_state = STATE_PLAYING;
                    set_cursor_visible(false);
                }
            } else if (g_state == STATE_MAP) {
                if (k == 'M' || k == VK_ESCAPE || k == VK_SPACE) {
                    g_state = STATE_PLAYING;
                    set_cursor_visible(false);
                }
            } else if (g_state == STATE_SHOP) {
                if (k >= '1' && k <= '3') buy_station_item((int)(k - '1'));
                else if (k == 'B' || k == VK_ESCAPE || k == VK_SPACE) {
                    g_state = STATE_PLAYING;
                    set_cursor_visible(false);
                }
            } else if (g_state == STATE_MOD_PICK) {
                if (k >= '1' && k <= '3') pick_mod_chip((int)(k - '1'));
            } else if (g_state == STATE_PAUSED && k == 'P') {
                g_state = STATE_PLAYING;
                set_cursor_visible(false);
            } else if ((g_state == STATE_GAMEOVER || g_state == STATE_VICTORY) && k == 'R') {
                g_state = STATE_PLAYING;
                set_cursor_visible(false);
                load_sector(0, true);
            }
            return 0;
        }
        case WM_KEYUP:
            if (wp < 256) g_keys[wp] = false;
            return 0;
        case WM_DESTROY:
            PlaySoundA(NULL, NULL, 0);
            set_cursor_visible(true);
            if (g_snd_laser) free(g_snd_laser);
            if (g_snd_boom) free(g_snd_boom);
            if (g_snd_warp) free(g_snd_warp);
            if (g_snd_bgm_explore) free(g_snd_bgm_explore);
            if (g_snd_bgm_battle) free(g_snd_bgm_battle);
            if (g_font_lg) DeleteObject(g_font_lg);
            if (g_font_md) DeleteObject(g_font_md);
            if (g_font_sm) DeleteObject(g_font_sm);
            if (g_mem_bmp) DeleteObject(g_mem_bmp);
            if (g_mem_dc) DeleteDC(g_mem_dc);
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProcA(hwnd, msg, wp, lp);
}

int WINAPI WinMain(HINSTANCE hInst, HINSTANCE hPrev, LPSTR cmd, int show) {
    (void)hPrev; (void)cmd;
    srand((unsigned int)GetTickCount());
    init_audio();

    WNDCLASSA wc = {0};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInst;
    wc.lpszClassName = "AetherOdysseyKinrei";
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    RegisterClassA(&wc);

    RECT wr = {0, 0, WIDTH, HEIGHT};
    AdjustWindowRect(&wr, WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX, FALSE);

    HWND hwnd = CreateWindowA(
        "AetherOdysseyKinrei", "KINREI // AETHER ODYSSEY 3D",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT, wr.right - wr.left, wr.bottom - wr.top,
        NULL, NULL, hInst, NULL
    );

    HDC wnd_dc = GetDC(hwnd);
    g_mem_dc = CreateCompatibleDC(wnd_dc);
    g_mem_bmp = CreateCompatibleBitmap(wnd_dc, WIDTH, HEIGHT);
    SelectObject(g_mem_dc, g_mem_bmp);

    g_font_lg = CreateFontA(26, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, ANSI_CHARSET, 0, 0, CLEARTYPE_QUALITY, FIXED_PITCH, "Consolas");
    g_font_md = CreateFontA(16, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, ANSI_CHARSET, 0, 0, CLEARTYPE_QUALITY, FIXED_PITCH, "Consolas");
    g_font_sm = CreateFontA(13, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, ANSI_CHARSET, 0, 0, CLEARTYPE_QUALITY, FIXED_PITCH, "Consolas");

    COLORREF star_cols[4] = {RGB(30, 41, 59), RGB(51, 65, 85), RGB(71, 85, 105), RGB(2, 132, 199)};
    for (int i = 0; i < MAX_STARS; i++) {
        g_stars[i] = (Star){
            rand_range(0.0, (double)WIDTH), rand_range(0.0, (double)HEIGHT),
            rand_range(120.0, 950.0), rand_range(0.8, 1.8), star_cols[i % 4]
        };
    }

    load_sector(0, true);
    ShowWindow(hwnd, show);

    LARGE_INTEGER freq, t_prev, t_now;
    QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&t_prev);

    double accum = 0.0, elapsed = 0.0, fps_timer = 0.0;
    int frames = 0;

    MSG msg;
    bool running = true;
    while (running) {
        while (PeekMessageA(&msg, NULL, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) running = false;
            TranslateMessage(&msg);
            DispatchMessageA(&msg);
        }

        QueryPerformanceCounter(&t_now);
        double dt = (double)(t_now.QuadPart - t_prev.QuadPart) / (double)freq.QuadPart;
        t_prev = t_now;
        if (dt > 0.05) dt = 0.05;

        elapsed += dt;
        fps_timer += dt;
        frames++;
        if (fps_timer >= 0.5) {
            g_fps = (int)((double)frames / fps_timer);
            frames = 0;
            fps_timer = 0.0;
        }

        if (g_state == STATE_WARPING) {
            g_warp_timer -= dt;
            if (g_warp_timer <= 0.0) {
                g_state = STATE_PLAYING;
                load_sector(g_sector_idx + 1, false);
            }
        } else if (g_state == STATE_PLAYING) {
            accum += dt;
            while (accum >= FIXED_DT) {
                step_physics(FIXED_DT, elapsed);
                accum -= FIXED_DT;
            }
        }

        render_frame(wnd_dc, elapsed);
        Sleep(1);
    }

    ReleaseDC(hwnd, wnd_dc);
    return 0;
}
