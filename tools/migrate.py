"""One-time: python tools/migrate.py path/to/aether_p1.c  (run from the project root)"""
import re, sys, pathlib
if len(sys.argv) != 2: sys.exit(__doc__)
root = pathlib.Path(__file__).resolve().parent.parent
def read(p): return pathlib.Path(p).read_text(encoding='utf-8', errors='replace').replace('\r\n', '\n')
def cut(s, a, b=None):
    """replace from marker a up to marker b (or the end)"""
    if a not in s or (b and b not in s): sys.exit('Marker missing, nothing written: ' + a)
    return s[:s.index(a)], (s[s.index(b):] if b else '')

game = read(sys.argv[1])
head, _ = cut(game, 'static LRESULT CALLBACK WndProc')
game = head + '#include "app.h"\n'
game = game.replace('#define WIN32_LEAN_AND_MEAN\n', '').replace('#include <mmsystem.h>\n', '')
if '#include <windows.h>' not in game: sys.exit('windows.h include not found, nothing written')
game = game.replace('#include <windows.h>', '#include "gdi_compat.h"')

au = read(root / 'tools/audio.h')
au = re.sub(r'(?m)^static (CRITICAL_SECTION|HWAVEOUT|HANDLE|WAVEHDR|short g_pcm).*\n', '', au)
au = au.replace('volatile LONG', 'volatile int').replace('EnterCriticalSection(&g_acs)', 'SDL_LockMutex(g_acs)').replace('LeaveCriticalSection(&g_acs)', 'SDL_UnlockMutex(g_acs)')
au = au.replace('static Voice g_vo[16];', 'static Voice g_vo[16];\nstatic SDL_Mutex* g_acs;\nstatic SDL_AudioStream* g_stream;')
head, _ = cut(au, 'static DWORD WINAPI audio_thread')
au = head + '''static void SDLCALL audio_cb(void* u, SDL_AudioStream* s, int need, int total) {
    (void)u; (void)total;
    short block[BLK];
    for (; need > 0; need -= (int)sizeof(block)) {
        audio_fill(block);
        SDL_PutAudioStreamData(s, block, sizeof(block));
    }
}
static void init_audio(void) {
    SDL_AudioSpec spec = {SDL_AUDIO_S16, 1, SR};
    g_acs = SDL_CreateMutex();
    g_stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, audio_cb, NULL);
    if (!g_stream) return;
    g_audio_run = 1;
    SDL_ResumeAudioStreamDevice(g_stream);
}
static void play_sfx(int kind) {
    static const int len[3] = {2400, 7500, 10600};
    if (!g_audio_run) return;
    SDL_LockMutex(g_acs);
    for (int v = 0; v < 16; v++)
        if (!g_vo[v].on) { g_vo[v] = (Voice){1, kind, 0, len[kind], 0.0}; break; }
    SDL_UnlockMutex(g_acs);
}
static void audio_shutdown(void) {
    if (g_stream) SDL_DestroyAudioStream(g_stream);
}
'''
sc = read(root / 'tools/scenery.h')
_, tail = cut(sc, '/*', 'static void disc(')
sc = '/* Sector backdrops, vignette, story lines. */\n#define draw_glow(h, x, y, r, c, a) gx_glow(x, y, r, c, a)\n\n' + tail

(root / 'src/game.c').write_text(game, encoding='utf-8')
(root / 'include/audio.h').write_text(au, encoding='utf-8')
(root / 'include/scenery.h').write_text(sc, encoding='utf-8')
print('Migrated. Build with the commands in BUILD.md')
