"""site_verisi.exe'nin build/ içine yazdıklarını sitenin kullandığı biçime çevirir."""
import gzip
import pathlib

from PIL import Image

KOK = pathlib.Path(__file__).resolve().parent.parent
HEDEF = KOK / "web" / "public" / "veri"
HEDEF.mkdir(parents=True, exist_ok=True)

for kaynak in sorted((KOK / "build").glob("veri_*.bin")):
    ham = kaynak.read_bytes()
    hedef = HEDEF / (kaynak.stem.removeprefix("veri_") + ".dat")
    # mtime=0: aynı veri hep aynı dosyayı versin.
    hedef.write_bytes(gzip.compress(ham, 9, mtime=0))
    print(f"{hedef.name}: {len(ham) / 1e6:.1f} MB -> {hedef.stat().st_size / 1e6:.2f} MB")

for kaynak in sorted((KOK / "build").glob("pano_*.bmp")):
    hedef = HEDEF / (kaynak.stem.replace("_", "-") + ".webp")
    Image.open(kaynak).save(hedef, quality=86, method=6)
    print(f"{hedef.name}: {hedef.stat().st_size / 1e3:.0f} KB")
