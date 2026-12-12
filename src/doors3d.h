// Kapı modelleri: kemerli çerçeve + menteşeli kanat. Kapı hücresinin ortasında durur (duvar kalınlığı DOOR_T).
// Yerel eksenler: x kapı genişliği, y yükseklik (duvar = 1), z kalınlık; ön yüz +z. Menteşe x = -DOOR_W/2.
#pragma once
#include "door_text.h"
static const float DOOR_W = .74f, DOOR_SP = .58f, DOOR_RISE = .24f, DOOR_T = .17f;
static float archY(float x, float w = DOOR_W, float sp = DOOR_SP, float rise = DOOR_RISE) { float u = Clamp(2 * x / w, -1.f, 1.f); return sp + rise * sqrtf(std::max(0.f, 1 - u * u)); }
static void quad(MeshBuilder& m, V3 a, V3 b, V3 c, V3 d, V3 n, Color col, int mat) { m.vert(a, n, col, mat); m.vert(b, n, col, mat); m.vert(c, n, col, mat); m.vert(a, n, col, mat); m.vert(c, n, col, mat); m.vert(d, n, col, mat); }

// Kemerli açıklığı olan duvar tıkacı. stone=false: ahşap lambrili sıvalı duvar, true: taş duvar.
static void archFrame(MeshBuilder& m, bool stone) {
    const float t = DOOR_T / 2, w = DOOR_W / 2; const int N = 18;
    Color fill = stone ? Color{ 92, 88, 84, 255 } : Color{ 150, 130, 98, 255 }, low = stone ? Color{ 74, 70, 68, 255 } : Color{ 96, 58, 32, 255 };
    Color trim = stone ? Color{ 128, 122, 114, 255 } : Color{ 84, 50, 28, 255 };
    int fm = stone ? MT_STONE : MT_MATTE, lm = stone ? MT_STONE : MT_PLANK;
    for (float s : { -1.f, 1.f }) {
        float x0 = s < 0 ? -.5f : w, x1 = s < 0 ? -w : .5f;
        bx(m, x0, 0, -t, x1, .40f, t, low, lm); bx(m, x0, .40f, -t, x1, 1.f, t, fill, fm);
        if (!stone) bx(m, x0, .395f, -t - .008f, x1, .425f, t + .008f, trim, MT_PLANK);
    }
    for (int i = 0; i < N; i++) {
        float xa = -w + DOOR_W * i / N, xb = -w + DOOR_W * (i + 1) / N, ya = archY(xa), yb = archY(xb);
        quad(m, v3(xa, ya, t), v3(xb, yb, t), v3(xb, 1, t), v3(xa, 1, t), v3(0, 0, 1), fill, fm);
        quad(m, v3(xa, ya, -t), v3(xb, yb, -t), v3(xb, 1, -t), v3(xa, 1, -t), v3(0, 0, -1), fill, fm);
        V3 nn = Vector3Normalize(v3(yb - ya, -(xb - xa), 0));
        quad(m, v3(xa, ya, -t), v3(xb, yb, -t), v3(xb, yb, t), v3(xa, ya, t), nn, trim, MT_PLANK);
    }
    // kemer silmesi (iki yüzde de) ve söveler
    const float tw = .075f; const int M = 22;
    for (float z : { t + .012f, -t - .012f }) {
        float nz = z > 0 ? 1.f : -1.f;
        for (int i = 0; i < M; i++) {
            float a0 = PI * i / M, a1 = PI * (i + 1) / M;
            V3 i0 = v3(w * cosf(a0), DOOR_SP + DOOR_RISE * sinf(a0), z), i1 = v3(w * cosf(a1), DOOR_SP + DOOR_RISE * sinf(a1), z);
            V3 o0 = v3((w + tw) * cosf(a0), DOOR_SP + (DOOR_RISE + tw) * sinf(a0), z), o1 = v3((w + tw) * cosf(a1), DOOR_SP + (DOOR_RISE + tw) * sinf(a1), z);
            quad(m, i0, i1, o1, o0, v3(0, 0, nz), trim, stone ? MT_STONE : MT_PLANK);
        }
        for (float s : { -1.f, 1.f }) bx(m, s < 0 ? -w - tw : w, 0, z > 0 ? t : -t - .024f, s < 0 ? -w : w + tw, DOOR_SP, z > 0 ? t + .024f : -t, trim, stone ? MT_STONE : MT_PLANK);
    }
    bx(m, -w, 0, -t, w, .016f, t, trim, stone ? MT_STONE : MT_PLANK); // eşik
}

