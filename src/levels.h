// Yeni bölümler: orman (3), terk edilmiş köy (4), Gulyabani'nin ini (5).
// Haritalar sabit tohumla kurulur; her oyunda aynıdır. game.h içinden dahil edilir.
#pragma once

struct Rng { unsigned s; int next(int n) { s = s * 1103515245u + 12345u; return (int)((s >> 16) % (unsigned)n); } };

struct LevelBuilder {
    Game& g; Rng rng;
    void init(int w, int h, char fill) { g.W = w; g.H = h; g.map.assign(h, string(w, fill)); }
    void set(int x, int y, char c) { if (x >= 0 && y >= 0 && x < g.W && y < g.H) g.map[y][x] = c; }
    char get(int x, int y) const { return x >= 0 && y >= 0 && x < g.W && y < g.H ? g.map[y][x] : '1'; }
    void rect(int x0, int y0, int x1, int y1, char c) { for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) set(x, y, c); }
    void disk(int cx, int cy, float r, char c) { for (int y = cy - (int)r - 1; y <= cy + (int)r + 1; y++) for (int x = cx - (int)r - 1; x <= cx + (int)r + 1; x++) if (hypotf((float)(x - cx), (float)(y - cy)) <= r) set(x, y, c); }
    void path(int x0, int y0, int x1, int y1) { // 2 hücre genişliğinde dolambaçlı patika
        int x = x0, y = y0;
        while (x != x1 || y != y1) {
            rect(x, y, x + 1, y + 1, '0');
            bool hx = x != x1 && (y == y1 || rng.next(abs(x1 - x) + abs(y1 - y)) < abs(x1 - x));
            if (hx) x += x1 > x ? 1 : -1; else y += y1 > y ? 1 : -1;
        }
        rect(x, y, x + 1, y + 1, '0');
    }
    void search(int x, int y, int type, int facing, vector<ItemDef> items = {}) { set(x, y, '0'); SearchObj o; o.x = x; o.y = y; o.type = type; o.facing = facing; o.items = items; g.search.push_back(o); }
    void hide(int x, int y, int type, int facing) { set(x, y, '0'); g.hides.push_back({ x, y, type, facing }); }
    void prop(int x, int y, int type, int facing = 1) { set(x, y, '0'); g.props.push_back({ x, y, type, facing }); }
    void note(int x, int y) { g.notes.push_back({ x + .5f, y + .5f }); }
    // Eşyaların bir kısmını gaz yağıyla doldurur, verilenleri rastgele dağıtır.
    void scatter(vector<ItemDef> special, int oil) {
        vector<int> free; for (int i = 0; i < (int)g.search.size(); i++) if (g.search[i].items.empty()) free.push_back(i);
        auto take = [&]() { int k = GetRandomValue(0, (int)free.size() - 1), i = free[k]; free.erase(free.begin() + k); return i; };
        for (auto& it : special) if (!free.empty()) g.search[take()].items = { it };
        for (int i = 0; i < oil && !free.empty(); i++) g.search[take()].items = { ItemDef{ "battery", "", "" } };
    }
    void patrolGrid(int step) {
        for (int y = 3; y < g.H - 2; y += step) for (int x = 3; x < g.W - 2; x += step)
            for (int r = 0; r < 3; r++) { int qx = x + rng.next(3) - 1, qy = y + rng.next(3) - 1; if (g.openSpot(qx + .5f, qy + .5f, .1f)) { g.patrol.push_back({ qx + .5f, qy + .5f }); break; } }
    }
};

