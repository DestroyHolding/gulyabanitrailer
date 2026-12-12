// GULYABANİ Remake — © Destroy Holding
#define PL_MPEG_IMPLEMENTATION
#ifdef _MSC_VER
#include <cstdio>
#define popen _popen
#define pclose _pclose
#endif
#include <deque>
#include <map>
#include "ui.h"

// Penceresiz mantık testi: bölümler bitirilebiliyor mu, yapay zekâ takılıyor mu?
static int selftest() {
    snd.muted = true; profile.enabled = false; SetRandomSeed(1234); int fail = 0;
    { Game g; g.load(1, 0); for (auto& d : g.doors) if (d.key == "main_key") { g.startDoor(d, 1); }
      for (int i = 0; i < 400; i++) g.updateDoors(.02f);
      bool open = g.cellAt(1, 0) == C_EMPTY, early = false; for (auto e : g.events) if (e == E_CHAPTER_END) early = true;
      g.py = .5f; g.px = 1.5f; g.update(.016f); bool went = false; for (auto e : g.events) if (e == E_CHAPTER_END) went = true;
      Game h; h.load(2, 0); bool solid = h.solid(18.5f, 1.5f);
      printf("portal: open=%d earlyEnd=%d walkEnd=%d ch2backDoorSolid=%d\n", open, early, went, solid); if (!open || early || !went || !solid) fail++; }
    for (int ch = 1; ch <= LAST_CHAPTER; ch++) for (int d = 0; d < 3; d++) {
        for (int i = 0; i < 100; i++) { Game g; g.load(ch, d); int un = 0; if (!g.completable(&un)) fail++; if (un) { printf("  unreachable objects: %d\n", un); fail++; } if (ch == 1 && !g.secretReachable()) fail++; if (i == 0) printf("chapter %d diff %d\n", ch, d); }
        Game g; g.load(ch, d); std::set<int> visited; int deaths = 0, checks = 0;
        for (int f = 0; f < 60 * 600; f++) { // 10 dakika
            if (f == 60 * 300) g.hunt = true;
            g.hidden = (f / 1800) % 2 ? 0 : -1; if (f % 3600 == 0) { Vector2 s = g.safeSpot(frand(2, 33), frand(3, 28)); g.px = s.x; g.py = s.y; } g.t += 1 / 60.f; g.updateEnemy(1 / 60.f); g.updateAmbience(1 / 60.f);
            visited.insert((int)g.ey * 100 + (int)g.ex); checks += g.mode == M_CHECK;
            for (auto e : g.events) if (e == E_DEATH) { deaths++; Vector2 s = g.safeSpot(30, 28); g.ex = s.x; g.ey = s.y; g.alert = 0; }
            g.events.clear();
            if (!std::isfinite(g.ex) || g.solid(g.ex, g.ey)) { printf("enemy in wall\n"); return 1; }
        }
        printf("  enemy visited %zu cells, deaths %d, check frames %d\n", visited.size(), deaths, checks);
        if (visited.size() < 40) fail++;
        g.hunt = true; g.keys.insert("kapi_a"); g.run.ring = true; g.run.notes = 7; g.run.amulet = 5; g.save(); Game h; if (!h.restore() || h.chapter != ch || !h.keys.count("kapi_a") || h.search.size() != g.search.size() || !h.run.ring || h.run.notes != 7 || h.run.amulet != 5) { printf("save/restore failed\n"); fail++; }
        remove(Game::saveFile().c_str());
    }
    printf("selftest: %s (%d)\n", fail ? "FAIL" : "OK", fail); return fail ? 1 : 0;
}

