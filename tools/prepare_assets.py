"""Orijinal oyun zip'ini indirir ve yeni motorun kullandığı biçime çevirir.
Gerekenler: Python 3.9+, ffmpeg, Pillow, fonttools.
kullanım: python tools/prepare_assets.py --out dist/game [--zip yerel.zip]
"""
import argparse, json, os, re, shutil, subprocess, sys, tempfile, unicodedata, urllib.error, urllib.parse, urllib.request, zipfile
from pathlib import Path
from PIL import Image

ZIP_URL = os.environ.get("ZIP_URL") or "https://github.com/DestroyHolding/gulyabani/releases/download/%C3%9C%C5%9F/GULYABANI.Copy.zip"
FONT_JA = "https://raw.githubusercontent.com/google/fonts/main/ofl/notosansjp/NotoSansJP%5Bwght%5D.ttf"
ROOT = Path(__file__).resolve().parent.parent


class _NoRedirect(urllib.request.HTTPRedirectHandler):
    def redirect_request(self, *a, **k):
        return None

REPOS = [r for r in (os.environ.get("ZIP_REPO"), os.environ.get("GITHUB_REPOSITORY"),
                     "DestroyHolding/gulyabani", "DestroyHolding/-") if r]
ASSET = "GULYABANI.Copy.zip"
ASSET_RE = re.compile(r"GULYABANI.*\.zip$", re.I)

def download(url, dest):
    """Orijinal zip'i release'lerden bulup indirir (özel repo dahil, tag/repo fark etmez).
    Token: ASSETS_TOKEN / GH_TOKEN / GITHUB_TOKEN."""
    token = os.environ.get("ASSETS_TOKEN") or os.environ.get("GH_TOKEN") or os.environ.get("GITHUB_TOKEN")
    if not token:
        urllib.request.urlretrieve(url, dest)
        return
    hdr = {"Authorization": f"Bearer {token}", "X-GitHub-Api-Version": "2022-11-28",
           "User-Agent": "gulyabani-build"}
    js = {**hdr, "Accept": "application/vnd.github+json"}
    report = []
    for repo in REPOS:
        api = f"https://api.github.com/repos/{repo}"
        try:
            rels = json.load(urllib.request.urlopen(urllib.request.Request(f"{api}/releases?per_page=100", headers=js)))
        except urllib.error.HTTPError as e:
            report.append(f"{repo}: erişilemedi (HTTP {e.code})")
            continue
        report.append(f"{repo}: {[(r['tag_name'], [x['name'] for x in r['assets']]) for r in rels]}")
        asset = None
        for pred in (lambda n: n == ASSET, lambda n: bool(ASSET_RE.search(n))):
            for r in rels:
                for x in r["assets"]:
                    if pred(x["name"]):
                        asset = x
                        break
                if asset:
                    break
            if asset:
                break
        if not asset:
            continue
        print("bulundu:", repo, asset["name"])
        req = urllib.request.Request(f"{api}/releases/assets/{asset['id']}",
                                     headers={**hdr, "Accept": "application/octet-stream"})
        try:
            resp = urllib.request.build_opener(_NoRedirect).open(req)
        except urllib.error.HTTPError as e:
            if e.code not in (301, 302, 303, 307, 308):
                raise
            resp = urllib.request.urlopen(urllib.request.Request(e.headers["Location"],
                                          headers={"User-Agent": "gulyabani-build"}))
        with resp, open(dest, "wb") as f:
            shutil.copyfileobj(resp, f)
        return
    sys.exit(f"'{ASSET}' hiçbir release'te bulunamadı.\n  " + "\n  ".join(report))

def find_local_dir():
    """Depoya ayıklanıp yüklenmiş orijinal oyunu (yanyana assets/ ve sesler/ klasörleri) bulur."""
    skip = {".git", "dist", "msix", "node_modules", "src", "tools", "packaging", "data"}
    def ok(d):
        names = {x.name.casefold() for x in d.iterdir() if x.is_dir()}
        return "assets" in names and "sesler" in names
    if ok(ROOT):
        return ROOT
    for d in sorted(ROOT.rglob("*")):
        if d.is_dir() and not (skip & set(d.relative_to(ROOT).parts)) \
                and len(d.relative_to(ROOT).parts) <= 3 and ok(d):
            return d
    return None

