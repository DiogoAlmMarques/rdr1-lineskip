// LineSkip for Red Dead Redemption (PC): one press skips the line being spoken in a cutscene, not the whole cutscene.
// It does what the game itself does for a pause in a cutscene: stop the voices, set the time, and play on from there. Needs RedHook.
#include "common.h"
#include <algorithm>

template <class T> static T& At(void* p, size_t o) { return *(T*)((char*)p + o); }
static char* g_Exe = nullptr;
static const size_t kManager = 0x2C45780, kPlay = 0x9BA770, kPlaying = 0x9BC0B0, kSubtitle = 0x1D10E68;
// Places inside the game's cutscene player. Times are in seconds.
enum { kTotal = 0x264, kEvents = 0x3E0, kEventCount = 0x3E8, kState = 0xB30, kPeople = 0xB38, kPeopleCount = 0xB40, kStopping = 0xB50, kFading = 0xB6C, kTime = 0xB74, kStarted = 0x1280 };
enum { Resuming = 7, Playing_ = 8, Paused = 9 };

static bool KnownGame() {
    static const unsigned char play[] = { 0x40, 0x53, 0x48, 0x83, 0xEC, 0x20, 0x44, 0x8B, 0x91, 0x30, 0x0B, 0x00, 0x00, 0x48, 0x8B, 0xD9 }, upd[] = { 0x48, 0x8B, 0xC4, 0x48, 0x89, 0x58, 0x10, 0x48, 0x89, 0x70, 0x18, 0x48, 0x89, 0x78, 0x20, 0x55 };
    __try { return !memcmp(g_Exe + kPlay, play, sizeof play) && !memcmp(g_Exe + kPlaying, upd, sizeof upd); } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
static char* Manager() {
    __try { char* m = At<char*>(g_Exe, kManager); return m && At<char*>(At<void*>(m, 0), 0x78) == g_Exe + kPlaying ? m : nullptr; } __except (EXCEPTION_EXECUTE_HANDLER) { return nullptr; }
}
struct Look { int state = -1; float time = 0, total = 0; bool free = false; };
static bool See(char* m, Look* l) {
    __try {
        l->state = At<int>(m, kState); l->time = At<float>(m, kTime); l->total = At<float>(m, kTotal);
        l->free = l->state == Playing_ && At<unsigned char>(m, kStarted) && !At<unsigned char>(m, kStopping) && !(At<int>(m, kFading) & 0x00FFFFFF);     // not while the whole scene is being skipped or fading out
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
// The subtitles of the scene: when each line starts and ends.
struct Sub { float t; int id; };
static int Subs(char* m, Sub* s, int max) {
    int n = 0;
    __try {
        char** e = At<char**>(m, kEvents); int c = At<unsigned short>(m, kEventCount);
        for (int i = 0; e && i < c && n < max; i++) { char* a = e[i] ? At<char*>(e[i], 0x20) : nullptr; if (a && At<char*>(a, 0) == g_Exe + kSubtitle) { s[n].t = At<float>(e[i], 0x18); s[n++].id = At<int>(e[i], 0x1C); } }
    } __except (EXCEPTION_EXECUTE_HANDLER) { return 0; }
    return n;
}
static float Target(char* m, const Look& l) {                                    // where to go from here, or -1
    static Sub s[2048]; int n = Subs(m, s, 2048); if (!n) return -1;
    int show = s[0].id, other = -1; for (int i = 0; i < n; i++) if (s[i].id != show) { other = s[i].id; break; }
    if (other >= 0 && other < show) std::swap(show, other);                      // showing comes before hiding in the game's numbering
    float last = -1, end = -1, next = -1;
    for (int i = 0; i < n; i++) {
        if (s[i].id == show) { if (s[i].t <= l.time + 0.05f) last = (std::max)(last, s[i].t); else if (next < 0 || s[i].t < next) next = s[i].t; }
        else if (s[i].t > l.time + 0.05f &&                        // a press just before a line ends does nothing, so the next line is never lost
            (end < 0 || s[i].t < end)) end = s[i].t;
    }
    bool talking = last >= 0 && (other < 0 || (end >= 0 && (next < 0 || end <= next + 0.05f)));
    float to = -1;
    if (talking && end >= 0) to = next >= 0 && next - end < 1.5f ? next : end;   // a short silence after the line goes too
    else if (next >= 0 && next - l.time < (talking ? 15.0f : 6.0f)) to = next;   // a long silent part is never skipped
    if (to < 0) return -1;
    to = (std::min)(to - 0.03f, l.total - 0.5f); return to > l.time + 0.2f ? to : -1;
}
static bool Jump(char* m, float to) {
    __try {
        using Handler = void (*)(void* self, void* mgr, void* obj, int id, void* args); using Type = int (*)(void*);
        struct Person { char *who, *what; void* flags; }; Person* p = At<Person*>(m, kPeople); int n = At<unsigned short>(m, kPeopleCount); bool voice = false;
        At<int>(m, kState) = Paused;
        for (int i = 0; i < n; i++) if (p[i].who && p[i].what && At<Type*>(p[i].what, 0)[1](p[i].what) == 11) { At<Handler*>(p[i].who, 0)[3](p[i].who, m, p[i].what, 0x89, nullptr); voice = true; }   // 11 = the voice track, 0x89 = pause
        At<float>(m, kTime) = to;
        ((void (*)(void*))(g_Exe + kPlay))(m);                                   // loads the voices from the new time, then plays
        return voice;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}

struct Pad { DWORD packet; WORD buttons; BYTE lt, rt; SHORT lx, ly, rx, ry; };
static uint64_t g_PadUsed = 0;                                                   // when a controller button was last down
static bool PadTap(WORD button) {
    using Fn = DWORD(WINAPI*)(DWORD, Pad*); static HMODULE lib = LoadLibraryA("xinput1_4.dll"); static Fn get = lib ? (Fn)GetProcAddress(lib, "XInputGetState") : nullptr;
    static uint64_t check[4] = {}; static bool was = false; bool down = false; uint64_t now = GetTickCount64();
    for (DWORD i = 0; get && i < 4; i++) { if (now < check[i]) continue; Pad s = {}; if (get(i, &s)) check[i] = now + 2000; else { if (s.buttons) g_PadUsed = now; if (s.buttons & button) down = true; } }
    bool hit = down && !was && Focused(); was = down; return hit;
}
// The hint in the bottom right corner: "Skip line" and the button. Shown when a scene starts and after any press, while there is a line to skip.
static const char* PadName(int b) {
    switch (b) { case 0x0001: return "Up"; case 0x0002: return "Down"; case 0x0004: return "Left"; case 0x0008: return "Right"; case 0x0010: return "Start"; case 0x0020: return "Back"; case 0x0040: return "L3"; case 0x0080: return "R3";
        case 0x0100: return "LB"; case 0x0200: return "RB"; case 0x1000: return "A"; case 0x2000: return "B"; case 0x4000: return "X"; case 0x8000: return "Y"; } return "?";
}
static const char* KeyName(int vk) {
    static char n[32] = {}; if (vk == VK_RIGHT) return "Right arrow";
    UINT c = MapVirtualKeyA(vk, MAPVK_VK_TO_VSC); if (!n[0] && !GetKeyNameTextA(c << 16, n, sizeof n)) strcpy_s(n, "?"); return n;
}
static void Hint(const char* key, int font, float a) {                           // positions are parts of the screen, 0 to 1
    const float y = 0.925f, right = 0.955f, size = 0.030f; int alpha = (int)(235 * a); static const char* const what = "Skip line";
    float w = RH_GetTextWidth(key, font, size), box = (std::max)(w + 0.014f, 0.026f); if (!(w > 0 && w < 0.5f)) box = 0.05f;
    RH_DrawRect(right - box / 2, y, box, 0.042f, 38, 36, 34, (int)(215 * a));
    RH_DrawText(key, right - box / 2, y, font, size, 225, 220, 210, alpha, TextAlignment_Center);
    RH_DrawText(what, right - box - 0.008f + 0.001f, y + 0.002f, font, size, 0, 0, 0, alpha, TextAlignment_Right);        // shadow, so it can be read on a bright picture
    RH_DrawText(what, right - box - 0.008f, y, font, size, 225, 220, 210, alpha, TextAlignment_Right);
}
static void Script() {
    g_Name = "LineSkip"; g_Exe = (char*)GetModuleHandleA(nullptr);
    int key = Cfg("Key", VK_RIGHT), pad = Cfg("ControllerButton", 0x0200), hint = Cfg("Hint", 1), font = Cfg("HintFont", 0); uint64_t scene = 0; float glow = 0; bool shown = false; bool known = KnownGame();
    Log("--- LineSkip 0.2.1 started, game version %s", known ? "known" : "NOT known, so it does nothing");
    int state = -1; uint64_t beat = GetTickCount64(), jumped = 0; bool told = false;
    for (;;) {
        uint64_t now = GetTickCount64(); bool hit = Tap(key); hit |= PadTap((WORD)pad);
        char* m = known ? Manager() : nullptr; Look l;
        if (m && See(m, &l)) {
            if (now - beat > 1500 && l.state) Log("script was held back for %.1f s", (now - beat) / 1000.0);
            if (l.state != state) {
                if (l.state) Log("scene: state %d, at %.2f of %.2f", l.state, l.time, l.total);
                if (l.state == Playing_ && !told) {
                    told = true; scene = now; shown = false; static Sub s[2048]; int n = Subs(m, s, 2048); Log("%d subtitle events", n);
                    for (int i = 0; i < n && i < 40; i++) Log("  %.2f id %d", s[i].t, s[i].id);
                }
                if (!l.state) told = false; state = l.state;
            }
            if (hint && l.state) {
                LASTINPUTINFO li = { sizeof li }; GetLastInputInfo(&li); uint64_t keys = now - (DWORD)((DWORD)now - li.dwTime);      // keyboard or mouse
                bool pads = g_PadUsed && g_PadUsed + 200 >= keys; uint64_t used = (std::max)(pads ? g_PadUsed : 0, keys);
                bool want = l.free && told && (hint == 2 || now - scene < 7000 || now - used < 4000) && Target(m, l) > 0;
                glow = (std::max)(0.0f, (std::min)(1.0f, glow + (want ? 1 : -1) * (float)(now - beat) / 250.0f));
                if (glow > 0 && l.state != Paused) { Hint(pads || (!g_PadUsed && now - keys > 60000) ? PadName(pad) : KeyName(key), font, glow); if (!shown) { shown = true; Log("hint shown at %.2f, text width %.3f", l.time, RH_GetTextWidth("Skip line", font, 0.030f)); } }
            }
            if (hit && l.state) {
                float to = l.free && now - jumped > 300 ? Target(m, l) : -1;
                if (to < 0) Log("press at %.2f: nothing to skip (state %d, free %d)", l.time, l.state, l.free);
                else { Log("press at %.2f: to %.2f", l.time, to); bool v = Jump(m, to); jumped = now; Look a; See(m, &a); Log("  voices %d, state %d, at %.2f", v, a.state, a.time); state = a.state; }
            }
        }
        beat = now; ScriptWait(0);
    }
}