int main(int argc, char** argv) {
    string arg = argc > 1 ? argv[1] : "";
    if (arg == "--selftest") return selftest();
    if (arg == "--maps" && argc > 2) { // bölüm haritalarını metin olarak döker
        snd.muted = true; profile.enabled = false; SetRandomSeed((unsigned)time(nullptr));
        for (int ch = 1; ch <= LAST_CHAPTER; ch++) {
            Game g; g.load(ch, 0); std::ofstream f(string(argv[2]) + "/ch" + std::to_string(ch) + ".txt"); f << g.W << " " << g.H << "\n";
            for (int y = 0; y < g.H; y++) { string row; for (int x = 0; x < g.W; x++) {
                int c = g.cellAt(x, y); char ch2 = '.';
                switch (c) { case C_WALL: ch2 = '#'; break; case C_DOOR: ch2 = 'D'; break; case C_DOOR_MAIN: ch2 = 'M'; break; case C_GATE: ch2 = 'G'; break; case C_DRAWER: ch2 = 'd'; break; case C_CABINET: ch2 = 'c'; break; case C_CHEST: ch2 = 'x'; break;
                    case C_WARDROBE: ch2 = 'w'; break; case C_LOCKER: ch2 = 'l'; break; case C_BUSH: ch2 = 'b'; break; case C_TREE: ch2 = 't'; break; case C_PROP: ch2 = 'p'; for (auto& p : g.props) if (p.x == x && p.y == y && p.type == PR_STAIRS) ch2 = 'S'; break; }
                if ((int)g.px == x && (int)g.py == y) ch2 = '@'; row += ch2; } f << row << "\n"; }
            f << "E " << g.ex << " " << g.ey << "\n"; for (auto& o : g.search) for (auto& it : o.items) if (string(it.id).rfind("kapi_", 0) == 0 || string(it.id) == "main_key") printf("ch%d %s @ %d,%d\n", ch, it.id, o.x, o.y);
            for (auto& pr : g.props) if (ch == 1 && pr.x >= 28 && pr.y <= 20) printf("PROP type=%d (%d,%d) facing=%d\n", (int)pr.type, pr.x, pr.y, pr.facing);
            for (auto& d : g.doors) printf("DOOR ch%d %s (%d,%d) N%d S%d W%d E%d face=%d\n", ch, d.key.c_str(), d.x, d.y, g.solidBlk(d.x, d.y - 1), g.solidBlk(d.x, d.y + 1), g.solidBlk(d.x - 1, d.y), g.solidBlk(d.x + 1, d.y), g.doorFacing(d));
        }
        return 0;
    }
    string shots = arg == "--shots" && argc > 2 ? argv[2] : "";
    cfg.load();
    bool film = (arg == "--film" || arg == "--trailer") && argc > 2;
    if (!shots.empty()) { cfg.fullscreen = false; cfg.vsync = false; cfg.autoRes = false; cfg.windowSize = 2; }
    if (film) { cfg.fullscreen = false; cfg.vsync = false; cfg.autoRes = false; }
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | (cfg.vsync ? FLAG_VSYNC_HINT : 0));
    SetTraceLogLevel(LOG_WARNING);
    InitWindow(shots.empty() ? 1280 : 1920, shots.empty() ? 720 : 1080, "GULYABANİ Remake - Announcement Trailer");
    SetExitKey(KEY_NULL); InitAudioDevice(); snd.makeSynths(); Robalien::synths();
    if (shots.empty() && !film) profile.load(); else profile.enabled = false;
    if (FileExists(asset("img/icon.png").c_str())) { Image ic = LoadImage(asset("img/icon.png").c_str()); ImageFormat(&ic, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8); SetWindowIcon(ic); UnloadImage(ic); }
    setLanguage(cfg.lang);
    {
        App app; app.r.init(); app.applyWindow();
        app.tAct = -2; app.go(S_TRAILER); if (getenv("GDE_TACT")) { app.trailerLoad(atoi(getenv("GDE_TACT"))); if (getenv("GDE_TT")) app.tT = (float)atof(getenv("GDE_TT")); } if (getenv("GDE_TINTRO")) { app.tAct = -1; app.tT = 0; app.go(S_TRAILER); app.tAct = -1; } if (getenv("GDE_TEND")) { app.tAct = 5; app.tT = 9; app.go(S_TRAILER); app.tAct = 5; }
        if (film && arg == "--trailer") { // fragman: kısa sahneler, sabit adımla çizilir
            const int fps = argc > 3 ? atoi(argv[3]) : 30; const float dt = 1.f / fps; Game& g = app.g; FILE* pipe = nullptr; SetRandomSeed(11);
            struct Clip { int ch; float secs; float x0, y0, x1, y1, yaw0, yaw1, pit0, pit1; float ex0, ey0, ex1, ey1; int kind; };
            const float PI2 = PI / 2;
            const Clip clips[] = {
                { 1, 8.f, 1.5f, 3.0f, 1.5f, 9.0f, PI2, PI2, -.03f, -.03f, 20.5f, 20.5f, 20.5f, 20.5f, 0 },        // koridor yürüyüşü
                { 1, 6.f, 1.5f, 4.2f, 1.5f, 2.15f, -PI2, -PI2, -.02f, -.01f, 20.5f, 20.5f, 20.5f, 20.5f, 2 },      // çıkış kapısı: sürgü + açılış
                { 3, 6.f, 0, 0, 0, 0, 0, 0, -.03f, -.03f, 5.5f, 40.5f, 5.5f, 40.5f, 1 },                          // orman yolu
                { 2, 4.f, 8.7f, 10.2f, 9.3f, 10.6f, 0.78f, 0.78f, -.2f, -.2f, 25.5f, 25.5f, 25.5f, 25.5f, 0 },    // mezar
                { 1, 8.f, 1.5f, 3.3f, 1.5f, 3.3f, PI2 - .08f, PI2 + .06f, -.03f, -.025f, 1.5f, 15.f, 1.5f, 8.2f, 0 }, // karanlıkta bir şey yaklaşıyor
            };
            for (const Clip& c : clips) {
                g.load(c.ch, 0); g.graveSeen = true; g.lamp = true; g.ex = c.ex0; g.ey = c.ey0; app.go(S_PLAY);
                std::vector<Vector2> pts; std::vector<float> cum;
                if (c.kind == 1) { // orman: (21,3) → (22,21) yolu
                    auto walk = [&](int x, int y) { return g.cellAt(x, y) == C_EMPTY; }; std::pair<int,int> a{ 21, 3 }, b{ 22, 21 }; std::map<std::pair<int,int>, std::pair<int,int>> prev; std::deque<std::pair<int,int>> q; prev[a] = a; q.push_back(a);
                    while (!q.empty()) { auto cc = q.front(); q.pop_front(); if (cc == b) break; const int D[4][2] = { {1,0},{-1,0},{0,1},{0,-1} }; for (auto& d : D) { std::pair<int,int> n{ cc.first + d[0], cc.second + d[1] }; if (g.inside(n.first, n.second) && !prev.count(n) && walk(n.first, n.second)) { prev[n] = cc; q.push_back(n); } } }
                    std::vector<std::pair<int,int>> cells; if (prev.count(b)) { for (auto cc = b; cc != a; cc = prev[cc]) cells.push_back(cc); cells.push_back(a); std::reverse(cells.begin(), cells.end()); }
                    for (auto& cc : cells) { pts.push_back({ cc.first + .5f, cc.second + .5f }); cum.push_back(cum.empty() ? 0.f : cum.back() + hypotf(pts.back().x - pts[pts.size() - 2].x, pts.back().y - pts[pts.size() - 2].y)); }
                }
                auto at = [&](float s) { s = Clamp(s, 0.f, cum.back()); size_t i = std::upper_bound(cum.begin(), cum.end(), s) - cum.begin(); if (i == 0) return pts[0]; if (i >= pts.size()) return pts.back(); float k = (s - cum[i - 1]) / std::max(.001f, cum[i] - cum[i - 1]); return Vector2{ Lerp(pts[i - 1].x, pts[i].x, k), Lerp(pts[i - 1].y, pts[i].y, k) }; };
                float yaw = c.yaw0; Door* hd = nullptr; if (c.kind == 2) for (auto& d : g.doors) if (d.key == "main_key") hd = &d;
                const int n = (int)(c.secs * fps);
                for (int f = 0; f < n && !WindowShouldClose(); f++) {
                    float k = f / (float)(n - 1), e = k * k * (3 - 2 * k), sp = c.kind == 0 ? k : e;
                    float px, py, pyaw, pit = Lerp(c.pit0, c.pit1, k);
                    if (c.kind == 1) { float s = k * std::min(cum.back(), c.secs * 1.25f); auto P = at(s + .0f); auto Q = at(s + 1.3f); px = 0; for (float o : { -.45f, -.22f, 0.f, .22f, .45f }) px += at(s + o).x / 5; py = 0; for (float o : { -.45f, -.22f, 0.f, .22f, .45f }) py += at(s + o).y / 5; float tgt = atan2f(Q.y - P.y, Q.x - P.x); yaw += angDiff(tgt, yaw) * std::min(1.f, dt * 3.f); pyaw = yaw; pit += .011f * sinf(s * 8.6f); }
                    else { px = Lerp(c.x0, c.x1, sp); py = Lerp(c.y0, c.y1, sp); pyaw = Lerp(c.yaw0, c.yaw1, e); if (c.kind == 0 && (c.x1 != c.x0 || c.y1 != c.y0) && c.ch == 1 && c.secs >= 8 && c.ex0 > 20) pit += .011f * sinf(sp * c.secs * 1.6f * 8.6f); }
                    g.px = px; g.py = py; g.pa = pyaw; g.pitch = pit; g.lamp = true; g.ex = Lerp(c.ex0, c.ex1, k); g.ey = Lerp(c.ey0, c.ey1, k);
                    if (hd) { hd->bolt = Clamp((k - .30f) / .25f, 0.f, 1.f); hd->open = Clamp((k - .58f) / .38f, 0.f, 1.f); }
                    if (app.screen != S_PLAY) app.go(S_PLAY); app.st = 0; g.flicker = 1; g.lampAnim = 1; snd.muted = true;
                    BeginDrawing(); ClearBackground(BLACK); app.frame(dt);
                    float fa = std::max(f < 9 ? 1.f - f / 9.f : 0.f, f > n - 10 ? (f - (n - 10)) / 9.f : 0.f); if (fa > 0) DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Fade(BLACK, std::min(1.f, fa)));
                    EndDrawing();
                    Image im = LoadImageFromScreen();
                    if (!pipe) { char cmd[600]; snprintf(cmd, sizeof cmd, "ffmpeg -y -loglevel error -f rawvideo -pix_fmt rgba -s %dx%d -r %d -i - -c:v libx264 -preset veryfast -crf 14 -pix_fmt yuv420p \"%s\"", im.width, im.height, fps, argv[2]); pipe = popen(cmd, "w"); printf("trailer: %dx%d @%d\n", im.width, im.height, fps); }
                    fwrite(im.data, 1, (size_t)im.width * im.height * 4, pipe); UnloadImage(im);
                    if (f % 60 == 0) { printf("klip ch%d %d/%d\n", c.ch, f, n); fflush(stdout); }
                }
            }
            if (pipe) pclose(pipe); printf("trailer: bitti\n"); app.video.close(); CloseAudioDevice(); CloseWindow(); return 0;
        }
        if (film) { // tanıtım filmi: kendi kendine yürüyen kamera, sabit adımla kare kare çizilir (yazılım GL'de bile akıcı çıkar)
            const float secs = argc > 3 ? (float)atof(argv[3]) : 100.f; const int fps = argc > 4 ? atoi(argv[4]) : 60; const float dt = 1.f / fps;
            Game& g = app.g; SetRandomSeed(7); g.load(1, 0); g.graveSeen = true; g.lamp = true; g.ex = g.ey = 20.5f; app.go(S_PLAY);
            auto walk = [&](int x, int y) { int c = g.cellAt(x, y); if (c == C_DOOR) { for (auto& d : g.doors) if (d.x == x && d.y == y && (d.key == "kapi_b" || d.key == "kapi_v")) return false; } return y < 32 && (c == C_EMPTY || c == C_DOOR); };
            auto bfs = [&](std::pair<int,int> a, std::pair<int,int> b) { std::vector<std::pair<int,int>> out; std::map<std::pair<int,int>, std::pair<int,int>> prev; std::deque<std::pair<int,int>> q; prev[a] = a; q.push_back(a);
                while (!q.empty()) { auto c = q.front(); q.pop_front(); if (c == b) break; const int D[4][2] = { {1,0},{-1,0},{0,1},{0,-1} };
                    for (auto& d : D) { std::pair<int,int> n{ c.first + d[0], c.second + d[1] }; if (g.inside(n.first, n.second) && !prev.count(n) && walk(n.first, n.second)) { prev[n] = c; q.push_back(n); } } }
                if (!prev.count(b)) return out; for (auto c = b; c != a; c = prev[c]) out.push_back(c); out.push_back(a); std::reverse(out.begin(), out.end()); return out; };
            std::vector<std::pair<int,int>> cells; { // (7,5) çevresinden en uzak ulaşılabilir hücreye kadar: koridorlar, kapılar, odalar
                auto p1 = bfs({ 1, 1 }, { 5, 5 }); cells = p1; auto p2 = bfs({ 5, 5 }, { 7, 5 }); cells.insert(cells.end(), p2.begin() + 1, p2.end());
                std::map<std::pair<int,int>, int> dist; std::deque<std::pair<int,int>> q; std::pair<int,int> far{ 7, 5 }; dist[far] = 0; q.push_back(far);
                while (!q.empty()) { auto c = q.front(); q.pop_front(); if (dist[c] > dist[far]) far = c; const int D[4][2] = { {1,0},{-1,0},{0,1},{0,-1} };
                    for (auto& d : D) { std::pair<int,int> n{ c.first + d[0], c.second + d[1] }; if (g.inside(n.first, n.second) && !dist.count(n) && walk(n.first, n.second)) { dist[n] = dist[c] + 1; q.push_back(n); } } }
                auto p3 = bfs({ 7, 5 }, far); cells.insert(cells.end(), p3.begin() + 1, p3.end()); printf("film: hedef (%d,%d)\n", far.first, far.second); }
            std::vector<Vector2> pts; std::vector<float> cum; for (auto& c : cells) { pts.push_back({ c.first + .5f, c.second + .5f }); cum.push_back(cum.empty() ? 0.f : cum.back() + hypotf(pts.back().x - pts[pts.size() - 2].x, pts.back().y - pts[pts.size() - 2].y)); }
            auto at = [&](float s) { s = Clamp(s, 0.f, cum.back()); size_t i = std::upper_bound(cum.begin(), cum.end(), s) - cum.begin(); if (i == 0) return pts[0]; if (i >= pts.size()) return pts.back(); float k = (s - cum[i - 1]) / std::max(.001f, cum[i] - cum[i - 1]); return Vector2{ Lerp(pts[i - 1].x, pts[i].x, k), Lerp(pts[i - 1].y, pts[i].y, k) }; };
            auto smooth = [&](float s) { Vector2 a{ 0, 0 }; for (float o : { -.45f, -.22f, 0.f, .22f, .45f }) { auto q = at(s + o); a.x += q.x / 5; a.y += q.y / 5; } return a; };
            struct DT { int i; float at; bool done; }; std::vector<DT> dts; for (size_t i = 0; i < g.doors.size(); i++) { const Door& d = g.doors[i]; if (d.key == "kapi_b" || d.key == "main_key" || d.key == "kapi_v") continue; for (size_t k = 0; k < cells.size(); k++) if (cells[k].first == d.x && cells[k].second == d.y) dts.push_back({ (int)i, cum[k] - 1.55f, false }); }
            float s = 0, speed = 0, yaw = g.pa, pause = 0; FILE* pipe = nullptr; const int total = (int)(secs * fps); double t0 = GetTime();
            for (int f = 0; f < total && !WindowShouldClose(); f++) {
                float t = f * dt; if (app.screen != S_PLAY) app.go(S_PLAY);
                for (auto& d : dts) if (!d.done && s >= d.at) { d.done = true; pause = 3.6f; g.startDoor(g.doors[d.i], 0); printf("EVENT door %.2f\n", t); }
                bool walking = t > 5.5f && pause <= 0; if (pause > 0) pause -= dt;
                speed += ((walking ? 1.45f : 0.f) - speed) * std::min(1.f, dt * 2.2f); s += speed * dt;
                Vector2 pos = smooth(s), ahead = at(s + 1.4f), cur = at(s); float target = atan2f(ahead.y - cur.y, ahead.x - cur.x);
                if (t < 5.5f) target += .95f * sinf(t * .6f); if (pause > 0) for (auto& d : dts) if (d.done && g.doors[d.i].anim) target = atan2f(g.doors[d.i].y + .5f - pos.y, g.doors[d.i].x + .5f - pos.x);
                yaw += angDiff(target, yaw) * std::min(1.f, dt * 3.2f);
                g.px = pos.x; g.py = pos.y; g.pa = yaw; g.lamp = true; g.ex = g.ey = 20.5f; g.pitch = -.03f + .011f * sinf(s * 8.6f) * (speed / 1.45f) + (t < 5.5f ? .025f * sinf(t * .8f) : 0.f);
                app.st = 0; g.flicker = 1; g.lampAnim = 1; snd.muted = true;
                BeginDrawing(); ClearBackground(BLACK); app.frame(dt); EndDrawing();
                Image im = LoadImageFromScreen();
                if (!pipe) { char cmd[600]; snprintf(cmd, sizeof cmd, "ffmpeg -y -loglevel error -f rawvideo -pix_fmt rgba -s %dx%d -r %d -i - -c:v libx264 -preset veryfast -crf 19 -pix_fmt yuv420p \"%s\"", im.width, im.height, fps, argv[2]); pipe = popen(cmd, "w"); printf("film: %dx%d @%d\n", im.width, im.height, fps); }
                fwrite(im.data, 1, (size_t)im.width * im.height * 4, pipe); UnloadImage(im);
                if (f % 120 == 0) { printf("film %d/%d  %.2f s/kare\n", f, total, (GetTime() - t0) / (f + 1)); fflush(stdout); }
            }
            if (pipe) pclose(pipe); printf("film: bitti, yol uzunluğu %.1f hücre\n", cum.empty() ? 0.f : cum.back()); app.video.close(); CloseAudioDevice(); CloseWindow(); return 0;
        }
        int frame = 0;
        while (!WindowShouldClose() && !app.quit) {
            float dt = std::min(GetFrameTime(), .05f);
            if (!shots.empty()) { // otomatik ekran görüntüsü turu
                dt = 1 / 30.f; static int from = getenv("GDE_FROM") ? atoi(getenv("GDE_FROM")) : 0; int s = frame / 40 + from, f = frame % 40;
                if (f == 0) {
                    app.video.close(); Game& g = app.g;
                    if (s == 0) app.go(S_MENU);
                    auto view = [&](float x, float y, float tx, float ty, bool lamp = true) { g.px = x; g.py = y; g.pa = atan2f(ty - y, tx - x); g.lamp = lamp; g.graveSeen = true; g.ex = 1.5f; g.ey = 1.5f; app.go(S_PLAY); };
                    auto front = [&](int cx, int cy) { // furniture'un önündeki boş hücre
                        const int d[4][2] = { {0,1},{1,0},{0,-1},{-1,0} };
                        for (auto& q : d) if (g.cellAt(cx + q[0], cy + q[1]) == C_EMPTY) { view(cx + .5f + q[0] * 1.15f, cy + .5f + q[1] * 1.15f, cx + .5f, cy + .5f); return; }
                        view(cx + .5f, cy + 1.5f, cx + .5f, cy + .5f); };
                    bool cs = s >= 110 && s < 300;
                    if (cs) {
                        static const vector<std::pair<string, int>> CS = { {"intro",1},{"intro",2},{"intro",3},{"intro",4},{"intro",6},{"intro",7},
                            {"ch1To2",0},{"ch1To2",1},{"ch1To2",2},{"ch2To3",0},{"ch2To3",1},{"ch2To3",2},{"ch2To3",3},{"ch3To4",0},{"ch3To4",1},{"ch3To4",2},
                            {"ch4To5",0},{"ch4To5",1},{"ch4To5",2},{"end_two",0},{"end_two",1},{"end_two",2},{"end_greed",3},{"endLose",0},{"endLose",1},{"endLose",2} };
                        int ix = s - 110; if (ix >= (int)CS.size()) break;
                        string k = CS[ix].first; vector<string> pg = k == "intro" ? vector<string>{} : TList(k); app.scene(k, pg, "", [] {}); app.ci = CS[ix].second; app.st = 1.2f;
                    }
                    bool chs = s >= 300 && s < 310;
                    if (chs) {
                        int ch = s - 299; g.load(ch, 0); float bx = g.px, by = g.py, bd = -1, ba = 0;
                        for (int i = 0; i < 24; i++) { float a = i * PI / 12, d = 0; while (d < 16 && !g.solid(bx + cosf(a) * d, by + sinf(a) * d)) d += .25f; if (d > bd) { bd = d; ba = a; } }
                        view(bx, by, bx + cosf(ba) * 5, by + sinf(ba) * 5); g.ex = 1.5f; g.ey = 1.5f;
                    }
                    if (s == 1) { g.load(1, 0); g.lamp = true; g.ex = 1.5f; g.ey = 5.5f; app.go(S_PLAY); }
                    if (s == 2) { g.load(1, 0); g.px = 5.5f; g.py = 1.5f; g.pa = PI * .8f; g.lamp = true; app.go(S_PLAY); }
                    if (s == 3 || s == 4 || s == 5 || s == 6) { g.load(1, 0); int k = s - 3; if (k >= (int)g.search.size()) k = 0; front(g.search[k].x, g.search[k].y); if (s == 4) { g.search[k].opened = true; g.search[k].open = 1; } }
                    if (s == 7) { g.load(1, 0); g.hidden = 0; g.px = g.hides[0].x + .5f; g.py = g.hides[0].y + .5f; g.pa = PI / 2; app.go(S_PLAY); }
                    if (s == 8) { g.load(3, 0); g.lamp = true; app.go(S_PLAY); }
                    if (s == 9) { g.load(3, 0); view(8.5f, 8.6f, 8.5f, 11.5f); }
                    if (s == 10) { g.load(3, 0); view(34.5f, 30.6f, 34.5f, 33.5f); }
                    if (s == 11) { g.load(4, 0); g.lamp = true; app.go(S_PLAY); }
                    if (s == 12) { g.load(4, 0); view(33.5f, 29.4f, 33.5f, 32.5f); }
                    if (s == 13) { g.load(5, 0); g.lamp = true; app.go(S_PLAY); }
                    if (s == 14) { g.load(5, 0); view(16.5f, 18.5f, 16.5f, 15.5f); }
                    if (s == 15) { g.load(3, 0); g.choice = CH_MAN; g.choiceProp = 0; app.go(S_CHOICE); }
                    if (s == 16) { app.endCard = END_PEACE; app.go(S_ENDCARD); }
                    if (s == 17) { app.go(S_ENDINGS); }
                    if (s == 18) { app.go(S_ACH); }
                    if (s == 19) { app.go(S_CHAPTERS); }
                    if (s == 20 || s == 21) { app.startRobalien(true); }
                    if (s == 23) { g.load(1, 0); g.lamp = true; g.ex = 31.5f; g.ey = 31.5f; app.go(S_PLAY); }
                    if (s == 24) { g.load(1, 0); view(30.5f, 16.3f, 30.5f, 14.5f); }
                    if (s == 25) { g.load(1, 0); view(3.3f, 53.5f, 1.5f, 53.5f); }
                    if (s == 26) { g.load(1, 0); view(3.0f, 53.5f, 14.f, 53.5f); }
                    if (s == 27) { g.load(1, 0); view(33.5f, 29.4f, 33.5f, 31.5f); }
                    if (s == 28) { g.load(1, 0); view(33.5f, 33.0f, 30.5f, 35.5f); }
                    auto doorShot = [&](int ch, const char* key, float vx, float vy, float bolt, float open) { g.load(ch, 0); for (auto& d : g.doors) if (d.key == key) { d.bolt = bolt; d.open = open; view(vx, vy, d.x + .5f, d.y + .5f); g.ex = 20.5f; g.ey = 20.5f; } };
                    if (s == 29) doorShot(1, "main_key", 1.5f, 2.3f, 0, 0);
                    if (s == 30) doorShot(1, "main_key", 1.5f, 2.3f, .55f, 0);
                    if (s == 31) doorShot(1, "main_key", 1.5f, 2.3f, 1, .6f);
                    if (s == 32) doorShot(1, "kapi_v", 33.5f, 29.3f, 0, 0);
                    if (s == 33) doorShot(1, "kapi_a", 8.5f, 18.3f, 0, 0);
                    if (s == 34) doorShot(2, "gate_key", 17.5f, 29.0f, 0, 0);
                    if (s == 35) doorShot(1, "kapi_v", 33.5f, 29.3f, 1, .7f);
                    if (s == 22) { g.load(2, 0); g.px = 9.3f; g.py = 10.6f; g.pa = atan2f(11.5f - g.py, 10.5f - g.px); g.lamp = true; g.pitch = -.2f; g.graveSeen = true; g.ex = 25.5f; g.ey = 25.5f; app.go(S_PLAY); }
                    if (s == 97) { g.load(1, 0); for (auto& d : g.doors) if (d.key == "main_key") { d.bolt = 1; d.open = 1; d.unlocked = true; } view(1.5f, 2.6f, 1.5f, .5f); g.ex = 20.5f; g.ey = 20.5f;  }
                    if (s == 100) { g.load(9, 0); view(g.px, g.py, g.px + 6.f, g.py); }
                    if (s == 101) { g.load(10, 0); view(22.5f, 6.5f, 22.5f, 14.f); g.lamp = true; }
                    if (s == 98) { g.load(6, 0); view(20.5f, 14.5f, 28.f, 14.5f); g.ex = 5.5f; g.ey = 2.5f; }
                    if (s == 99) { g.load(7, 0); view(g.px, g.py, g.px + 4.f, g.py); }
                    if (s == 95) { g.load(3, 0); view(31.5f, 6.5f, 31.5f, 12.5f); g.ex = 5.5f; g.ey = 80.5f; } else
                    if (s > 101 && !cs && !chs) break; else if (s >= 96) {} else
                    if (s >= 90) { // kullanıcının gösterdiği kapı: farklı açılardan (kapi_a çevresi)
                        const float V[4][4] = { {4.6f,5.5f,6.5f,5.5f}, {4.2f,5.2f,6.5f,5.5f}, {8.6f,5.5f,6.5f,5.5f}, {7.5f,7.5f,6.5f,5.5f} };
                        if (s - 90 >= 4) break; g.load(1, 0); const float* v = V[s - 90]; view(v[0], v[1], v[2], v[3]); g.ex = 20.5f; g.ey = 20.5f;
                    } else
                    if (s >= 70) { // 1. bölüm kapıları açık: iki taraftan bakış (dönüş/menteşe yönü kontrolü)
                        int idx = (s - 70) / 2, side = (s - 70) % 2; g.load(1, 0); if (idx >= 3) break;
                        Door& d = g.doors[idx]; int f = g.doorFacing(d); d.bolt = 1; d.open = .75f; printf("OPEN %s (%d,%d) face=%d side=%d\n", d.key.c_str(), d.x, d.y, f, side);
                        float sg = side ? -1.f : 1.f, ox = .35f; bool ns = f < 2; float cx = d.x + .5f + (ns ? ox : sg * 1.7f), cy = d.y + .5f + (ns ? sg * 1.7f : ox);
                        view(cx, cy, d.x + .5f, d.y + .5f); g.ex = 20.5f; g.ey = 20.5f;
                    } else
                    if (s >= 40 && s < 70) { // tüm kapılar: açık taraftan, yandan açıyla
                        int idx = s - 40, found = 0;
                        for (int ch = 1; ch <= 5 && !found; ch++) { g.load(ch, 0); if (idx < (int)g.doors.size()) { const Door& d = g.doors[idx]; found = 1; printf("DOOR ch%d %s (%d,%d) face=%d\n", ch, d.key.c_str(), d.x, d.y, g.doorFacing(d));
                            const int q[4][2] = { {0,1},{1,0},{0,-1},{-1,0} }; for (auto& v : q) if (!g.solidBlk(d.x + v[0], d.y + v[1])) { view(d.x + .5f + v[0] * 1.2f - v[1] * .45f, d.y + .5f + v[1] * 1.2f + v[0] * .45f, d.x + .5f, d.y + .5f); break; } g.ex = 1.5f; g.ey = 1.5f; }
                            else idx -= (int)g.doors.size(); }
                        if (!found) break;
                    }
                    if (s >= 36 && s < 40) break;
                }
                if (app.screen == S_PLAY) { app.st = 0; app.g.flicker = 1; app.g.lampAnim = app.g.lamp ? 1 : 0; }
                if (app.screen == S_DEATH) app.st = .5f;
                if (app.screen == S_DISCLAIMER) app.st = s == 19 ? 3.0f : 12.0f;
                if (app.screen == S_GRAVE) { app.g.lampAnim = s == 22 || s == 23 ? 1 : 0; app.g.flicker = 1; } if (app.screen == S_GRAVE) app.st = s == 22 ? 1.9f : s == 23 ? 3.0f : s == 24 ? 4.1f : 4.9f;
                if (s == 96) { if (f == 0) { app.startRobalien(true); app.robo.waveT = 0; app.robo.wave = 2; } if (app.screen == S_ROBALIEN) { app.robo.intro = false; if (f == 36 && !app.robo.bots.empty()) { auto& b = app.robo.bots[0]; app.robo.g.pa = atan2f(b.y - app.robo.g.py, b.x - app.robo.g.px); } if (f == 37) app.robo.fire(); } }
                BeginDrawing(); ClearBackground(BLACK); app.frame(dt); EndDrawing();
                if (f >= 30 && f < 38) { static double acc; static int n; acc += GetFrameTime(); if (++n == 8) { printf("BENCH shot%d %.1f ms\n", s, acc / 8 * 1000); fflush(stdout); acc = 0; n = 0; } }
                if (f == 38) { Image im = LoadImageFromScreen(); ExportImage(im, (shots + "/shot" + std::to_string(s) + ".png").c_str()); UnloadImage(im); }
                frame++; continue;
            }
            snd.update(dt);
            BeginDrawing(); ClearBackground(BLACK); app.frame(dt); EndDrawing();
        }
        app.video.close(); cfg.save();
    }
    CloseAudioDevice(); CloseWindow();
    return 0;
}