def find_local_zip():
    """Depoya yüklenmiş orijinal oyun zip'ini (içinde assets/ ve sesler/ olan) bulur."""
    skip = {".git", "dist", "build", "msix", "node_modules"}
    for z in sorted(ROOT.rglob("*.zip")):
        if skip & set(z.relative_to(ROOT).parts):
            continue
        if not zipfile.is_zipfile(z):
            print("atlandı (zip değil / LFS işaretçisi olabilir):", z)
            continue
        with zipfile.ZipFile(z) as zf:
            names = [n.replace("\\", "/").casefold() for n in zf.namelist()]
        if any(n.startswith("assets/") or "/assets/" in n for n in names) and any("sesler/" in n for n in names):
            print("depodaki zip kullanılıyor:", z)
            return z
    return None

def fix_name(info):
    """UTF-8 bayrağı olmayan zip'lerde Python adı cp437 sanır; Türkçe harfler (İ, ı, ş) bozulur."""
    n = info.filename
    if info.flag_bits & 0x800:
        return n
    try:
        raw = n.encode("cp437")
    except UnicodeEncodeError:
        return n
    for enc in ("utf-8", "cp857", "cp1254"):
        try:
            return raw.decode(enc)
        except UnicodeDecodeError:
            pass
    return n

def safe_extract(zpath, dest):
    dest = Path(dest).resolve()
    with zipfile.ZipFile(str(zpath)) as z:
        for info in z.infolist():
            if info.is_dir():
                continue
            target = (dest / fix_name(info).replace("\\", "/")).resolve()
            if dest not in target.parents:
                continue
            target.parent.mkdir(parents=True, exist_ok=True)
            with z.open(info) as r, open(target, "wb") as f:
                shutil.copyfileobj(r, f)

