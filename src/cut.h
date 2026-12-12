// 3D ara sahneler: gerçek bölüm haritaları üzerinde kamera yolları, Osmanlı karakterler ve altyazılı konuşmalar.
#pragma once
#include "robalien.h"
#include <memory>

struct CCam { float x = 0, y = 0, a = 0, e = .5f, p = 0; };
struct CAct { int who = 0; float x0 = 0, y0 = 0, x1 = 0, y1 = 0, ang = 0, yaw = 0; bool walk = false; };  // who: 0 Muhsin, 1 Muhiddin, 2 Ahmed, 3 Gulyabani
struct CBeat { int ch = 3; CCam c0, c1; vector<CAct> acts; };
struct CLine { string who, text; CBeat b; };

static CCam camAt(float x, float y, float tx, float ty, float e = .5f, float p = 0) { return { x, y, atan2f(ty - y, tx - x), e, p }; }
static CAct stand(int who, float x, float y, float ang, float yaw = 0) { CAct a; a.who = who; a.x0 = a.x1 = x; a.y0 = a.y1 = y; a.ang = ang; a.yaw = yaw; return a; }
static CAct stroll(int who, float x0, float y0, float x1, float y1) { CAct a; a.who = who; a.x0 = x0; a.y0 = y0; a.x1 = x1; a.y1 = y1; a.ang = atan2f(y1 - y0, x1 - x0); a.walk = true; return a; }
static CBeat mk(int ch, CCam a, CCam b, vector<CAct> acts) { CBeat x; x.ch = ch; x.c0 = a; x.c1 = b; x.acts = acts; return x; }
static const float N_ = -PI / 2, S_ = PI / 2;   // kuzey (−y) / güney (+y)

// "Ad|metin" biçimindeki satırı ayırır.
static void splitSpeaker(const string& s, string& who, string& text) { size_t i = s.find('|'); if (i == string::npos) { who = ""; text = s; } else { who = s.substr(0, i); text = s.substr(i + 1); } }