// 3. bölüm — orman: üç yol fenerini yak; yakmadan güneydeki karanlığa girilemez, kapı yok.
static void buildForest(Game& g) {
    LevelBuilder b{ g, { 7771u } };
    b.init(64, 64, 't');
    auto S = [](int v) { return (int)(v * 1.4545f + .5f); };
    // sık ağaçlık: boşluklar dolaşmaya izin verir
    for (int y = 2; y < 62; y++) for (int x = 2; x < 62; x++) if (b.rng.next(100) < 60) b.set(x, y, '0');
    b.rect(0, 0, 63, 1, '1'); b.rect(0, 62, 63, 63, '1'); b.rect(0, 0, 1, 63, '1'); b.rect(62, 0, 63, 63, '1');
    const int P[][2] = { {21,3}, {8,11}, {34,16}, {11,32}, {33,33}, {36,5}, {22,21}, {6,23}, {22,39} };
    const int L[][2] = { {0,1}, {0,2}, {0,6}, {1,7}, {2,6}, {6,3}, {6,4}, {7,3}, {4,8}, {3,8}, {2,5} };
    for (auto& l : L) b.path(S(P[l[0]][0]), S(P[l[0]][1]), S(P[l[1]][0]), S(P[l[1]][1]));
    for (auto& p : P) b.disk(S(p[0]), S(p[1]), 3.3f, '0');
    b.path(S(22), S(39), S(22), 61);
    g.px = S(21) + .5f; g.py = S(3) + .5f; g.pa = PI / 2; g.ex = S(22) + .5f; g.ey = S(32) + .5f;
    b.prop(S(8), S(11), PR_LANTERN); b.prop(S(34), S(16), PR_LANTERN); b.prop(S(11), S(32), PR_LANTERN);
    b.prop(S(34), S(33), PR_MAN, 3); b.prop(S(38), S(4), PR_POD, 1);
    b.prop(S(20), S(21), PR_CART); b.prop(S(5), S(22), PR_STONE); b.prop(S(24), S(37), PR_STONE);
    b.search(S(10), S(12), FUR_CHEST, 1); b.search(S(36), S(18), FUR_CHEST, 3); b.search(S(9), S(34), FUR_CHEST, 2); b.search(S(31), S(31), FUR_CHEST, 1);
    b.search(S(24), S(20), FUR_CHEST, 3); b.search(S(5), S(25), FUR_CHEST, 1); b.search(S(17), S(4), FUR_CHEST, 2); b.search(S(38), S(30), FUR_CHEST, 0);
    b.search(S(28), S(10), FUR_CHEST, 1); b.search(S(14), S(20), FUR_CHEST, 2); b.search(S(30), S(24), FUR_CHEST, 3); b.search(S(16), S(28), FUR_CHEST, 0);
    const int H[][3] = { {14,9,1},{27,8,2},{7,17,1},{29,17,3},{18,24,0},{27,26,1},{15,36,0},{30,37,3},{12,27,2},{37,23,1},{22,13,0},{9,5,1},{33,10,2},{35,28,3},{20,31,1},{26,34,0} };
    for (auto& h : H) b.hide(S(h[0]), S(h[1]), FUR_BUSH, h[2]);
    b.note(S(23), S(4)); b.note(S(7), S(24)); b.note(S(32), S(35));
    b.scatter({ ItemDef{ "amulet_a", "", "" }, ItemDef{ "flint", "", "" }, ItemDef{ "tinder", "", "" } }, 6);
    // çıkış kapısı yok: yol güneyde karanlığa uzanır (üç fener yanınca açılır)
    b.patrolGrid(7);
}

