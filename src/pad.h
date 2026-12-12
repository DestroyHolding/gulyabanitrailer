// Gamepad: ucuz / tanınmayan kollar için ham (GLFW joystick) giriş + otomatik tahmin + kurulum sihirbazı.
// Standart eşlemesi olan kollar (Xbox, PS, ...) GLFW'nin gamepad durumuyla, diğerleri ham eksen/düğme/hat ile okunur.
#pragma once
extern "C" { // raylib içindeki GLFW'nin işlevleri
int glfwJoystickPresent(int jid);
const float* glfwGetJoystickAxes(int jid, int* count);
const unsigned char* glfwGetJoystickButtons(int jid, int* count);
const unsigned char* glfwGetJoystickHats(int jid, int* count);
const char* glfwGetJoystickName(int jid);
int glfwJoystickIsGamepad(int jid);
int glfwGetGamepadState(int jid, void* state);
}

enum PadSlot { PS_USE, PS_BACK, PS_X, PS_LAMP, PS_LT1, PS_RT1, PS_RT2, PS_START, PS_DUP, PS_DRIGHT, PS_DDOWN, PS_DLEFT, PS_LOOKL, PS_LOOKR, PS_COUNT };
struct PadSrc { int t = 0, i = 0, s = 1, m = 0; }; // t: 0 yok, 1 düğme i, 2 hat i (maske m), 3 eksen i (yön s, dinlenme değeri m/1000)
struct PadAx { int t = 0, i = 0, s = 1, m = 0; };  // t: 1 eksen i (çarpan s, dinlenme m/1000), 2 hat i (negatif maske s, pozitif maske m)
struct PadMap { PadSrc b[PS_COUNT]; PadAx a[4]; };
struct PadFrame { std::vector<float> ax; std::vector<unsigned char> bt, hat; };

struct PadSys {
    int jid = -1; bool isStd = false, custom = false, configured = false, setupHint = false;
    std::string name; unsigned hash = 0; PadMap map; PadFrame raw, std_;
    bool down[PS_COUNT] = {}, prev[PS_COUNT] = {}; float val[4] = {};
    unsigned char lastBt[16][40] = {};

    static bool on(const PadSrc& s, const PadFrame& f) {
        if (s.t == 1) return s.i < (int)f.bt.size() && f.bt[s.i];
        if (s.t == 2) return s.i < (int)f.hat.size() && (f.hat[s.i] & s.m);
        if (s.t == 3) return s.i < (int)f.ax.size() && (f.ax[s.i] - s.m / 1000.f) * s.s > .55f;
        return false;
    }
    static float axis(const PadAx& a, const PadFrame& f) {
        if (a.t == 1 && a.i < (int)f.ax.size()) { float v = (f.ax[a.i] - a.m / 1000.f) * a.s; float k = fabsf(v); return k < .2f ? 0 : Clamp((k - .2f) / .75f, 0.f, 1.f) * (v < 0 ? -1.f : 1.f); }
        if (a.t == 2 && a.i < (int)f.hat.size()) return (float)((f.hat[a.i] & a.m) != 0) - (float)((f.hat[a.i] & a.s) != 0);
        return 0;
    }
    static std::string file() { return userDir() + "pad.txt"; }
    static unsigned hashOf(const std::string& s, int na, int nb, int nh) { unsigned h = 2166136261u; for (unsigned char c : s) h = (h ^ c) * 16777619u; return h ^ (na * 131 + nb * 17 + nh); }