static vector<CLine> buildCut(const string& key, const vector<string>& pages) {
    vector<CLine> L; auto P = [&](size_t i) { return pages.empty() ? string() : pages[std::min(i, pages.size() - 1)]; };
    auto add = [&](const string& who, const string& text, const CBeat& b) { L.push_back({ who, text, b }); };
    if (key == "intro") {   // hikâye sayfalarından sonra: yalnızca konuşmalı sahne
        auto D = TList("cs_intro"); auto d = [&](size_t i, string& w, string& t) { splitSpeaker(i < D.size() ? D[i] : string(), w, t); };
        const float yy = 10.f, xm = 22.5f, xh = 21.4f, xa = 23.6f;
        auto trio = [&](float yawM = 0, float yawH = 0, float yawA = 0) { return vector<CAct>{ stand(0, xm, yy, N_, yawM), stand(1, xh, yy, N_ + .45f, yawH), stand(2, xa, yy, N_ - .45f, yawA) }; };
        auto cu = [&](float x, float side) { return mk(3, camAt(x + side, 9.2f, x, yy, .47f), camAt(x + side * .6f, 9.35f, x, yy, .47f), trio()); };
        string w, t;
        add("", "", mk(3, camAt(19, 13.2f, 22, 10.2f, .5f), camAt(23, 13.0f, 25, 10.2f, .5f), { stroll(0, 19.5f, 10.4f, 25.5f, 10.4f), stroll(1, 18.6f, 10.9f, 24.6f, 10.9f), stroll(2, 18.2f, 10.0f, 24.2f, 10.0f) }));
        d(0, w, t); add(w, t, cu(xh, .22f));
        d(1, w, t); add(w, t, cu(xm, -.2f));
        d(2, w, t); add(w, t, cu(xa, -.22f));
        d(3, w, t); add(w, t, mk(3, camAt(xm - .5f, 8.9f, xm, yy, .48f), camAt(xm - .2f, 9.3f, xm, yy, .47f), trio()));
        add("", "", mk(3, camAt(22.5f, 6.6f, 22.5f, 13, .5f), camAt(22.5f, 8.2f, 22.5f, 13, .55f), { stand(0, xm, yy, S_), stand(1, xh, yy, S_), stand(2, xa, yy, S_) }));
        d(4, w, t); add(w, t, cu(xa, .2f));
        d(5, w, t); add(w, t, cu(xm, .2f));
        return L;
    }
    if (key == "ch1To2") {   // 2. bölüm başlangıcı: arkamızda açık kapı
        const float x = 18.5f;
        add("", P(0), mk(2, camAt(x + .3f, 2.3f, x, 6.0f, .56f), camAt(x + .2f, 2.6f, x, 6.0f, .52f), { stand(0, x, 4.1f, S_) }));
        add("", P(1), mk(2, camAt(x, 5.2f, x, 3.3f, .5f), camAt(x + .1f, 4.3f, x, 3.2f, .5f), { stand(0, x, 3.4f, N_, .35f) }));
        add("", P(2), mk(2, camAt(x - .6f, 4.2f, x, 12, .55f), camAt(x - .2f, 6.5f, x, 12, .5f), { stroll(0, x, 5.4f, x, 9.0f) }));
        return L;
    }
    if (key == "ch2To3") {   // orman
        add("", P(0), mk(3, camAt(21.2f, 1.5f, 21.5f, 9, .55f), camAt(21.4f, 2.2f, 21.5f, 9, .5f), { stand(0, 21.5f, 3.0f, S_) }));
        add("", P(1), mk(3, camAt(14, 3.5f, 22, 9, .45f), camAt(18, 3.8f, 22, 9, .55f), { stroll(0, 21.5f, 4.5f, 21.5f, 7.5f) }));
        add("", P(2), mk(3, camAt(21.5f, 5.8f, 21.5f, 15, .5f), camAt(21.5f, 6.6f, 21.5f, 15, .5f), { stand(0, 21.5f, 8.2f, S_), stand(3, 21.5f, 15.5f, N_) }));
        add("", P(3), mk(3, camAt(21.5f, 6.4f, 21.5f, 8.2f, .5f), camAt(21.9f, 7.0f, 21.5f, 8.2f, .5f), { stand(0, 21.5f, 8.2f, N_, .6f) }));
        return L;
    }
    if (key == "ch3To4") {   // köy
        add("", P(0), mk(4, camAt(20.5f, 1.4f, 20.5f, 10, .55f), camAt(20.5f, 2.0f, 20.5f, 10, .5f), { stand(0, 20.5f, 3.4f, S_) }));
        add("", P(1), mk(4, camAt(14, 2.2f, 22, 2.6f, .5f), camAt(16, 2.2f, 22, 2.6f, .5f), { stroll(0, 19, 2.6f, 22, 2.6f) }));
        add("", P(2), mk(4, camAt(20.5f, 1.4f, 20.5f, 3.2f, .5f), camAt(20.7f, 2.2f, 20.5f, 3.2f, .5f), { stand(0, 20.5f, 3.2f, N_, -.5f) }));
        add("", P(3), mk(4, camAt(20.5f, 1.4f, 20.5f, 3.2f, .5f), camAt(20.7f, 2.2f, 20.5f, 3.2f, .5f), { stand(0, 20.5f, 3.2f, N_, .4f) }));
        return L;
    }
    if (key == "ch4To5") {   // in
        add("", P(0), mk(5, camAt(1.6f, 1.6f, 3.6f, 3.4f, .5f), camAt(2.0f, 2.0f, 3.6f, 3.4f, .5f), { stand(0, 3.2f, 3.0f, PI * .75f) }));
        add("", P(1), mk(5, camAt(4.6f, 4.6f, 2.0f, 1.6f, .5f), camAt(4.2f, 4.2f, 2.0f, 1.6f, .5f), { stroll(0, 3.4f, 3.4f, 2.4f, 2.2f) }));
        add("", P(2), mk(5, camAt(1.6f, 1.6f, 4.2f, 4.2f, .5f), camAt(2.0f, 2.0f, 4.2f, 4.2f, .52f), { stand(0, 2.8f, 2.8f, PI / 4), stand(3, 4.6f, 4.6f, PI * 1.25f) }));
        for (size_t i = 3; i < pages.size(); i++) add("", P(i), mk(5, camAt(1.6f, 1.6f, 4.2f, 4.2f, .5f), camAt(2.0f, 2.0f, 4.2f, 4.2f, .52f), { stand(0, 2.8f, 2.8f, PI / 4), stand(3, 4.6f, 4.6f, PI * 1.25f) }));
        return L;
    }
    if (key.rfind("end_", 0) == 0) {
        string e = key.substr(4); bool dark = e == "greed" || e == "betrayal" || e == "guardian" || e == "ash", two = e == "two", stars = e == "stars";
        auto comp = [&](float x, float y, float ang, bool w) { vector<CAct> v; v.push_back(w ? stroll(0, x, y - 3.2f, x, y) : stand(0, x, y, ang)); if (two) v.push_back(w ? stroll(1, x + .6f, y - 3.0f, x + .6f, y) : stand(1, x + .6f, y, ang)); return v; };
        size_t n = std::max<size_t>(pages.size(), 1);
        for (size_t i = 0; i < n; i++) {
            CBeat b;
            if (i == 0) b = mk(3, camAt(21.5f, 12.5f, 21.5f, 8, .5f), camAt(21.5f, 10.5f, 21.5f, 8, .5f), comp(21.5f, 8.5f, N_, true));
            else if (i == 1) b = mk(3, camAt(18, 7, 21.5f, 9, .48f), camAt(19.5f, 7.4f, 21.5f, 9, .5f), comp(21.5f, 9.2f, N_, false));
            else if (i == 2) b = mk(3, camAt(21.5f, 4.5f, 21.5f, 9.2f, .52f), camAt(21.5f, 5.6f, 21.5f, 9.2f, .5f), comp(21.5f, 9.2f, S_, false));
            else { b = mk(3, camAt(21.5f, 3.6f, 21.5f, 12, .55f), camAt(21.5f, 3.9f, 21.5f, 12, .6f), comp(21.5f, 8.2f, S_, false)); if (dark) b.acts.push_back(stand(3, 21.5f, 14.5f, N_)); }
            if (stars) b.c1.p = .18f;
            add("", P(i), b);
        }
        return L;
    }
    if (key == "endLose") {
        add("", P(0), mk(1, camAt(1.9f, 1.5f, 4.0f, 1.5f, .52f), camAt(2.1f, 1.5f, 4.0f, 1.5f, .5f), { stand(0, 3.0f, 1.5f, 0), stand(3, 5.2f, 1.5f, PI) }));
        add("", P(1), mk(1, camAt(1.6f, 1.5f, 3.6f, 1.5f, .55f), camAt(2.0f, 1.5f, 3.6f, 1.5f, .6f), { stand(3, 3.4f, 1.5f, PI) }));
        add("", P(2), mk(1, camAt(1.6f, 1.5f, 3.2f, 1.5f, .6f), camAt(1.8f, 1.5f, 3.2f, 1.5f, .7f), { stand(3, 2.6f, 1.5f, PI) }));
        return L;
    }
    return L;
}