// 4. bölüm — terk edilmiş köy: mahzen anahtarının iki yarısını bul.
static void buildVillage(Game& g) {
    LevelBuilder b{ g, { 4242u } };
    b.init(40, 38, '0');
    b.rect(0, 0, 39, 0, '1'); b.rect(0, 37, 39, 37, '1'); b.rect(0, 0, 0, 37, '1'); b.rect(39, 0, 39, 37, '1');
    // Damı çökmüş evler: dört duvar, iki gedik
    auto house = [&](int x0, int y0, int x1, int y1, int d1x, int d1y, int d2x, int d2y) {
        b.rect(x0, y0, x1, y1, '1'); b.rect(x0 + 1, y0 + 1, x1 - 1, y1 - 1, '0'); b.set(d1x, d1y, '0');
        (void)d2x; (void)d2y; // tek kapı; ikinci gedik duvar
        g.doors.push_back({ d1x, d1y, "vd", "EV KAPISI", "" });
        if ((int)g.roof.size() != g.W * g.H) g.roof.assign(g.W * g.H, 0);
        for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) g.roof[y * g.W + x] = 1;
    };
    house(3, 4, 11, 11, 11, 8, 7, 11);        // A
    house(16, 4, 24, 10, 20, 10, 16, 7);      // B
    house(29, 4, 36, 12, 29, 9, 33, 12);      // C
    house(3, 16, 10, 24, 10, 20, 6, 16);      // D
    house(15, 16, 24, 23, 19, 16, 20, 23);    // E: meydan evi
    house(29, 17, 36, 25, 29, 21, 32, 17);    // F
    house(5, 28, 14, 34, 14, 31, 9, 28);      // G
    house(26, 29, 35, 34, 26, 31, 31, 29);    // H: muhtar evi
    // eşyalar duvar dibinde, odaya bakar (0 kuzey, 1 güney, 2 doğu, 3 batı)
    b.search(5, 5, FUR_CABINET, 1); b.search(4, 9, FUR_DRAWER, 2);
    b.search(22, 5, FUR_CABINET, 1); b.search(23, 8, FUR_DRAWER, 3);
    b.search(31, 5, FUR_DRAWER, 1); b.search(35, 8, FUR_CABINET, 3);
    b.search(4, 22, FUR_CABINET, 2); b.search(8, 23, FUR_DRAWER, 0);
    b.search(16, 18, FUR_DRAWER, 2); b.search(23, 21, FUR_CABINET, 3);
    b.search(35, 23, FUR_DRAWER, 3); b.search(31, 24, FUR_CABINET, 0);
    b.search(6, 33, FUR_CABINET, 0); b.search(13, 29, FUR_DRAWER, 3);
    b.search(34, 30, FUR_CABINET, 3);
    b.hide(9, 5, FUR_WARDROBE, 1); b.hide(18, 5, FUR_LOCKER, 1); b.hide(34, 5, FUR_WARDROBE, 1); b.hide(4, 18, FUR_WARDROBE, 2);
    b.hide(22, 17, FUR_WARDROBE, 1); b.hide(34, 18, FUR_LOCKER, 1); b.hide(8, 29, FUR_WARDROBE, 1); b.hide(30, 33, FUR_LOCKER, 0);
    b.hide(13, 13, FUR_BUSH, 1); b.hide(26, 14, FUR_BUSH, 2); b.hide(18, 28, FUR_BUSH, 0); b.hide(37, 27, FUR_BUSH, 3); b.hide(2, 26, FUR_BUSH, 2);
    b.prop(33, 32, PR_GOLD, 0);
    b.prop(20, 13, PR_WELL); b.prop(25, 26, PR_CART); b.prop(12, 25, PR_CART);
    const int ST[][2] = { {14,3},{26,3},{13,18},{27,12},{2,13},{37,15},{23,28},{16,35},{37,36},{2,36} };
    for (auto& s : ST) b.prop(s[0], s[1], PR_STONE);
    const int TR[][2] = { {2,2},{13,2},{27,2},{37,2},{37,13},{12,14},{27,15},{2,30},{17,31},{23,35},{37,33},{25,19},{13,22},{1,8},{38,19} };
    for (auto& t : TR) b.set(t[0], t[1], 't');
    b.note(6, 7); b.note(19, 19); b.note(29, 31);
    b.scatter({ ItemDef{ "half_a", "", "" }, ItemDef{ "half_b", "", "" }, ItemDef{ "amulet_b", "", "" }, ItemDef{ "amulet_c", "", "" } }, 6);
    g.px = 20.5f; g.py = 2.5f; g.pa = PI / 2; g.ex = 20.5f; g.ey = 26.5f;
    // çıkış: güneydeki mahzen kapısı
    b.set(20, 37, '0'); g.doors.push_back({ 20, 37, "halves", "", "" });
    b.patrolGrid(5);
}