// Yuvarlak kasa kapısı için kare tıkaç: dairesel delik, çelik halka.
static void vaultFrame(MeshBuilder& m) {
    const float t = DOOR_T / 2, cy = .50f, R = .355f, hw = .40f, hh = .46f; Color fill{ 150, 130, 98, 255 }, low{ 96, 58, 32, 255 }, steel{ 78, 84, 92, 255 }, steel2{ 52, 56, 62, 255 };
    for (float s : { -1.f, 1.f }) { float x0 = s < 0 ? -.5f : hw, x1 = s < 0 ? -hw : .5f; bx(m, x0, 0, -t, x1, .40f, t, low, MT_PLANK); bx(m, x0, .40f, -t, x1, 1.f, t, fill, MT_MATTE); }
    bx(m, -hw, cy + hh, -t, hw, 1.f, t, fill, MT_MATTE); bx(m, -hw, 0, -t, hw, cy - hh, t, low, MT_PLANK);
    const int N = 56;
    for (int i = 0; i < N; i++) {
        float a0 = 2 * PI * i / N, a1 = 2 * PI * (i + 1) / N;
        auto edge = [&](float a) { float c = cosf(a), s = sinf(a), k = std::min(fabsf(c) > 1e-4f ? hw / fabsf(c) : 1e9f, fabsf(s) > 1e-4f ? hh / fabsf(s) : 1e9f); return v3(c * k, cy + s * k, 0); };
        V3 e0 = edge(a0), e1 = edge(a1), c0 = v3(cosf(a0) * R, cy + sinf(a0) * R, 0), c1 = v3(cosf(a1) * R, cy + sinf(a1) * R, 0);
        for (float z : { t + .01f, -t - .01f }) { V3 o = v3(0, 0, z); quad(m, c0 + o, c1 + o, e1 + o, e0 + o, v3(0, 0, z > 0 ? 1.f : -1.f), steel, MT_MATTE); }
        quad(m, c0 + v3(0, 0, -t), c1 + v3(0, 0, -t), c1 + v3(0, 0, t), c0 + v3(0, 0, t), v3(-(c0.x + c1.x), -(c0.y + c1.y - 2 * cy), 0), steel2, MT_MATTE);
    }
    for (int i = 0; i < 16; i++) { float a = 2 * PI * i / 16 + .2f; for (float z : { t + .012f, -t - .012f }) m.sphere(v3(cosf(a) * (R + .03f), cy + sinf(a) * (R + .03f), z), .0105f, { 150, 156, 164, 255 }, MT_METAL, 5, 6); }
    bx(m, -hw, 0, -t, hw, .016f, t, steel2, MT_MATTE);
}

