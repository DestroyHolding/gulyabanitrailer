"""Ev 1. bölüm: kasa odası + 2. kat haritasını üretir -> src/floor2.h (BFS ile doğrular)."""
import re, sys
from collections import deque
base = open('src/level_data.h', encoding='utf-8').read()
rows1 = re.findall(r'"([01]{36})"', base.split('CH2_ROWS')[0]); W = 36
G = [list(r) for r in rows1]
# ---- kasa odası (satır 32..37) ve 2. kat (38..69)
def blank(): return [['1'] * W for _ in range(6)]
vault = blank()
for y in (0, 1, 2):
    for x in range(27, 35): vault[y][x] = '0'
for x in (28, 30, 32): vault[3][x] = '0'          # eşya nişleri
G += vault
F = [['1'] * W for _ in range(32)]
def carve(x0, y0, x1, y1):
    for y in range(y0, y1 + 1):
        for x in range(x0, x1 + 1): F[y][x] = '0'
carve(1, 1, 10, 12); carve(12, 1, 23, 12); carve(25, 1, 34, 12)
carve(1, 14, 34, 16)
carve(1, 18, 10, 30); carve(12, 18, 23, 30); carve(25, 18, 34, 30)
for x, y in [(5, 13), (17, 13), (29, 13), (3, 17), (14, 17), (30, 17), (11, 6), (24, 8), (11, 24), (24, 22), (20, 13), (8, 17)]: F[y][x] = '0'
for x, y in [(8, 15), (14, 15), (20, 15), (26, 15), (3, 8), (4, 8), (5, 8), (7, 8), (16, 6), (17, 6), (18, 6), (21, 9), (21, 10), (29, 8), (30, 8), (31, 8),
             (5, 22), (6, 22), (7, 22), (17, 24), (18, 24), (19, 24), (19, 25), (28, 26), (29, 26), (30, 26), (4, 26), (8, 26)]: F[y][x] = '1'
F[8][3] = F[8][4] = F[8][5] = F[8][7] = '1'
# eşyalar (x, y, tip, yön, içerik): yön 0=K 1=G 2=D 3=B
D, C, K = 'FUR_DRAWER', 'FUR_CABINET', 'KEY'
search = [
 (3, 0, D, 1, 'bos'), (8, 0, C, 1, K), (15, 0, C, 1, 'bos'), (19, 0, D, 1, 'oil'), (28, 0, D, 1, K), (32, 0, C, 1, 'bos'),
 (11, 3, C, 2, 'oil'), (11, 10, D, 3, 'bos'), (24, 3, D, 3, K), (35, 10, D, 3, 'bos'),
 (4, 31, D, 0, 'oil'), (9, 31, C, 0, 'bos'), (21, 31, C, 0, 'bos'), (31, 31, D, 0, 'bos'), (35, 27, C, 3, 'oil'),
 (11, 20, C, 3, 'bos'), (24, 26, D, 2, 'oil'), (8, 13, D, 0, 'bos'), (7, 17, C, 1, 'bos'),
]
W_, L_ = 'FUR_WARDROBE', 'FUR_LOCKER'
hides = [(6, 0, W_, 1), (22, 0, L_, 1), (24, 11, W_, 3), (35, 5, L_, 3), (16, 31, W_, 0), (27, 31, L_, 0), (0, 22, W_, 2), (11, 27, L_, 2), (22, 13, L_, 0), (20, 17, W_, 1)]
for x, y, *_ in search + hides: F[y][x] = '0'
G += [['1'] * W] * 0
OFF = 38
G += F
G[31][33] = '0'   # kasa kapısı (anahtar kilitli)
# ---- doğrulama
H = len(G)
assert H == 70
def passable(x, y): return 0 <= x < W and 0 <= y < H and G[y][x] == '0'
fur = {(x, y) for x, y, *_ in search + hides}
fur |= {(x, y + OFF) for x, y in []}
furg = {(x, y + OFF) for x, y, *_ in search + hides} | {(28, 35), (30, 35), (32, 35)}
def free(x, y): return passable(x, y) and (x, y) not in furg
def bfs(sx, sy, blocked=()):
    seen = {(sx, sy)}; q = deque([(sx, sy)])
    while q:
        x, y = q.popleft()
        for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
            n = (x + dx, y + dy)
            if n not in seen and free(*n) and n not in blocked: seen.add(n); q.append(n)
    return seen