// 5. bölüm — Gulyabani'nin ini: üç mangalı yak, tabut odasına gir.
static void buildLair(Game& g) {
    LevelBuilder b{ g, { 1876u } };
    const int W = 33, H = 31;
    b.init(W, H, '1');
    // labirent: derinlemesine kazı, sonra döngüler açılır
    vector<int> st{ 1 * W + 1 }; b.set(1, 1, '0');
    while (!st.empty()) {
        int c = st.back(), x = c % W, y = c / W; int opt[4], n = 0; const int D[4][2] = { {2,0},{-2,0},{0,2},{0,-2} };
        for (int i = 0; i < 4; i++) { int nx = x + D[i][0], ny = y + D[i][1]; if (nx > 0 && ny > 0 && nx < W - 1 && ny < H - 1 && b.get(nx, ny) == '1') opt[n++] = i; }
        if (!n) { st.pop_back(); continue; }
        int i = opt[b.rng.next(n)]; b.set(x + D[i][0] / 2, y + D[i][1] / 2, '0'); b.set(x + D[i][0], y + D[i][1], '0'); st.push_back((y + D[i][1]) * W + x + D[i][0]);
    }
    for (int y = 2; y < H - 2; y++) for (int x = 2; x < W - 2; x++)
        if (b.get(x, y) == '1' && b.rng.next(100) < 17 && ((b.get(x - 1, y) == '0' && b.get(x + 1, y) == '0' && b.get(x, y - 1) == '1' && b.get(x, y + 1) == '1') || (b.get(x, y - 1) == '0' && b.get(x, y + 1) == '0' && b.get(x - 1, y) == '1' && b.get(x + 1, y) == '1'))) b.set(x, y, '0');
    // köşe odaları
    b.rect(1, 1, 5, 4, '0'); b.rect(27, 1, 31, 5, '0'); b.rect(1, 24, 6, 28, '0'); b.rect(27, 24, 31, 28, '0');
    // tabut odası: duvarla çevrili, tek kapılı
    b.rect(11, 11, 21, 19, '0'); b.rect(12, 12, 20, 18, '1'); b.rect(13, 13, 19, 17, '0');
    b.set(16, 12, '0'); g.doors.push_back({ 16, 12, "braziers", "", "" });
    b.prop(16, 15, PR_COFFIN, 0);
    b.prop(13, 13, PR_CANDLES); b.prop(19, 13, PR_CANDLES); b.prop(13, 17, PR_CANDLES); b.prop(19, 17, PR_CANDLES);
    b.prop(29, 2, PR_BRAZIER); b.prop(2, 26, PR_BRAZIER); b.prop(29, 26, PR_BRAZIER);
    // çıkış merdiveni
    b.set(15, H - 2, '0'); b.set(15, H - 3, '0'); b.set(15, H - 1, '0'); g.doors.push_back({ 15, H - 1, "exit5", "", "" });
    // eşyalar: koridora bakan duvar nişlerine
    auto niche = [&](int tx, int ty, bool isHide, int type) {
        for (int r = 0; r < 8; r++) for (int dy = -r; dy <= r; dy++) for (int dx = -r; dx <= r; dx++) {
            int x = tx + dx, y = ty + dy; if (x < 1 || y < 1 || x >= W - 1 || y >= H - 1 || b.get(x, y) != '1') continue;
            if (x >= 10 && x <= 22 && y >= 10 && y <= 20) continue;
            const int D[4][2] = { {0,-1},{0,1},{1,0},{-1,0} };
            int open = 0, face = -1; for (int f = 0; f < 4; f++) if (b.get(x + D[f][0], y + D[f][1]) == '0') { open++; face = f; }
            bool near = false; for (auto& o : g.search) near |= abs(o.x - x) + abs(o.y - y) < 4; for (auto& h : g.hides) near |= abs(h.x - x) + abs(h.y - y) < 4;
            if (open != 1 || near) continue;
            if (isHide) g.hides.push_back({ x, y, type, face }); else { SearchObj o; o.x = x; o.y = y; o.type = type; o.facing = face; g.search.push_back(o); }
            return;
        }
    };
    const int S[][2] = { {5,7},{16,4},{26,7},{4,15},{28,15},{8,22},{16,25},{24,22},{22,5} };
    for (int i = 0; i < 9; i++) niche(S[i][0], S[i][1], false, i % 2 ? FUR_CABINET : FUR_DRAWER);
    const int Hd[][2] = { {9,3},{23,10},{7,12},{25,19},{10,25},{22,27},{16,8},{3,20} };
    for (int i = 0; i < 8; i++) niche(Hd[i][0], Hd[i][1], true, i % 2 ? FUR_LOCKER : FUR_WARDROBE);
    b.note(3, 3); b.note(29, 27);
    b.scatter({}, 7);
    g.px = 1.5f; g.py = 1.5f; g.pa = PI / 4; g.ex = 15.5f; g.ey = 27.5f;
    b.patrolGrid(5);
}