// Kemerli tahta kanat: [-W/2, W/2]. Üst kenar kemeri izler.
static void plankLeaf(MeshBuilder& m, Color a, Color b, int n, float th, int mat) {
    float w = DOOR_W - .02f, pw = w / n;
    for (int i = 0; i < n; i++) { float x0 = -w / 2 + i * pw + .002f, x1 = x0 + pw - .004f, top = archY((x0 + x1) / 2) - .012f; bx(m, x0, .014f, -th / 2, x1, top, th / 2, i % 2 ? a : b, mat); }
}
static void studs(MeshBuilder& m, float x0, float x1, float y, float z, int n, Color c) { for (int i = 0; i < n; i++) m.sphere(v3(x0 + (x1 - x0) * (n > 1 ? (float)i / (n - 1) : .5f), y, z), .0115f, c, MT_METAL, 5, 6); }
static void ironBand(MeshBuilder& m, float y, float h, float th, Color c = IRON, bool riv = true) {
    float w = DOOR_W - .02f; bx(m, -w / 2, y, th / 2, w / 2, y + h, th / 2 + .012f, c, MT_MATTE); bx(m, -w / 2, y, -th / 2 - .012f, w / 2, y + h, -th / 2, c, MT_MATTE);
    if (riv) { studs(m, -w / 2 + .05f, w / 2 - .05f, y + h / 2, th / 2 + .012f, 8, IRON2); studs(m, -w / 2 + .05f, w / 2 - .05f, y + h / 2, -th / 2 - .012f, 8, IRON2); }
}
static void hingeStrap(MeshBuilder& m, float y, float th, Color c) {
    float w = DOOR_W - .02f; for (float z : { th / 2 + .012f, -th / 2 - .024f }) bx(m, -w / 2, y, z, -w / 2 + .25f, y + .045f, z + .012f, c, MT_MATTE);
    rod(m, v3(-w / 2 + .014f, y - .02f, 0), v3(-w / 2 + .014f, y + .07f, 0), .014f, IRON2, MT_METAL, 6);
}
static void lockPlate(MeshBuilder& m, float x, float y, float th, Color plate, Color hole, float s = 1.f) {
    for (float z : { th / 2 + .012f, -th / 2 - .012f }) { float sg = z > 0 ? 1.f : -1.f; bx(m, x - .05f * s, y - .07f * s, z > 0 ? z : z - .012f, x + .05f * s, y + .07f * s, z > 0 ? z + .012f : z, plate, MT_MATTE); bx(m, x - .009f * s, y - .03f * s, z + sg * .003f - .0005f, x + .009f * s, y + .028f * s, z + sg * .003f + .0005f, hole, MT_MATTE); m.sphere(v3(x, y + .042f * s, z + sg * .006f), .014f * s, BRASS, MT_METAL, 6, 8); }
}
static void doorRing(MeshBuilder& m, float x, float y, float th, Color c) { for (float z : { th / 2 + .014f, -th / 2 - .014f }) { ring3(m, v3(x, y, z), v3(1, 0, 0), v3(0, 1, 0), .042f, .0075f, c, MT_METAL, 14, 5); m.sphere(v3(x, y + .05f, z), .012f, IRON2, MT_METAL, 5, 6); } }


