from pathlib import Path
D = {
 "p_stairs": ("Merdiveni kullan", "Use the stairs"),
 "stairsUp": ("Üst kata çıktın.", "You climbed to the upper floor."),
 "stairsDown": ("Zemin kata indin.", "You went down to the ground floor."),
 "needVaultKey": ("Çelik kaplı kapı kilitli. Anahtarı bu katta değil... üst katta olmalı.", "The steel-plated door is locked. The key is not on this floor... it must be upstairs."),
 "it_kapi_v": ("KASA ODASI ANAHTARI", "VAULT ROOM KEY"),
 "it_kapi_v_d": ("Çelik kaplı kapının ince, çift dişli anahtarı. Üst katta, tozlu bir eşyanın içinde duruyordu.", "The slim, double-toothed key to the steel-plated door. It lay in a dusty piece of furniture upstairs."),
 "it_bos_a": ("KIRIK MÜHÜR", "BROKEN SEAL"), "it_bos_a_d": ("Aile armalı mum mühürünün kırık yarısı.", "Half of a broken wax seal bearing a family crest."),
 "it_bos_b": ("SOLMUŞ FOTOĞRAF", "FADED PHOTOGRAPH"), "it_bos_b_d": ("Yüzler silinmiş. Arkasında tek bir tarih var.", "The faces have faded. Only a date remains on the back."),
 "it_bos_c": ("ÇÜRÜMÜŞ MUM", "ROTTEN CANDLE"), "it_bos_c_d": ("Yarısı erimiş, hâlâ yağ kokuyor.", "Half melted, still smelling of tallow."),
 "it_bos_d": ("ESKİ MADALYA", "OLD MEDAL"), "it_bos_d_d": ("Kararmış pirinç. Üstündeki yazı okunmuyor.", "Tarnished brass. The inscription is unreadable."),
 "it_bos_e": ("BOŞ İLAÇ ŞİŞESİ", "EMPTY MEDICINE BOTTLE"), "it_bos_e_d": ("Etiketi dökülmüş. İçinde acı bir koku kalmış.", "The label has peeled away. A bitter smell lingers inside."),
 "it_bos_f": ("YIRTIK MEKTUP", "TORN LETTER"), "it_bos_f_d": ("Yalnızca bir cümle okunuyor: 'Merdivenden sakın inme.'", "Only one line is legible: 'Never go down the stairs.'"),
}
root = Path(__file__).resolve().parent.parent / "data" / "lang"
for idx, lang in ((0, "tr"), (1, "en")):
    f = root / f"extra_{lang}.tsv"
    keep = [l for l in f.read_text(encoding="utf-8").splitlines() if l.split("\t")[0] not in D]
    f.write_text("\n".join(keep + [f"{k}\t{v[idx]}" for k, v in D.items()]) + "\n", encoding="utf-8")
print(len(D))