stairs1 = (30, 14); stairs2 = (1, 15 + OFF)
furg |= {stairs1, stairs2}
r1 = bfs(1, 1, blocked={(33, 31)}); r2 = bfs(2, 15 + OFF)
D4 = [(0, -1), (0, 1), (1, 0), (-1, 0)]
bad = 0
def chk(x, y, f, reg, name):
    global bad
    fx, fy = x + D4[f][0], y + D4[f][1]
    if (fx, fy) not in reg: print('ULAŞILAMAZ', name, x, y, f); bad += 1
for x, y, t, f, c in search: chk(x, y + OFF, f, r2, 'f2 eşya')
for x, y, t, f in hides: chk(x, y + OFF, f, r2, 'f2 saklan')
for x in (28, 30, 32): chk(x, 35, 0, bfs(33, 32), 'kasa')
print('kat2 erişilebilir hücre', len(r2), 'açık toplam', sum(1 for y in range(OFF, H) for x in range(W) if G[y][x] == '0'))
open_cells = {(x, y) for y in range(OFF, H) for x in range(W) if free(x, y)}
print('ulaşılamayan açık hücre:', len(open_cells - r2))
for (x, y) in (stairs1,): 
    assert (30, 15) in r1, 'basamak önü ulaşılamaz'
assert (2, 15 + OFF) in r2
notes2 = [(4.5, 9.5 + OFF), (29.5, 27.5 + OFF)]
for nx, ny in notes2: assert (int(nx), int(ny)) in r2, ('not', nx, ny)
patrol2 = [(5.5, 5.5), (17.5, 4.5), (30.5, 5.5), (6.5, 15.5), (17.5, 15.5), (29.5, 15.5), (6.5, 24.5), (17.5, 26.5), (29.5, 23.5), (14.5, 9.5), (20.5, 21.5), (30.5, 10.5), (9.5, 20.5), (26.5, 28.5)]
for px, py in patrol2: assert (int(px), int(py + OFF)) in r2, ('patrol', px, py)
if bad: sys.exit(1)
out = ['// tools/gen_floor2.py tarafından üretildi', '#pragma once', f'static const int CH1_FULL_H={H};', 'static const char* CH1_X_ROWS[]={']
for y in range(32, H): out.append('"' + ''.join(G[y]) + '",')
out.append('};')
def ins(n): return n
out.append('struct SearchLite{int x,y;const char*type;int facing;const char*what;};')
out.append('static const SearchDef CH1_VAULT[]={')
for x in (28, 30, 32): out.append('{%d,35,FUR_CABINET,0,{{"vault","","" }}},' % x)
out.append('};')
out.append('static const SearchDef CH1_F2_SEARCH[]={')
for x, y, t, f, c in search: out.append('{%d,%d,%s,%d,{{"%s","","" }}},' % (x, y + OFF, t, f, c))
out.append('};')
out.append('static const HideDef CH1_F2_HIDE[]={')
for x, y, t, f in hides: out.append('{%d,%d,%s,%d},' % (x, y + OFF, t, f))
out.append('};')
out.append('static const PointDef CH1_F2_PATROL[]={' + ','.join('{%.1ff,%.1ff}' % (px, py + OFF) for px, py in patrol2) + '};')
out.append('static const PointDef CH1_F2_NOTES[]={' + ','.join('{%.1ff,%.1ff}' % (nx, ny) for nx, ny in notes2) + '};')
open('src/floor2.h', 'w', encoding='utf-8').write('\n'.join(out) + '\n')
print('floor2.h yazıldı')