    PadMap defaults(bool std) const {
        PadMap m; auto B = [&](int s, int i) { m.b[s] = { 1, i, 1, 0 }; };
        if (std) {
            B(PS_USE, 0); B(PS_BACK, 1); B(PS_X, 2); B(PS_LAMP, 3); B(PS_LT1, 4); B(PS_RT1, 5); B(PS_START, 7);
            B(PS_DUP, 11); B(PS_DRIGHT, 12); B(PS_DDOWN, 13); B(PS_DLEFT, 14); m.b[PS_RT2] = { 3, 5, 1, -1000 };
            for (int k = 0; k < 4; k++) m.a[k] = { 1, k, 1, 0 };
            return m;
        }
        int na = (int)raw.ax.size(), nb = (int)raw.bt.size(), nh = (int)raw.hat.size();
        B(PS_USE, 0); B(PS_BACK, 1); B(PS_X, 2); B(PS_LAMP, 3);
        bool rs = na >= 4; // sağ çubuk var mı
        if (rs) { B(PS_LT1, 4); B(PS_RT1, 5); } else { B(PS_LOOKL, 4); B(PS_LOOKR, 5); if (nb > 6) B(PS_LT1, 6); }
        if (nb >= 10) { B(PS_RT2, 7); B(PS_START, 9); } else if (nb >= 8) { B(PS_RT2, 6); B(PS_START, 7); } else if (nb >= 7) { B(PS_START, 6); }
        if (nh > 0) { m.b[PS_DUP] = { 2, 0, 1, 1 }; m.b[PS_DRIGHT] = { 2, 0, 1, 2 }; m.b[PS_DDOWN] = { 2, 0, 1, 4 }; m.b[PS_DLEFT] = { 2, 0, 1, 8 }; }
        if (na >= 2) { m.a[0] = { 1, 0, 1, (int)(raw.ax[0] * 1000) }; m.a[1] = { 1, 1, 1, (int)(raw.ax[1] * 1000) }; }
        else if (nh > 0) { m.a[0] = { 2, 0, 8, 2 }; m.a[1] = { 2, 0, 1, 4 }; }
        if (rs) { m.a[2] = { 1, 2, 1, (int)(raw.ax[2] * 1000) }; m.a[3] = { 1, 3, 1, (int)(raw.ax[3] * 1000) }; }
        return m;
    }
    void save() const {
        std::ofstream f(file()); f << hash << " " << PS_COUNT << " ";
        for (auto& s : map.b) f << s.t << " " << s.i << " " << s.s << " " << s.m << " ";
        for (auto& a : map.a) f << a.t << " " << a.i << " " << a.s << " " << a.m << " ";
    }
    bool loadSaved() {
        std::ifstream f(file()); unsigned h = 0; int n = 0; if (!(f >> h >> n) || h != hash || n != PS_COUNT) return false;
        PadMap m; for (auto& s : m.b) f >> s.t >> s.i >> s.s >> s.m; for (auto& a : m.a) f >> a.t >> a.i >> a.s >> a.m;
        if (!f) return false; map = m; return true;
    }
    void forget() { std::remove(file().c_str()); custom = false; configured = isStd; map = defaults(isStd); setupHint = !isStd; }

    void read(int j, PadFrame& f) const {
        int n = 0; const float* a = glfwGetJoystickAxes(j, &n); f.ax.assign(a ? a : nullptr, a ? a + n : nullptr);
        const unsigned char* b = glfwGetJoystickButtons(j, &n); f.bt.assign(b ? b : nullptr, b ? b + n : nullptr);
        const unsigned char* h = glfwGetJoystickHats(j, &n); f.hat.assign(h ? h : nullptr, h ? h + n : nullptr);
    }
    void select(int j) {
        jid = j; isStd = glfwJoystickIsGamepad(j) != 0; const char* nm = glfwGetJoystickName(j); name = nm ? nm : "?";
        read(j, raw); hash = hashOf(name, (int)raw.ax.size(), (int)raw.bt.size(), (int)raw.hat.size());
        map = defaults(isStd); custom = false; configured = isStd; setupHint = !isStd;
        if (loadSaved()) { custom = true; configured = true; setupHint = false; }
        memset(down, 0, sizeof down); memset(prev, 0, sizeof prev);
    }
    // Her karede bir kez çağrılır.
    void poll() {
        memcpy(prev, down, sizeof down);
        if (jid >= 0 && !glfwJoystickPresent(jid)) { jid = -1; memset(down, 0, sizeof down); memset(val, 0, sizeof val); }
        int best = -1;
        for (int j = 0; j < 16; j++) {
            if (!glfwJoystickPresent(j)) { memset(lastBt[j], 0, 40); continue; }
            int nb = 0; const unsigned char* b = glfwGetJoystickButtons(j, &nb); bool press = false;
            for (int k = 0; k < nb && k < 40; k++) { if (b[k] && !lastBt[j][k]) press = true; lastBt[j][k] = b[k]; }
            int na = 0; glfwGetJoystickAxes(j, &na); if (na < 2 && nb < 4) continue; // fare/klavye gibi sahte aygıtlar
            if (jid < 0 && best < 0) best = j; else if (jid >= 0 && j != jid && press) best = j;
        }
        if (best >= 0 && best != jid) select(best);
        if (jid < 0) return;
        read(jid, raw);
        if (isStd) { struct { unsigned char b[15]; float a[6]; } st = {}; if (glfwGetGamepadState(jid, &st)) { std_.bt.assign(st.b, st.b + 15); std_.ax.assign(st.a, st.a + 6); std_.hat.clear(); } }
        const PadFrame& f = (isStd && !custom) ? std_ : raw;
        for (int s = 0; s < PS_COUNT; s++) down[s] = on(map.b[s], f);
        for (int k = 0; k < 4; k++) val[k] = axis(map.a[k], f);
    }
} gPad;

