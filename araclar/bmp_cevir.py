"""24-bit BMP dosyasını PNG'ye ya da WebP'ye çevirir.

Kullanım: python araclar/bmp_cevir.py girdi.bmp cikti.png

Pillow varsa onu kullanır. Yoksa PNG'yi yalnızca standart kütüphaneyle yazar;
WebP sıkıştırması standart kütüphanede olmadığı için Pillow ister.
"""

import struct
import sys
import zlib
from pathlib import Path


def bmp_oku(yol):
    """Sıkıştırmasız 24-bit BMP okur; (genişlik, yükseklik, üstten alta RGB satırlar) döner."""
    veri = Path(yol).read_bytes()
    if len(veri) < 54 or veri[:2] != b"BM":
        raise ValueError("BMP dosyası değil")
    piksel_basi = struct.unpack_from("<I", veri, 10)[0]
    genislik, yukseklik, _, bit, sikistirma = struct.unpack_from("<iiHHI", veri, 18)
    if bit != 24 or sikistirma != 0 or genislik <= 0 or yukseklik == 0:
        raise ValueError("yalnızca sıkıştırmasız 24-bit BMP destekleniyor")

    satir_bayt = (genislik * 3 + 3) // 4 * 4
    satir_sayisi = abs(yukseklik)
    if len(veri) < piksel_basi + satir_bayt * satir_sayisi:
        raise ValueError("dosya eksik (yarım yazılmış olabilir)")

    satirlar = []
    for i in range(satir_sayisi):
        bas = piksel_basi + i * satir_bayt
        satir = bytearray(veri[bas : bas + genislik * 3])
        satir[0::3], satir[2::3] = satir[2::3], satir[0::3]
        satirlar.append(bytes(satir))
    # Pozitif yükseklik, satırların alttan üste dizildiği anlamına gelir.
    if yukseklik > 0:
        satirlar.reverse()
    return genislik, satir_sayisi, satirlar


def png_yaz(yol, genislik, yukseklik, satirlar):
    def parca(tur, icerik):
        ozet = zlib.crc32(tur + icerik)
        return struct.pack(">I", len(icerik)) + tur + icerik + struct.pack(">I", ozet)

    baslik = struct.pack(">IIBBBBB", genislik, yukseklik, 8, 2, 0, 0, 0)
    # PNG her satırın başında filtre türü ister; 0 = filtresiz.
    ham = b"".join(b"\x00" + s for s in satirlar)
    Path(yol).write_bytes(
        b"\x89PNG\r\n\x1a\n"
        + parca(b"IHDR", baslik)
        + parca(b"IDAT", zlib.compress(ham, 9))
        + parca(b"IEND", b"")
    )


def cevir(girdi, cikti):
    uzanti = Path(cikti).suffix.lower()
    if uzanti not in (".png", ".webp"):
        raise ValueError("çıktı uzantısı .png ya da .webp olmalı")
    try:
        from PIL import Image
    except ImportError:
        if uzanti == ".webp":
            raise ValueError("WebP için Pillow gerekli; .png kullanın") from None
        png_yaz(cikti, *bmp_oku(girdi))
        return
    with Image.open(girdi) as resim:
        # Kayıpsız: sıkıştırma izi, render gürültüsüyle karıştırılmasın.
        secenek = {"lossless": True} if uzanti == ".webp" else {"optimize": True}
        resim.convert("RGB").save(cikti, **secenek)


def main():
    if len(sys.argv) != 3:
        print(__doc__, file=sys.stderr)
        return 2
    try:
        cevir(sys.argv[1], sys.argv[2])
    except (OSError, ValueError) as hata:
        print(f"HATA: {hata}", file=sys.stderr)
        return 1
    print(f"Tamam: {sys.argv[2]}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
