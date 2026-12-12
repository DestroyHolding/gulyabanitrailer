// Fragman sürümüne özel, ana oyunda OLMAYAN sahneler (sıfırdan tasarlanmış küçük setler).
#pragma once
static void buildTrailerScene(Game& g, int sc) {
    g.doors.clear(); g.props.clear(); g.search.clear(); g.hides.clear(); g.notes.clear(); g.keys.clear();
    LevelBuilder b{ g, { (unsigned)(4242 + sc) } };
    auto lit = [&](int x, int y, int type, bool on) { b.prop(x, y, type); g.props.back().on = on; };
    float sx = 1.5f, sy = 1.5f;
    if (sc == 0) {            // KONAK AVLUSU: kuyu, fenerli yol, ağaçlar, ışıklı konak kapısı
        b.init(36, 30, '1'); b.rect(1, 1, 34, 28, '0');
        for (int y = 1; y <= 28; y++) for (int x = 1; x <= 34; x++) if ((x < 7 || x > 28 || y > 24) && b.rng.next(100) < 26) b.set(x, y, 't');
        b.rect(7, 1, 28, 4, '1'); b.rect(16, 1, 20, 4, '0'); b.rect(15, 4, 21, 4, '1'); b.rect(17, 4, 19, 4, '0');
        b.rect(16, 3, 20, 3, '0'); b.rect(17, 1, 19, 2, '0');
        b.rect(16, 5, 20, 27, '0'); b.rect(8, 9, 28, 17, '0');
        for (int y = 5; y <= 27; y++) { if (b.get(15, y) == 't') b.set(15, y, '0'); if (b.get(21, y) == 't') b.set(21, y, '0'); }
        lit(18, 12, PR_WELL, false);
        for (int y = 7; y <= 25; y += 6) { lit(16, y, PR_LANTERN, true); lit(20, y, PR_LANTERN, true); }
        lit(18, 2, PR_CANDLES, true); lit(18, 14, PR_CANDLES, true); lit(26, 20, PR_CART, false); lit(10, 11, PR_STONE, false); lit(27, 11, PR_STONE, false); lit(9, 15, PR_STONE, false);
        sx = 18.5f; sy = 26.5f;
    } else if (sc == 1) {     // UZUN SALON: sütunlar, mumlar, yan odalar, sonda büyük niş
        b.init(17, 44, '1'); b.rect(4, 3, 12, 41, '0');
        for (int y = 7; y <= 38; y += 5) { b.set(5, y, '1'); b.set(11, y, '1'); }
        b.rect(7, 1, 9, 3, '0'); b.rect(2, 14, 3, 17, '0'); b.rect(13, 14, 14, 17, '0'); b.rect(2, 26, 3, 29, '0'); b.rect(13, 26, 14, 29, '0');
        for (int y = 9; y <= 37; y += 5) { lit(6, y, PR_CANDLES, true); lit(10, y, PR_CANDLES, true); }
        lit(8, 2, PR_CANDLES, true); lit(2, 15, PR_CANDLES, true); lit(14, 27, PR_CANDLES, true); lit(2, 28, PR_COFFIN, false);
        sx = 8.5f; sy = 40.5f;
    } else if (sc == 2) {     // MAHZEN: dar koridor, karşılıklı mangallar, sonda lahit
        b.init(13, 40, '1'); b.rect(5, 3, 7, 36, '0');
        for (int y = 8; y <= 28; y += 10) { b.rect(3, y - 1, 4, y + 1, '0'); b.rect(8, y - 1, 9, y + 1, '0'); lit(3, y, PR_BRAZIER, true); lit(9, y, PR_BRAZIER, true); }
        for (int y = 13; y <= 33; y += 10) lit(6, y, PR_CANDLES, true);
        b.rect(4, 1, 8, 3, '0'); lit(6, 2, PR_COFFIN, false); lit(4, 2, PR_CANDLES, true); lit(8, 2, PR_CANDLES, true);
        sx = 6.5f; sy = 35.5f;
    } else if (sc == 3) {     // SİSLİ ORMAN: yoğun ağaçlar, ortada fenerli açıklık
        b.init(42, 42, '1'); b.rect(1, 1, 40, 40, '0');
        for (int y = 1; y <= 40; y++) for (int x = 1; x <= 40; x++) if (b.rng.next(100) < 33) b.set(x, y, 't');
        b.disk(21, 18, 7.5f, '0'); b.rect(20, 25, 22, 40, '0'); b.rect(19, 25, 23, 28, '0');
        for (int i = 0; i < 5; i++) { float a = i * 2 * PI / 5 + .5f; lit((int)(21 + cosf(a) * 6.f + .5f), (int)(18 + sinf(a) * 6.f + .5f), PR_LANTERN, false); }
        lit(21, 16, PR_CART, false); lit(24, 20, PR_STONE, false); lit(18, 21, PR_STONE, false);
        sx = 21.5f; sy = 38.5f;
    } else {                  // TÖREN SALONU: yuvarlak oda, sekiz mangal, ortada lahit
        b.init(33, 33, '1'); b.disk(16, 14, 13.f, '0'); b.rect(15, 27, 17, 31, '0');
        for (int i = 0; i < 8; i++) { float a = i * PI / 4 + PI / 8; b.set((int)(16 + cosf(a) * 11.5f + .5f), (int)(14 + sinf(a) * 11.5f + .5f), '1'); }
        for (int i = 0; i < 8; i++) { float a = i * PI / 4; lit((int)(16 + cosf(a) * 8.f + .5f), (int)(14 + sinf(a) * 8.f + .5f), PR_BRAZIER, false); }
        lit(16, 14, PR_COFFIN, false); lit(14, 12, PR_CANDLES, true); lit(18, 16, PR_CANDLES, true); lit(14, 16, PR_CANDLES, true); lit(18, 12, PR_CANDLES, true);
        sx = 16.5f; sy = 30.5f;
    }
    g.px = sx; g.py = sy; g.pa = -PI / 2; g.ex = 1.5f; g.ey = 1.5f; g.mapDirty = true;
}
