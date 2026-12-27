"""sid/ klasöründeki .sid dosyalarını ESP32 programına gömülecek tunes.h dosyasına çevirir.
Kullanım: python3 tools/sid2h.py sid tdisplay_sid/tunes.h"""
import sys, os, re

kaynak, hedef = sys.argv[1], sys.argv[2]
dosyalar = sorted(f for f in os.listdir(kaynak) if f.lower().endswith(".sid"))
satirlar = ["// Otomatik üretildi: tools/sid2h.py", "#pragma once", "#include <stdint.h>", ""]
kayitlar = []
for i, ad in enumerate(dosyalar):
    veri = open(os.path.join(kaynak, ad), "rb").read()
    if veri[:4] not in (b"PSID", b"RSID"):
        print(f"ATLANDI (SID değil): {ad}")
        continue
    if len(veri) > 65536:
        print(f"ATLANDI (çok büyük): {ad}")
        continue
    degisken = f"sid_{i}"
    hex_ = ",".join(f"0x{b:02x}" for b in veri)
    satirlar.append(f"// {ad}")
    satirlar.append(f"static const uint8_t {degisken}[] = {{{hex_}}};")
    kayitlar.append((degisken, len(veri), veri[:4].decode()))
    print(f"{ad}: {len(veri)} bayt ({veri[:4].decode()})")
satirlar.append("")
satirlar.append("struct SidDosya { const uint8_t* veri; uint32_t boyut; };")
satirlar.append("static const SidDosya SID_DOSYALAR[] = {")
for d, n, _ in kayitlar:
    satirlar.append(f"  {{{d}, {n}}},")
satirlar.append("};")
satirlar.append(f"static const int SID_SAYISI = {len(kayitlar)};")
open(hedef, "w").write("\n".join(satirlar) + "\n")
print(f"{hedef}: {len(kayitlar)} dosya")