def norm(s):
    return unicodedata.normalize("NFC", s.replace("\\", "/")).casefold()

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", default="dist/game")
    ap.add_argument("--zip")
    a = ap.parse_args()
    out = Path(a.out)
    tmp = Path(tempfile.mkdtemp())
    src = None if a.zip else find_local_dir()
    if src:
        print("depodaki klasör kullanılıyor:", src)
        skip = {".git", "dist", "msix", "node_modules"}
        files = {norm(str(p.relative_to(src))): p for p in src.rglob("*")
                 if p.is_file() and not (skip & set(p.relative_to(src).parts))}
    else:
        zpath = a.zip or find_local_zip()
        if not zpath:
            zpath = tmp / "orig.zip"
            print("indiriliyor:", ZIP_URL)
            try:
                download(ZIP_URL, zpath)
            except SystemExit:
                raise
            except Exception as e:
                sys.exit(f"HATA: oyun zip'i indirilemedi ({e}).\nZIP_URL: {ZIP_URL}\n"
                         "Zip'i reponun Releases bölümüne yükleyin (adı GULYABANI ile başlasın) ya da "
                         "Secrets'a ZIP_TOKEN, Variables'a ZIP_REPO (sahip/repo) ekleyin.")
        src = tmp / "src"
        safe_extract(zpath, src)
        root = src
        for d in [src] + sorted(p for p in src.rglob("*") if p.is_dir()):
            names = {x.name.casefold() for x in d.iterdir() if x.is_dir()}
            if "assets" in names and "sesler" in names:
                root = d
                break
        print("zip kökü:", root)
        files = {norm(str(p.relative_to(root))): p for p in root.rglob("*") if p.is_file()}
    missing = []

    def find(rel):
        p = files.get(norm(rel))
        if not p:
            missing.append(rel)
        return p

    for d in ("img/hand", "img/reload", "audio", "video"):
        (out / d).mkdir(parents=True, exist_ok=True)

    def image(rel, name):
        p = find(rel)
        if p:
            Image.open(p).convert("RGBA").save(out / "img" / name)

    for n in ("idle walkleft walkright runleft runright door indoor outdoor drawer cabinet wardrobe "
              "wardrobeexit1 wardrobeexit2 wardrobeexit3 walllight icon").split():
        image(f"assets/{n}.png", f"{n}.png")
    for i in (1, 2):
        image(f"assets/jumpscare/jumpscare{i}.png", f"jumpscare{i}.png")
    for i in range(1, 6):
        image(f"cutscenes/cutscene{i}.png", f"cutscene{i}.png")
    for i in range(16):
        image("assets/hand/hand.png" if i == 0 else f"assets/hand/hand {i + 1 if i < 15 else 15}.png", f"hand/{i}.png")
    for i in range(54):
        image(f"assets/hand/reloadanim/hand{i or ''}.png", f"reload/{i}.png")

    audio = {n: f"sesler/{n}" for n in (
        "ambient.mp3 ambient2.mp3 gulyabaniayaksesi.mp3 hiding.mp3 hiding2.mp3 jumpscare1.mp3 jumpscare2.mp3 "
        "jumpscare3.mp3 jumpscare4.mp3 key1.mp3 key2.mp3 kovalamaca.mp3 lamp.mp3 lockeddoor.mp3 opendoor.mp3 "
        "opendoorlock.mp3 opendrawer.mp3 openwardrobe.mp3 reload.mp3").split()}
    audio.update({"menu.mp3": "sesler/GULYABANİ MAIN MENU.mp3", "narration.mp3": "hikayeanlatimi.mp3",
                  "death.mp3": "sesler/breath/death.mp3", "escape.mp3": "sesler/breath/escapist.mp3",
                  "breath_tired.mp3": "sesler/breath/escape1.mp3", "breath_hide.mp3": "sesler/breath/hiding.mp3"})
    audio.update({f"whisper{i}.mp3": f"sesler/Uzak Fısıltı/{i}.mp3" for i in range(1, 15)})
    for name, rel in audio.items():
        p = find(rel)
        if p:
            shutil.copyfile(p, out / "audio" / name)

    ff = shutil.which("ffmpeg")
    if not ff:
        sys.exit("ffmpeg bulunamadı")
    videos = {"logo": "anim/Destroy Logo Animation.mp4",
              "mainmenu": "anim/mainmenu.mp4", "cutscene": "cutscenes/1.mp4"}
    for name, rel in videos.items():
        p = find(rel)
        if not p:
            continue
        print("video:", name)
        subprocess.run([ff, "-y", "-loglevel", "error", "-i", str(p), "-an", "-vf",
                        "scale=w='min(1280,iw)':h=-2,fps=30,format=yuv420p", "-c:v", "mpeg1video", "-q:v", "4",
                        "-f", "mpeg", str(out / "video" / f"{name}.mpg")], check=True)
        if name != "mainmenu":  # menü videosu sessiz oynar, müziği ayrıdır
            r = subprocess.run([ff, "-y", "-loglevel", "error", "-i", str(p), "-vn", "-c:a", "libvorbis", "-q:a", "5",
                                str(out / "audio" / f"{name}.ogg")])
            if r.returncode:
                print("  (ses kanalı yok)")

    shutil.copytree(ROOT / "data", out / "data", dirs_exist_ok=True)
    try:
        var = tmp / "ja.ttf"
        urllib.request.urlretrieve(FONT_JA, var)
        # değişken yazı tipinden okunaklı (500) ağırlığı sabitle
        from fontTools.ttLib import TTFont
        from fontTools.varLib.instancer import instantiateVariableFont
        instantiateVariableFont(TTFont(var), {"wght": 500}).save(out / "data/fonts/NotoSansJP.ttf")
    except Exception as e:
        print("uyarı: Japonca yazı tipi indirilemedi:", e)

    # Windows simgesi ve Store görselleri
    ico = find("build/icon.ico")
    if ico:
        shutil.copyfile(ico, ROOT / "packaging/icon.ico")
    store = ROOT / "packaging/store"
    store.mkdir(parents=True, exist_ok=True)
    for n in ("Square150x150Logo", "Square44x44Logo", "StoreLogo", "Wide310x150Logo"):
        p = find(f"build/{n}.png")
        if p:
            shutil.copyfile(p, store / f"{n}.png")
    shutil.rmtree(tmp, ignore_errors=True)
    if missing:
        sys.exit("eksik dosyalar:\n  " + "\n  ".join(missing))
    print("varlıklar hazır:", out)

if __name__ == "__main__":
    main()