// Osmanlı konak kapısı kanadı. v: 0 sade, 1 çivili demirli, 2 pirinç süslü (el tokmağı), 3 eski/soluk, 4 meşe kutu kilitli
static void ottomanLeaf(MeshBuilder& m, Color wood, Color rail, Color iron, Color brass, int v) {
    const float th = .066f, w = DOOR_W - .02f; const int N = 8; float pw = w / N;
    for (int i = 0; i < N; i++) { float x0 = -w / 2 + i * pw + .002f, x1 = x0 + pw - .004f; bx(m, x0, .014f, -th / 2, x1, archY((x0 + x1) / 2) - .012f, th / 2, wood, MT_PLANK); }
    for (float z : { th / 2 + .008f, -th / 2 - .008f }) {
        float sg = z > 0 ? 1.f : -1.f, z0 = sg > 0 ? th / 2 : -th / 2 - .008f, z1 = z0 + .008f;
        for (float x : { -w / 2 + .018f, 0.f, w / 2 - .018f }) bx(m, x - .016f, .02f, z0, x + .016f, archY(x) - .018f, z1, rail, MT_PLANK); // dikmeler
        for (float y : { .035f, .32f, .575f }) bx(m, -w / 2, y - .016f, z0, w / 2, y + .016f, z1, rail, MT_PLANK); // yatay çıtalar
        for (float xc : { -.185f, .185f }) for (float yc : { .17f, .44f }) { // kündekari: eşkenar dörtgen + yıldız çubukları
            float rx = .105f, ry = .105f; V3 P[4] = { v3(xc - rx, yc, 0), v3(xc, yc + ry, 0), v3(xc + rx, yc, 0), v3(xc, yc - ry, 0) };
            for (int k = 0; k < 4; k++) { V3 a = P[k], b = P[(k + 1) % 4]; a.z = b.z = z0 + .012f; rod(m, a, b, .0062f, rail, MT_PLANK, 4); }
            rod(m, v3(xc - rx * .5f, yc, z0 + .012f), v3(xc + rx * .5f, yc, z0 + .012f), .0045f, rail, MT_PLANK, 4); rod(m, v3(xc, yc - ry * .5f, z0 + .012f), v3(xc, yc + ry * .5f, z0 + .012f), .0045f, rail, MT_PLANK, 4);
            m.sphere(v3(xc, yc, z0 + .014f), .012f, v >= 2 ? brass : rail, v >= 2 ? MT_METAL : MT_PLANK, 5, 6);
        }
        for (int k = -3; k <= 3; k++) { float a = PI / 2 + k * .27f; rod(m, v3(0, .60f, z0 + .01f), v3(cosf(a) * .30f, .60f + sinf(a) * .15f, z0 + .01f), .005f, rail, MT_PLANK, 4); } // güneş motifi
        for (float y : { .035f, .32f, .575f }) { int n = v == 1 ? 11 : 6; studs(m, -w / 2 + .05f, w / 2 - .05f, y, z0 + .01f, n, v == 1 ? iron : brass); }
        if (v == 1) for (float x : { -.26f, -.14f, .14f, .26f }) for (float y : { .13f, .21f, .39f, .49f }) m.sphere(v3(x, y, z0 + .012f), .0095f, iron, MT_METAL, 4, 5);
    }
    for (float y : { .10f, .60f }) { for (float z : { th / 2 + .016f, -th / 2 - .028f }) { bx(m, -w / 2, y, z, -w / 2 + .26f, y + .035f, z + .012f, iron, MT_MATTE); ring3(m, v3(-w / 2 + .27f, y + .0175f, z + .006f), v3(1, 0, 0), v3(0, 1, 0), .026f, .006f, iron, MT_MATTE, 10, 4); ring3(m, v3(-w / 2 + .02f, y + .0175f, z + .006f), v3(1, 0, 0), v3(0, 1, 0), .02f, .005f, iron, MT_MATTE, 10, 4); } rod(m, v3(-w / 2 + .014f, y - .02f, 0), v3(-w / 2 + .014f, y + .06f, 0), .013f, iron, MT_MATTE, 6); }
    for (float z : { th / 2 + .024f, -th / 2 - .024f }) {
        float sg = z > 0 ? 1.f : -1.f;
        if (v == 2) { // el tokmağı (Fatma'nın eli): bilek + avuç + parmaklar, ve halka
            for (float x : { -.15f, .15f }) { rod(m, v3(x, .52f, z), v3(x, .44f, z + sg * .012f), .009f, brass, MT_METAL, 6); m.sphere(v3(x, .405f, z + sg * .014f), .022f, brass, MT_METAL, 7, 8);
                for (int k = -2; k <= 2; k++) rod(m, v3(x + k * .008f, .405f, z + sg * .014f), v3(x + k * .0095f, .365f - fabsf((float)k) * .004f, z + sg * .014f), .0052f, brass, MT_METAL, 4); }
        } else { for (float x : { -.15f, .15f }) { m.sphere(v3(x, .44f, z + sg * .006f), .016f, v == 3 ? iron : brass, MT_METAL, 6, 8); ring3(m, v3(x, .40f, z + sg * .012f), v3(1, 0, 0), v3(0, 1, 0), .037f, .0075f, v == 3 ? iron : brass, MT_METAL, 14, 4); } }
    }
    float lx = .24f, ly = .27f; for (float z : { th / 2 + .02f, -th / 2 - .02f }) { float sg = z > 0 ? 1.f : -1.f; if (v == 4) bx(m, lx - .07f, ly - .05f, sg > 0 ? z : z - .018f, lx + .07f, ly + .05f, sg > 0 ? z + .018f : z, iron, MT_MATTE);
        bx(m, lx - .009f, ly - .03f, z + sg * .004f - .0006f, lx + .009f, ly + .03f, z + sg * .004f + .0006f, { 6, 5, 5, 255 }, MT_MATTE); m.sphere(v3(lx, ly + .045f, z + sg * .006f), .012f, brass, MT_METAL, 5, 6); }
}
static void buildDoors(MeshBuilder* m) {
    archFrame(m[M_DOOR_FA], false); archFrame(m[M_DOOR_FB], true);
    const float th = .06f; const float w = DOOR_W - .02f;
    // Osmanlı konak kapıları: iki kanatlı kündekari paneller, çivi dizileri, süslü demir menteşe, halka ve el tokmağı
    ottomanLeaf(m[M_DOOR_L0], { 92, 66, 44, 255 }, { 66, 46, 30, 255 }, { 54, 46, 40, 255 }, { 120, 92, 50, 255 }, 0);
    ottomanLeaf(m[M_DOOR_L1], { 74, 54, 38, 255 }, { 50, 36, 26, 255 }, { 38, 36, 38, 255 }, { 90, 80, 60, 255 }, 1);
    ottomanLeaf(m[M_DOOR_L2], { 110, 74, 44, 255 }, { 78, 52, 32, 255 }, { 70, 56, 40, 255 }, { 176, 138, 62, 255 }, 2);
    ottomanLeaf(m[M_DOOR_L3], { 62, 46, 34, 255 }, { 42, 30, 22, 255 }, { 46, 40, 36, 255 }, { 84, 70, 48, 255 }, 3);
    ottomanLeaf(m[M_DOOR_L4], { 84, 58, 36, 255 }, { 58, 40, 26, 255 }, { 42, 38, 36, 255 }, { 110, 88, 52, 255 }, 4);
    { // 5 çıkış kapısı: koyu meşe, geniş demir şeritler, sürgü yuvaları, kırmızı yazı
        MeshBuilder& q = m[M_DOOR_L5]; const float t5 = .08f; plankLeaf(q, { 54, 36, 26, 255 }, { 42, 28, 20, 255 }, 9, t5, MT_PLANK);
        for (float y : { .06f, .38f, .80f }) ironBand(q, y, .045f, t5, { 44, 42, 44, 255 });
        for (float y : { .12f, .30f, .48f }) for (float z : { t5 / 2 + .014f, -t5 / 2 - .014f }) for (float x : { -.04f, .18f, .34f }) bx(q, x - .02f, y - .03f, z > 0 ? z : z - .014f, x + .02f, y + .03f, z > 0 ? z + .014f : z, { 36, 34, 36, 255 }, MT_MATTE); // sürgü kılavuzları
        hingeStrap(q, .14f, t5, { 40, 38, 40, 255 }); hingeStrap(q, .74f - .06f, t5, { 40, 38, 40, 255 });
        lockPlate(q, .22f, .21f, t5, { 30, 28, 30, 255 }, { 2, 2, 2, 255 }, .95f);
        MeshBuilder& b = m[M_DOOR_BOLT]; Color bc{ 84, 82, 86, 255 };
        for (float y : { .12f, .30f, .48f }) for (float z : { t5 / 2 + .036f, -t5 / 2 - .036f }) { rod(b, v3(-.06f, y, z), v3(.40f, y, z), .017f, bc, MT_METAL, 8); b.sphere(v3(-.06f, y, z), .022f, { 96, 94, 98, 255 }, MT_METAL, 6, 8); }
        MeshBuilder& x = m[M_DOOR_TXT]; // سحر الغول — kırmızı, hafif parlayan kabartma
        const float sw = .56f / DOORTXT_W; Color red{ 176, 10, 10, 255 };
        for (int i = 0; i < DOORTXT_N; i++) { float x1 = .28f - DOORTXT_RUNS[i][0] * sw, x0 = x1 - DOORTXT_RUNS[i][1] * sw, yy = .64f + (DOORTXT_H * .5f - DOORTXT_RUNS[i][2]) * sw; bx(x, x0, yy - sw, t5 / 2 + .002f, x1, yy, t5 / 2 + .010f, red, MT_EMIT); }
    }
    { // 6 kasa odası kapısı: kalın perçinli demir levhalı, enine demir kuşaklı, büyük kutu kilitli ve asma kilitli
        MeshBuilder& q = m[M_DOOR_L6]; const float tv = .09f; Color pl{ 52, 52, 56, 255 }, pl2{ 42, 42, 46, 255 }, rv{ 74, 72, 74, 255 };
        plankLeaf(q, pl, pl2, 5, tv, MT_MATTE);
        for (float y : { .10f, .32f, .54f }) { ironBand(q, y, .055f, tv, { 34, 34, 38, 255 }); }
        for (float x : { -.24f, -.08f, .08f, .24f }) for (float z : { tv / 2 + .006f, -tv / 2 - .018f }) bx(q, x - .006f, .04f, z, x + .006f, archY(x) - .05f, z + .012f, { 36, 36, 40, 255 }, MT_MATTE);
        for (float y : { .21f, .43f, .66f }) { studs(q, -.30f, .30f, y, tv / 2 + .006f, 9, rv); studs(q, -.30f, .30f, y, -tv / 2 - .006f, 9, rv); }
        for (float z : { tv / 2 + .012f, -tv / 2 - .024f }) bx(q, .09f, .26f, z, .33f, .42f, z + .012f, { 30, 30, 34, 255 }, MT_MATTE); // kutu kilit
        for (float z : { tv / 2 + .028f, -tv / 2 - .028f }) { float sg = z > 0 ? 1.f : -1.f; bx(q, .205f - .012f, .31f, z - (sg > 0 ? 0 : .002f), .205f + .012f, .37f, z + (sg > 0 ? .002f : 0), { 6, 5, 5, 255 }, MT_MATTE); q.sphere(v3(.21f, .385f, z + sg * .004f), .022f, { 132, 96, 44, 255 }, MT_METAL, 6, 8); }
        hingeStrap(q, .12f, tv, { 30, 30, 34, 255 }); hingeStrap(q, .60f, tv, { 30, 30, 34, 255 });
        MeshBuilder& b = m[M_VAULT_WHEEL]; Color bc{ 58, 56, 60, 255 }; // kayar demir sürgü ve asma kilit
        for (float z : { tv / 2 + .03f, -tv / 2 - .03f }) { bx(b, -.12f, .46f, z - .014f, .40f, .50f, z + .014f, bc, MT_MATTE); bx(b, .02f, .52f, z - .02f, .09f, .58f, z + .02f, { 120, 98, 52, 255 }, MT_METAL); ring3(b, v3(.055f, .575f, z), v3(1, 0, 0), v3(0, 1, 0), .028f, .006f, { 130, 126, 120, 255 }, MT_METAL, 12, 4); }
    }
    { // 7 bahçe/orman demir parmaklık kapısı (mızraklı)
        MeshBuilder& q = m[M_DOOR_L7]; Color bar{ 36, 36, 40, 255 }; const int nb = 11;
        for (int i = 0; i < nb; i++) { float x = -w / 2 + .02f + (w - .04f) * i / (nb - 1), top = archY(x) - .02f; rod(q, v3(x, .01f, 0), v3(x, top, 0), .0115f, bar, MT_METAL, 6);
            float s = .026f; V3 tp = v3(x, top + .06f, 0); for (int k = 0; k < 4; k++) { float a = PI / 2 * k; tri3(q, v3(x + cosf(a) * s, top, sinf(a) * s), v3(x + cosf(a + PI / 2) * s, top, sinf(a + PI / 2) * s), tp, bar, bar, bar, MT_METAL); } }
        for (float y : { .10f, .40f }) { bx(q, -w / 2, y, -.012f, w / 2, y + .022f, .012f, bar, MT_MATTE); }
        for (int i = 0; i < 4; i++) { float x = -.25f + i * .167f; ring3(q, v3(x, .55f - (i % 2) * .08f, .0f), v3(1, 0, 0), v3(0, 1, 0), .05f, .007f, bar, MT_METAL, 14, 4); }
        bx(q, .10f, .34f, -.03f, .30f, .46f, .03f, { 60, 56, 52, 255 }, MT_MATTE); q.sphere(v3(.20f, .40f, .032f), .016f, BRASS2, MT_METAL, 6, 8);
        ring3(q, v3(.20f, .46f, 0), v3(1, 0, 0), v3(0, 1, 0), .04f, .0085f, { 110, 106, 100, 255 }, MT_METAL, 14, 4);
        hingeStrap(q, .08f, .0f, bar); hingeStrap(q, .46f, .0f, bar);
    }
    { // 8 mahzen/in demir kapısı: kalın taş levha + demir kuşaklar
        MeshBuilder& q = m[M_DOOR_L8]; plankLeaf(q, { 70, 66, 64, 255 }, { 58, 54, 52, 255 }, 4, .11f, MT_STONE);
        for (float y : { .16f, .46f }) ironBand(q, y, .06f, .11f, { 44, 42, 44, 255 });
        for (float z : { .066f, -.066f }) for (float x : { -.18f, .18f }) { float sg = z > 0 ? 1.f : -1.f; q.sphere(v3(x, .64f, z + sg * .008f), .03f, { 150, 142, 126, 255 }, MT_METAL, 6, 8); }
        doorRing(q, .20f, .32f, .11f, { 90, 86, 80, 255 }); hingeStrap(q, .10f, .11f, { 44, 42, 44, 255 }); hingeStrap(q, .56f, .11f, { 44, 42, 44, 255 });
    }
}