static int padSlot(int code) {
    switch (code) {
    case GAMEPAD_BUTTON_RIGHT_FACE_DOWN: return PS_USE; case GAMEPAD_BUTTON_RIGHT_FACE_RIGHT: return PS_BACK;
    case GAMEPAD_BUTTON_RIGHT_FACE_LEFT: return PS_X; case GAMEPAD_BUTTON_RIGHT_FACE_UP: return PS_LAMP;
    case GAMEPAD_BUTTON_LEFT_TRIGGER_1: return PS_LT1; case GAMEPAD_BUTTON_RIGHT_TRIGGER_1: return PS_RT1; case GAMEPAD_BUTTON_RIGHT_TRIGGER_2: return PS_RT2;
    case GAMEPAD_BUTTON_MIDDLE_RIGHT: return PS_START; case GAMEPAD_BUTTON_LEFT_FACE_UP: return PS_DUP; case GAMEPAD_BUTTON_LEFT_FACE_RIGHT: return PS_DRIGHT;
    case GAMEPAD_BUTTON_LEFT_FACE_DOWN: return PS_DDOWN; case GAMEPAD_BUTTON_LEFT_FACE_LEFT: return PS_DLEFT;
    }
    return -1;
}
static bool padDown(int b) { int s = padSlot(b); return s >= 0 && gPad.down[s]; }
static bool padHit(int b) { int s = padSlot(b); return s >= 0 && gPad.down[s] && !gPad.prev[s]; }
static float padAxis(int a) {
    if (a < 0 || a > 3) return 0; float v = gPad.val[a];
    if (a == 2) v += (float)gPad.down[PS_LOOKR] - (float)gPad.down[PS_LOOKL];
    return Clamp(v, -1.f, 1.f);
}
static bool padPresent() { return gPad.jid >= 0; }