// 6–10. bölümler — her biri farklı ortam: kilise, maden, hastane, buz mağarası, kalp odası.
static void buildTier(Game& g, int ch) {
    const int k = ch - 5;                         // 1..5
    LevelBuilder b{ g, { (unsigned)(9100 + ch * 137) } };
    int W = 41, H = 29; int need = ch <= 6 ? 3 : ch <= 8 ? 4 : 5;
    vector<std::pair<int,int>> BR;                // mangal yerleri
    int exX = 0, exY = 0;                         // çıkış kapısı (sınırda)
    float sx = 1.5f, sy = 1.5f, ex0 = 10.5f, ey0 = 10.5f;
    auto nearestOpen = [&](int tx, int ty) { for (int r = 0; r < 40; r++) for (int dy = -r; dy <= r; dy++) for (int dx = -r; dx <= r; dx++) { int x = tx + dx, y = ty + dy; if (x > 1 && y > 1 && x < W - 2 && y < H - 2 && b.get(x, y) == '0') return std::make_pair(x, y); } return std::make_pair(tx, ty); };
    if (ch == 6) {                                // YIKIK KİLİSE: nef, sütunlar, yan şapeller
        W = 41; H = 29; b.init(W, H, '1');
        b.rect(7, 10, 33, 18, '0');
        for (int x = 10; x <= 30; x += 3) { b.set(x, 12, '1'); b.set(x, 16, '1'); }
        b.rect(1, 12, 6, 16, '0'); b.rect(34, 11, 39, 17, '0');
        for (int i = 0; i < 3; i++) { int x0 = 4 + i * 12; b.rect(x0, 2, x0 + 8, 7, '0'); b.rect(x0 + 4, 8, x0 + 4, 9, '0'); b.rect(x0, 21, x0 + 8, 26, '0'); b.rect(x0 + 4, 19, x0 + 4, 20, '0'); }
        b.prop(36, 14, PR_CANDLES); b.prop(3, 13, PR_CANDLES); b.prop(3, 15, PR_CANDLES);
        for (int x = 12; x <= 28; x += 8) { b.prop(x, 14, PR_CANDLES); }
        BR = { {8, 4}, {20, 4}, {32, 4} }; exX = W - 1; exY = 14; sx = 3.5f; sy = 14.5f; ex0 = 20.5f; ey0 = 24.5f;
    } else if (ch == 7) {                         // KÖMÜR MADENİ: dolambaçlı, düzensiz galeriler
        W = 47; H = 35; b.init(W, H, '1');
        auto carve = [&](int x, int y) { for (int dy = -1; dy <= 1; dy++) for (int dx = -1; dx <= 1; dx++) if (x + dx > 1 && y + dy > 1 && x + dx < W - 2 && y + dy < H - 2 && (abs(dx) + abs(dy) < 2 || b.rng.next(100) < 40)) b.set(x + dx, y + dy, '0'); };
        int cx = 3, cy = H / 2; carve(cx, cy);
        vector<std::pair<int,int>> pts; pts.push_back({ cx, cy });
        for (int w = 0; w < 22; w++) {
            auto st = pts[b.rng.next((int)pts.size())]; int x = st.first, y = st.second; int dir = b.rng.next(4);
            const int D[4][2] = { {1,0},{-1,0},{0,1},{0,-1} };
            for (int i = 0; i < 70; i++) { if (b.rng.next(100) < 22) dir = b.rng.next(4); x = Clamp(x + D[dir][0], 3, W - 4); y = Clamp(y + D[dir][1], 3, H - 4); carve(x, y); if (i % 9 == 0) pts.push_back({ x, y }); }
        }
        BR = { nearestOpen(W - 5, 4), nearestOpen(W - 5, H - 5), nearestOpen(W / 2, 4), nearestOpen(W / 2, H - 5) };
        auto E = nearestOpen(W - 4, H / 2);
        for (auto& q : BR) b.path(q.first, q.second, 3, H / 2);
        b.path(E.first, E.second, 3, H / 2); b.path(E.first, E.second, W - 2, E.second);
        exX = W - 1; exY = E.second; sx = 3.5f; sy = H / 2 + .5f; ex0 = W / 2 + .5f; ey0 = H / 2 + .5f;
    } else if (ch == 8) {                         // TERK EDİLMİŞ HASTANE: koridorlar ve odalar
        W = 45; H = 33; b.init(W, H, '1');
        b.rect(2, 9, W - 3, 10, '0'); b.rect(2, 22, W - 3, 23, '0'); b.rect(2, 9, 3, 23, '0'); b.rect(W - 4, 9, W - 3, 23, '0'); b.rect(W / 2, 9, W / 2 + 1, 23, '0');
        for (int i = 0; i < 5; i++) { int x0 = 3 + i * 8; b.rect(x0, 2, x0 + 6, 7, '0'); b.rect(x0 + 3, 8, x0 + 3, 8, '0'); b.rect(x0, 25, x0 + 6, 30, '0'); b.rect(x0 + 3, 24, x0 + 3, 24, '0'); }
        b.rect(6, 12, 18, 20, '0'); b.rect(12, 11, 12, 11, '0'); b.rect(26, 12, 38, 20, '0'); b.rect(32, 21, 32, 21, '0');
        for (int x = 8; x <= 16; x += 4) { b.prop(x, 14, PR_CANDLES); b.prop(x, 18, PR_CANDLES); }
        BR = { {6, 4}, {38, 4}, {6, 28}, {38, 28}, {32, 16} }; exX = W - 1; exY = 22; b.rect(W - 2, 22, W - 2, 23, '0');
        sx = 2.5f; sy = 9.5f; ex0 = 22.5f; ey0 = 22.5f;
    } else if (ch == 9) {                         // BUZ MAĞARASI: geniş açık mağara, buz sütunları
        W = 51; H = 37; b.init(W, H, '1');
        for (int y = 2; y < H - 2; y++) for (int x = 2; x < W - 2; x++) b.set(x, y, b.rng.next(100) < 40 ? '1' : '0');
        for (int it = 0; it < 4; it++) { vector<string> m; for (int y = 0; y < H; y++) { string r; for (int x = 0; x < W; x++) r += b.get(x, y); m.push_back(r); }
            for (int y = 2; y < H - 2; y++) for (int x = 2; x < W - 2; x++) { int n = 0; for (int dy = -1; dy <= 1; dy++) for (int dx = -1; dx <= 1; dx++) if (m[y + dy][x + dx] == '1') n++; b.set(x, y, n >= 5 ? '1' : '0'); } }
        BR = { nearestOpen(6, 5), nearestOpen(W - 7, 5), nearestOpen(6, H - 6), nearestOpen(W - 7, H - 6), nearestOpen(W / 2, H / 2) };
        auto S0 = nearestOpen(3, H / 2), E = nearestOpen(W - 4, H / 2);
        for (auto& q : BR) { b.path(q.first, q.second, S0.first, S0.second); b.path(q.first, q.second, E.first, E.second); }
        b.path(E.first, E.second, W - 2, E.second); b.disk(S0.first, S0.second, 2.5f, '0');
        exX = W - 1; exY = E.second; sx = S0.first + .5f; sy = S0.second + .5f; ex0 = W / 2 + .5f; ey0 = H / 2 + .5f;
    } else {                                      // KALP ODASI: eş merkezli halkalar, ortada kalp
        W = 45; H = 45; b.init(W, H, '1');
        int cx = 22, cy = 22; auto dist = [&](int x, int y) { return sqrtf((float)((x - cx) * (x - cx) + (y - cy) * (y - cy))); };
        for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) if (dist(x, y) < 20.5f) b.set(x, y, '0');
        for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { float d = dist(x, y), a = atan2f((float)(y - cy), (float)(x - cx));
            bool ring1 = d >= 14.f && d < 16.f, ring2 = d >= 8.f && d < 10.f, core = d >= 3.6f && d < 5.6f;
            bool gap1 = fabsf(a) < .2f || fabsf(a - 2.2f) < .15f, gap2 = fabsf(fabsf(a) - PI) < .2f || fabsf(a + 1.1f) < .15f;
            if ((ring1 && !gap1) || (ring2 && !gap2) || core) b.set(x, y, '1'); }
        b.prop(cx, cy, PR_CANDLES);
        for (int i = 0; i < 5; i++) { float a = i * 2 * PI / 5 + .3f; BR.push_back({ (int)(cx + cosf(a) * 17.5f + .5f), (int)(cy + sinf(a) * 17.5f + .5f) }); }
        for (int i = 0; i < 4; i++) { float a = i * PI / 2 + PI / 4; b.prop((int)(cx + cosf(a) * 12.f + .5f), (int)(cy + sinf(a) * 12.f + .5f), PR_CANDLES); }
        // kapı: çekirdeğin güney duvarı
        for (int y = cy + 3; y <= cy + 5; y++) b.set(cx, y, '0');
        exX = cx; exY = cy + 4; sx = 22.5f; sy = 3.5f; ex0 = 22.5f; ey0 = 40.5f;
        b.set(1, 1, '1');
    }
    { // başlangıçtan ulaşılamayan boşlukları kapat
        vector<char> seen(W * H, 0); vector<int> q{ (int)sy * W + (int)sx }; seen[q[0]] = 1;
        for (size_t qi = 0; qi < q.size(); qi++) { int c = q[qi], x = c % W, y = c / W; const int D[4][2] = { {1,0},{-1,0},{0,1},{0,-1} };
            for (auto& d : D) { int nx = x + d[0], ny = y + d[1]; if (nx < 0 || ny < 0 || nx >= W || ny >= H || seen[ny * W + nx] || b.get(nx, ny) != '0') continue; seen[ny * W + nx] = 1; q.push_back(ny * W + nx); } }
        for (int y = 1; y < H - 1; y++) for (int x = 1; x < W - 1; x++) if (b.get(x, y) == '0' && !seen[y * W + x]) b.set(x, y, '1');
    }
    for (int i = 0; i < need && i < (int)BR.size(); i++) { b.disk(BR[i].first, BR[i].second, 1.6f, '0'); b.prop(BR[i].first, BR[i].second, PR_BRAZIER); }
    // çıkış kapısı
    if (ch == 10) { g.doors.push_back({ exX, exY, "exit5", "", "" }); }
    else { b.set(exX - 1, exY, '0'); b.set(exX, exY, '0'); g.doors.push_back({ exX, exY, "exit5", "", "" }); }
    auto niche = [&](int tx, int ty, bool isHide, int type) {
        for (int r = 0; r < 9; r++) for (int dy = -r; dy <= r; dy++) for (int dx = -r; dx <= r; dx++) {
            int x = tx + dx, y = ty + dy; if (x < 1 || y < 1 || x >= W - 1 || y >= H - 1 || b.get(x, y) != '1') continue;
            const int D[4][2] = { {0,-1},{0,1},{1,0},{-1,0} };
            int open = 0, face = -1; for (int f = 0; f < 4; f++) if (b.get(x + D[f][0], y + D[f][1]) == '0') { open++; face = f; }
            bool near = false; for (auto& o : g.search) near |= abs(o.x - x) + abs(o.y - y) < 4; for (auto& h : g.hides) near |= abs(h.x - x) + abs(h.y - y) < 4;
            for (auto& d : g.doors) near |= abs(d.x - x) + abs(d.y - y) < 2;
            if (ch == 10 && (x - 22) * (x - 22) + (y - 22) * (y - 22) < 49) near = true;
            if (open != 1 || near) continue;
            if (isHide) g.hides.push_back({ x, y, type, face }); else { SearchObj o; o.x = x; o.y = y; o.type = type; o.facing = face; g.search.push_back(o); }
            return;
        }
    };
    int nSearch = 10 - k, nHide = 9 - k;
    for (int i = 0; i < nSearch; i++) niche(2 + b.rng.next(W - 4), 2 + b.rng.next(H - 4), false, i % 2 ? FUR_CABINET : FUR_DRAWER);
    for (int i = 0; i < nHide; i++) niche(2 + b.rng.next(W - 4), 2 + b.rng.next(H - 4), true, i % 2 ? FUR_LOCKER : FUR_WARDROBE);
    b.note(nearestOpen(3, 3).first, nearestOpen(3, 3).second); b.note(nearestOpen(W - 4, H - 4).first, nearestOpen(W - 4, H - 4).second);
    b.scatter({}, std::max(2, 7 - k));
    g.px = sx; g.py = sy; g.pa = PI / 4; g.ex = ex0; g.ey = ey0;
    b.patrolGrid(std::max(3, 6 - k / 2));
}
