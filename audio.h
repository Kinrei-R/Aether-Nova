/* Software mixer: procedural adaptive music + overlapping SFX (waveOut). */
#define SR 22050
#define BLK 512
#define NBUF 4
enum { g_snd_laser, g_snd_boom, g_snd_warp };
typedef struct { int on, kind, t, len; double ph; } Voice;
static Voice g_vo[16];
static volatile LONG g_mus_sector = 0, g_mus_fight = 0, g_audio_run = 0;
static CRITICAL_SECTION g_acs;
static HWAVEOUT g_wo;
static HANDLE g_ev, g_th;
static WAVEHDR g_hdr[NBUF];
static short g_pcm[NBUF][BLK];

static double a_noise(void) {
    static unsigned r = 1;
    r = r * 1103515245u + 12345u;
    return ((r >> 16) & 0x7fff) / 16383.5 - 1.0;
}
static double a_osc(double* ph, double f) { *ph = fmod(*ph + f / SR, 1.0); return *ph; }
static double a_note(double root, int semi) { return root * pow(2.0, semi / 12.0); }

static double music_sample(void) {
    static const double roots[4] = {110.0, 98.0, 82.41, 73.42}, bpm[4] = {96, 108, 118, 132};
    static const int chords[4] = {0, -4, -7, -2}, third[4] = {3, 4, 3, 4}, arp[8] = {0, 7, 12, 15, 19, 15, 12, 7};
    static double ph[6], beat = 0, fight = 0;
    int s = (int)g_mus_sector & 3;
    beat += bpm[s] / 60.0 / SR;
    fight += ((double)g_mus_fight - fight) * 0.00008;          /* smooth crossfade */
    int step = (int)(beat * 4.0), c = (step / 16) % 4;
    double sf = fmod(beat * 4.0, 1.0), bf = fmod(beat, 1.0), r = a_note(roots[s], chords[c]);

    double pad = sin(TAU * a_osc(&ph[0], r)) + sin(TAU * a_osc(&ph[1], a_note(r, third[c]) * 1.002))
               + sin(TAU * a_osc(&ph[2], a_note(r, 7) * 0.998));
    double tri = fabs(a_osc(&ph[3], r * 0.5) * 4.0 - 2.0) - 1.0;
    double out = pad * 0.035 + tri * 0.16 * (1.0 - fmod(beat * 2.0, 1.0) * 0.7);

    int semi = arp[step % 8];
    if (semi == 15) semi = 12 + third[c];
    double sq = a_osc(&ph[4], a_note(r, semi) * 2.0) < 0.5 ? 1.0 : -1.0;
    out += sq * (0.015 + 0.035 * fight) * (1.0 - sf);

    double k = exp(-bf * 9.0);
    out += sin(TAU * a_osc(&ph[5], 45.0 + 90.0 * k)) * k * 0.38 * fight;      /* kick */
    if ((int)beat % 2 == 1) out += a_noise() * exp(-bf * 14.0) * 0.16 * fight; /* snare */
    if (step % 2 == 1) out += a_noise() * exp(-sf * 10.0) * 0.06 * fight;      /* hat */
    return out;
}

static void audio_fill(short* out) {
    EnterCriticalSection(&g_acs);
    for (int i = 0; i < BLK; i++) {
        double mix = music_sample() * 0.8;
        for (int v = 0; v < 16; v++) {
            Voice* o = &g_vo[v];
            if (!o->on) continue;
            double p = (double)o->t / o->len, env = (1.0 - p) * (1.0 - p);
            if (o->kind == g_snd_laser)
                mix += (a_osc(&o->ph, 1100.0 - 850.0 * p) < 0.5 ? 0.11 : -0.11) * env;
            else if (o->kind == g_snd_boom)
                mix += (a_noise() * 0.6 + sin(TAU * a_osc(&o->ph, 90.0 - 55.0 * p))) * 0.3 * env;
            else {
                static const double f[4] = {330.0, 440.0, 554.37, 659.25};
                mix += sin(TAU * a_osc(&o->ph, f[(o->t / 1575) % 4])) * 0.25 * (1.0 - p);
            }
            if (++o->t >= o->len) o->on = 0;
        }
        out[i] = (short)(tanh(mix) * 30000.0); /* soft limiter */
    }
    LeaveCriticalSection(&g_acs);
}

static DWORD WINAPI audio_thread(LPVOID unused) {
    (void)unused;
    while (g_audio_run) {
        for (int i = 0; i < NBUF; i++)
            if (g_hdr[i].dwFlags & WHDR_DONE) {
                audio_fill(g_pcm[i]);
                waveOutWrite(g_wo, &g_hdr[i], sizeof(WAVEHDR));
            }
        WaitForSingleObject(g_ev, 20);
    }
    return 0;
}

static void init_audio(void) {
    WAVEFORMATEX f = {WAVE_FORMAT_PCM, 1, SR, SR * 2, 2, 16, 0};
    InitializeCriticalSection(&g_acs);
    g_ev = CreateEventA(NULL, FALSE, FALSE, NULL);
    if (waveOutOpen(&g_wo, WAVE_MAPPER, &f, (DWORD_PTR)g_ev, 0, CALLBACK_EVENT) != MMSYSERR_NOERROR) return;
    for (int i = 0; i < NBUF; i++) {
        g_hdr[i].lpData = (LPSTR)g_pcm[i];
        g_hdr[i].dwBufferLength = sizeof(g_pcm[i]);
        waveOutPrepareHeader(g_wo, &g_hdr[i], sizeof(WAVEHDR));
        g_hdr[i].dwFlags |= WHDR_DONE;
    }
    g_audio_run = 1;
    g_th = CreateThread(NULL, 0, audio_thread, NULL, 0, NULL);
}

static void play_sfx(int kind) {
    static const int len[3] = {2400, 7500, 10600};
    if (!g_audio_run) return;
    EnterCriticalSection(&g_acs);
    for (int v = 0; v < 16; v++)
        if (!g_vo[v].on) { g_vo[v] = (Voice){1, kind, 0, len[kind], 0.0}; break; }
    LeaveCriticalSection(&g_acs);
}

static void audio_shutdown(void) {
    if (!g_audio_run) return;
    g_audio_run = 0;
    SetEvent(g_ev);
    WaitForSingleObject(g_th, 1000);
    waveOutReset(g_wo);
    for (int i = 0; i < NBUF; i++) waveOutUnprepareHeader(g_wo, &g_hdr[i], sizeof(WAVEHDR));
    waveOutClose(g_wo);
    CloseHandle(g_th);
    CloseHandle(g_ev);
}