// Kurulum sihirbazı: sırayla her işlev için kolu hareket ettirin / düğmeye basın.
struct PadWizard {
    enum { W_LY, W_LX, W_RY, W_RX, W_LOOKL, W_LOOKR, W_USE, W_BACK, W_LAMP, W_LT1, W_RT2, W_START, W_COUNT };
    bool active = false; int step = 0; PadMap nm; PadFrame base; double stillT = 0; bool armed = false; bool skippedRX = false; int usedAx[8] = {}, nUsed = 0; PadFrame last;
    void begin() { active = true; step = 0; armed = false; skippedRX = false; nUsed = 0; nm = PadMap(); stillT = 0; last = PadFrame(); }
    void next() { step++; armed = false; while (step < W_COUNT && ((step == W_LOOKL || step == W_LOOKR) && !skippedRX)) step++; if (step >= W_COUNT) finish(); }
    void skip() { if (step == W_RX || step == W_RY) { if (step == W_RX) skippedRX = true; } next(); }
    void finish() {
        PadMap d = gPad.defaults(false); // atlananlar için tahmin edilen varsayılanlar
        for (int s = 0; s < PS_COUNT; s++) if (nm.b[s].t == 0 && s != PS_LOOKL && s != PS_LOOKR && s != PS_RT2 && s != PS_LT1) nm.b[s] = d.b[s];
        if (nm.a[0].t == 0) nm.a[0] = d.a[0]; if (nm.a[1].t == 0) nm.a[1] = d.a[1];
        gPad.map = nm; gPad.custom = true; gPad.configured = true; gPad.setupHint = false; gPad.save(); active = false;
    }
    bool axisUsed(int i) const { for (int k = 0; k < nUsed; k++) if (usedAx[k] == i) return true; return false; }
    bool srcTaken(const PadSrc& s) const { for (auto& o : nm.b) if (o.t == s.t && o.t && o.i == s.i && ((s.t == 1) || (s.t == 2 && (o.m & s.m)) || (s.t == 3 && o.s == s.s))) return true; return false; }
    // Her karede çağrılır.
    void update(float dt) {
        if (!active) return; const PadFrame& f = gPad.raw; if (!padPresent() || f.ax.empty() && f.bt.empty()) return;
        // kol durgun ve boşta olana kadar bekle, sonra taban değerleri al
        bool still = last.ax.size() == f.ax.size(); if (still) for (size_t i = 0; i < f.ax.size(); i++) if (fabsf(f.ax[i] - last.ax[i]) > .03f) still = false;
        for (auto b : f.bt) if (b) still = false; for (auto h : f.hat) if (h) still = false; last = f;
        if (!armed) { stillT = still ? stillT + dt : 0; if (stillT > .45f) { base = f; armed = true; } return; }
        int st = step;
        if (st <= W_RX) { // eksen adımları
            int axis = -1; float best = .6f, dv = 0;
            for (size_t i = 0; i < f.ax.size() && i < base.ax.size(); i++) { if (axisUsed((int)i)) continue; float d = f.ax[i] - base.ax[i]; if (fabsf(d) > best) { best = fabsf(d); axis = (int)i; dv = d; } }
            int k = st, ai = k == 0 ? 1 : k == 1 ? 0 : k == 2 ? 3 : 2; // sihirbaz: 0 LY(yukarı), 1 LX(sağa), 2 RY, 3 RX → harita sırası LX,LY,RX,RY
            if (axis >= 0) { // mantıksal: yukarı = -1, sağa = +1
                float want = (k == 0 || k == 2) ? -1.f : 1.f; nm.a[ai] = { 1, axis, dv * want > 0 ? 1 : -1, (int)(base.ax[axis] * 1000) }; usedAx[nUsed++] = axis; next(); return;
            }
            if (st <= W_LX) for (size_t h = 0; h < f.hat.size() && h < base.hat.size(); h++) { // D-pad ile yürüme
                int nw = f.hat[h] & ~base.hat[h]; int um = st == W_LY ? 5 : 10; // yukarı/aşağı veya sağ/sol
                if (nw & um) { int pushed = nw & um; int other = st == W_LY ? (pushed == 1 ? 4 : 1) : (pushed == 2 ? 8 : 2); // x: neg=8 pos=2 ; y: neg=1 pos=4
                    int negd = st == W_LY ? 1 : 8, posd = st == W_LY ? 4 : 2; (void)other; nm.a[ai] = { 2, (int)h, negd, posd }; next(); return; }
            }
            return;
        }
        // düğme adımları
        PadSrc found; int slot = st == W_USE ? PS_USE : st == W_BACK ? PS_BACK : st == W_LAMP ? PS_LAMP : st == W_LT1 ? PS_LT1 : st == W_RT2 ? PS_RT2 : st == W_START ? PS_START : st == W_LOOKL ? PS_LOOKL : PS_LOOKR;
        for (size_t i = 0; i < f.bt.size() && !found.t; i++) { bool was = i < base.bt.size() && base.bt[i]; if (f.bt[i] && !was) { PadSrc c{ 1, (int)i, 1, 0 }; if (!srcTaken(c)) found = c; } }
        for (size_t h = 0; h < f.hat.size() && !found.t; h++) { int nw = f.hat[h] & ~(h < base.hat.size() ? base.hat[h] : 0); for (int b : { 1, 2, 4, 8 }) if ((nw & b) && !found.t) { PadSrc c{ 2, (int)h, 1, b }; if (!srcTaken(c)) found = c; } }
        for (size_t i = 0; i < f.ax.size() && i < base.ax.size() && !found.t; i++) { float d = f.ax[i] - base.ax[i]; if (fabsf(d) > .8f && !axisUsed((int)i)) { PadSrc c{ 3, (int)i, d > 0 ? 1 : -1, (int)(base.ax[i] * 1000) }; if (!srcTaken(c)) found = c; } }
        if (found.t) { nm.b[slot] = found; next(); }
    }
} gWiz;
