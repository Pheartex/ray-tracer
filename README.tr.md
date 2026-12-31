# Işın izleyici

C17 ile sıfırdan yazılmış bir ışın izleyici (ray tracer). Yalnızca standart C kütüphanesi ve
OpenMP kullanıyor; görüntü yazıcı, OBJ okuyucu, rastgele sayı üreteci ve hızlandırma ağacı
dahil her şey bu depoda.

![Sarnıç: su içinde kemerli sütunlar ve cam küre](gorseller/asama-13-sarnic.png)

- **Işık:** path tracing ile dolaylı aydınlatma, gölge, yansıma, cam
- **Geometri:** küre, sonsuz düzlem, üçgen, OBJ modelleri, formülle üretilen yüzeyler
- **Hız:** kutu ağacı (BVH) ve en çok 4 iş parçacığı
- **Tekrarlanabilirlik:** görüntü, iş parçacığı sayısından ve kesintilerden bağımsız olarak
  bayt bayt aynı

## Derleme ve çalıştırma

Windows ve MinGW-w64 gcc gerekiyor (14.2 ile denendi). Derleyicinin yeri `build.bat` içindeki
`MINGW` satırında yazılı; sizde başka yerdeyse orayı değiştirin. Komutlar proje klasöründe,
PowerShell'de çalışır.

| Komut | Ne yapar |
|---|---|
| `.\build.bat` | `build\isin.exe` dosyasını derler |
| `.\build.bat ciz` | Deneme sahnesini 320x180 çizer: `build\cikti.bmp` |
| `.\build.bat final sarnic` | Sahneyi tam kalitede çizer (1920x1080, 256 örnek); `domino` ve `kapadokya` da olur |
| `.\build.bat test` | Bütün testleri derler ve çalıştırır |
| `.\build.bat debug` | gdb ve UBSan için `build\isin_debug.exe` |
| `.\build.bat olcum` | BVH ölçümü, 40 saniye kadar |
| `.\build.bat gurultu` | Gürültü ve sekme ölçümü, 6 saniye kadar |
| `.\build.bat hizlanma` | İş parçacığı ölçümü, 15 saniye kadar |
| `.\build.bat veri` | Sitenin sahne verisini hesaplar: geometri, pişmiş dolaylı ışık, ışın yolları |
| `.\build.bat temizle` | `build` klasörünü, içindeki görüntülerle birlikte siler |

Kendi ayarlarınızla çizmek için:

```powershell
.\build.bat ciz build\deneme.bmp 640 360 4 yol 4 sarnic
```

Sırasıyla: çıktı dosyası, genişlik, yükseklik, ızgara (piksel başına ızgara x ızgara örnek),
yöntem (`yol` ya da gürültüsüz önizleme için `hizli`), iş parçacığı sayısı (1-4) ve sahne
(`ornek`, `sarnic`, `domino`, `kapadokya`).

BMP'yi PNG'ye çevirmek için (Python 3; Pillow varsa WebP de olur):

```powershell
python araclar\bmp_cevir.py build\deneme.bmp build\deneme.png
```

`final` render'ı 8 parçada çizer, her parçadan sonra 20 saniye mola verir. Yarıda kalırsa aynı
komut kaldığı satırdan sürdürür.

## Aşamalar

Görseller, ilgili aşama bittiğinde çizildi. 1. aşama (vektör işlemleri ve testleri) görüntü
üretmiyor.

| Aşama | Ne eklendi | Görsel |
|---|---|---|
| 0 | 24 bit BMP yazıcı. 321 piksel genişlik bilerek seçildi: satır dolgusu yanlışsa görüntü kayar | <img src="gorseller/asama-00.png" width="260" alt="Renk geçişi"> |
| 2 | Kamera: görüş açısı, bakış yönü, gökyüzü geçişi | <img src="gorseller/asama-02.png" width="260" alt="Gökyüzü geçişi"> |
| 3 | Küre kesişimi | <img src="gorseller/asama-03.png" width="260" alt="Düz renkli dört küre"> |
| 4 | Normaller, Lambert aydınlatması, sonsuz düzlem, damalı zemin | <img src="gorseller/asama-04.png" width="260" alt="Aydınlatılmış küreler"> |
| 5 | Gölge ışını ve epsilon | <img src="gorseller/asama-05.png" width="260" alt="Gölgeli küreler"> |
| 6 | Kenar yumuşatma ve sRGB dönüşümü | <img src="gorseller/asama-06.png" width="260" alt="Yumuşak kenarlı küreler"> |
| 7 | Yansıma, sekme sınırı | <img src="gorseller/asama-07.png" width="260" alt="Yansıtan küreler"> |
| 8 | Cam: Snell yasası, tam iç yansıma, Schlick yaklaşımı | <img src="gorseller/asama-08.png" width="260" alt="Cam küre"> |
| 9 | Path tracing ve kendi rastgele sayı üreteci | <img src="gorseller/asama-09.png" width="260" alt="Path tracing ile deneme sahnesi"> |
| 10 | Üçgen kesişimi ve OBJ okuyucu | <img src="gorseller/asama-10.png" width="260" alt="Dosyadan okunan yıldız modeli"> |
| 11 | Kutu ağacı (BVH); düğüm 61.440 üçgen | <img src="gorseller/asama-11.png" width="260" alt="Üçgenlerden kurulmuş düğüm"> |
| 12 | OpenMP. Her renk bir iş parçacığı: solda satırlar baştan eşit bölünmüş, sağda boşa çıkan sıradakini alıyor | <img src="gorseller/asama-12.png" width="260" alt="Satırların iş parçacıklarına dağılımı"> |

### 13. aşama: final sahneleri

Üçü de 1920x1080, piksel başına 256 örnek. Geometrinin tamamı kodla üretiliyor. Süreye derleme
ve toplam 140 saniye mola dahil.

| Sahne | Üçgen | Süre |
|---|---:|---:|
| Sarnıç (en üstteki görsel) | 579.328 | 7 dk 11 sn |
| Domino | 3.360 | 8 dk |
| Kapadokya | 931.168 | 8 dk 4 sn |

**Domino.** 280 taşın 78'i devrilmiş; her biri, sonrakine değdiği açıya kadar eğiliyor.

![Domino: devrilirken donmuş renkli taş sarmalı](gorseller/asama-13-domino.png)

**Kapadokya.** Arazi ve peri bacaları gürültü fonksiyonundan, suyun dalgası eğilmiş
normallerden geliyor.

![Kapadokya: göl kıyısında peri bacaları ve balonlar](gorseller/asama-13.png)

## Ölçümler

Intel Core i7-13650HX, Windows 11, gcc 14.2, `-O2`. Tarih 26 Aralık 2026. Süreler
bilgisayardan bilgisayara, hatta çalışmadan çalışmaya biraz değişir.

### BVH ne kazandırıyor?

`.\build.bat olcum`: 160x90, piksel başına 1 örnek, tek iş parçacığı.

| Üçgen | Ağacı kurma | Ağaçsız | Ağaçla | Kat | Farklı piksel |
|---:|---:|---:|---:|---:|---:|
| 240 | < 1 ms | 78 ms | 4,2 ms | 18 | 0 |
| 960 | < 1 ms | 377 ms | 5,5 ms | 69 | 0 |
| 3.840 | 1 ms | 1.716 ms | 6,5 ms | 264 | 0 |
| 15.360 | 7 ms | 6.907 ms | 7,3 ms | 941 | 0 |
| 61.440 | 29 ms | 27.076 ms | 8,6 ms | 3.159 | 0 |

Üçgen sayısı 256 katına çıkınca ağaçsız süre 348 katına, ağaçlı süre yalnızca 2 katına
çıkıyor. Son sütun, ağacın hiçbir pikseli değiştirmediğini gösteriyor.

### Gürültü örnek sayısıyla nasıl azalıyor?

`.\build.bat gurultu`: deneme sahnesi, 160x90, tek iş parçacığı. Gürültü, bağımsız iki
görüntünün farkından hesaplanan standart sapma.

| Piksel başına örnek | Gürültü | Bir öncekine oran | Süre |
|---:|---:|---:|---:|
| 1 | 0,1503 | | < 0,01 sn |
| 4 | 0,0692 | 2,17 | 0,01 sn |
| 16 | 0,0320 | 2,16 | 0,06 sn |
| 64 | 0,0153 | 2,10 | 0,23 sn |
| 256 | 0,0072 | 2,13 | 0,89 sn |

Kural: 4 kat örnek, yarı gürültü. Oranın 2'nin biraz üstünde olması, örneklerin piksele
ızgarayla dağıtılmasından; tümüyle rastgele noktalar kümelenip boşluk bırakabilirdi.

<img src="gorseller/asama-09-gurultu.png" width="640" alt="Aynı sahne 4, 16, 64 ve 256 örnekle">

### Sekme sınırı ne kadar ışık kaybettiriyor?

Aynı komutun ikinci tablosu. Program 8 sekmede duruyor.

| Sekme sınırı | 0 | 1 | 2 | 4 | 8 | 16 |
|---|---:|---:|---:|---:|---:|---:|
| Kaybolan ışık | %40,8 | %6,5 | %3,3 | %0,46 | %0,02 | %0,00 |

### İş parçacıkları ne kazandırıyor?

`.\build.bat hizlanma`: 320x180, 64 örnek, 61.440 üçgen. Komut yedi kez çalıştırıldı; tabloda
ortanca değerler ve hızlanmanın aralığı var.

| İş parçacığı | Süre | Hızlanma | En az - en çok | Verim | Farklı bayt |
|---:|---:|---:|---:|---:|---:|
| 1 | 1,867 sn | 1,00 | | %100 | 0 |
| 2 | 0,934 sn | 2,01 | 1,95 - 2,07 | %100 | 0 |
| 3 | 0,675 sn | 2,80 | 2,61 - 2,94 | %93 | 0 |
| 4 | 0,536 sn | 3,46 | 3,10 - 3,93 | %86 | 0 |

## Tasarım kararları

- **`double`, `float` değil.** Işınların kendi çıktığı yüzeye çarpma hatası küçülüyor. Kalan
  hatayı `1e-6`'lık epsilon karşılıyor ([sahne.h](src/sahne.h)).
- **Üçgen testi kenarların işaretine bakıyor.** Yaygın Möller-Trumbore yerine bu yöntem
  seçildi, çünkü komşu iki üçgen ortak kenarın yeri konusunda çelişemiyor ve ışın aralarından
  sızamıyor ([ucgen.c](src/ucgen.c)).
- **BVH yüzey alanına göre bölünüyor (SAH).** Üçgenleri ortadan ikiye bölmek boşlukları
  görmezdi ([bvh.c](src/bvh.c)).
- **Rastgele sayı tohumu piksel numarası.** Pikseller hangi sırayla ve hangi iş parçacığında
  çizilirse çizilsin sonuç değişmiyor ([cizim.c](src/cizim.c)).
- **Yarış durumu yok, kilit de yok.** İş parçacıkları sahneyi yalnızca okuyor ve her biri
  yalnızca kendi satırına yazıyor. Ortak bir yazma işaretçisi kullanılsaydı görüntü
  [böyle](gorseller/asama-12-yaris.png) çıkardı.
- **Parlak yüzeyde yansıma ile boya arasındaki seçim, taşıyabilecekleri ışıkla orantılı.**
  Domino zemininde 64 örnekteki kum, sabit olasılıklı seçime göre 6,9'dan 1,7'ye indi (255
  üzerinden) ve ortalama değişmedi ([yol.c](src/yol.c)).
- **Yarıda kalan render sürdürülebiliyor.** Biten her satır özetiyle birlikte diske yazılıyor;
  bozuk satır bulunursa çizim oradan sürüyor. Program 25 kez rastgele anda öldürüldü, sonuç
  kesintisiz çizilenle bayt bayt aynı çıktı ([kayit.c](src/kayit.c)).
- **En çok 4 iş parçacığı ve düşük öncelik.** Uzun render'larda dizüstünün ısınmasını
  sınırlamak için bilerek kondu.

## Testler

`.\build.bat test`, 21 test programında 3.390 kontrol çalıştırır. Programlar UBSan ile
derlenir, tanımsız davranış testi düşürür. Kod `-Wall -Wextra -Wshadow -Wconversion` ile
uyarısız derlenir.

Beklenen değerler elden geldiğince koddan bağımsız: formülü bilinen aydınlatmalar, elle
hesaplanmış kesişimler, domino taşları için ayrı bir çakışma testi. Testlerin gerçekten hata
yakaladığı, koda bilerek hata eklenerek de denendi.

## Kod düzeni

| Klasör | İçinde ne var |
|---|---|
| `src/` | Temel: `vec3`, `isin`, `rng`, `renk`, `bmp`, `dizi` |
| | Geometri: `kure`, `duzlem`, `ucgen`, `obj`, `bvh`, `yuzey`, `gurultu`, `dalga` |
| | Işık ve çizim: `malzeme`, `sahne`, `yol`, `kamera`, `cizim`, `render`, `kayit` |
| | Sahneler: `ornek`, `dekor`, `sarnic`, `domino`, `kapadokya` ve `main` |
| `test/` | `test_*.c` testler, `olcum_*.c` ölçümler |
| `modeller/` | Deneme sahnesindeki yıldızın OBJ dosyası |
| `araclar/` | BMP'yi PNG ya da WebP'ye çeviren Python betiği |
| `gorseller/` | Bu sayfadaki görüntüler |
| `web/` | Üç sahnenin içinde gezilen sitenin kaynağı (three.js, Vite). Metinler `web/index.html` içinde |
| `site/` | Aynı sitenin yayına hazır, derlenmiş hâli. Elle değiştirilmez, `web/` klasöründen üretilir |

## Site

Siteyi açmak için `SITE-BASLAT.bat` dosyasına çift tıklayın. 3B görünüm yerel bir sunucu ister;
[index.html](site/index.html) doğrudan açılırsa yalnızca yazılar ve görüntüler görünür.

Sayfadaki üç sahne programın kendi geometrisinden kuruluyor. Dolaylı ışık programın yol
izleyicisiyle önceden hesaplanıp köşelere yazılıyor (`build.bat veri`), doğrudan güneş ışığı
tarayıcıda gölge haritasıyla geliyor. Domino sahnesi ise tarayıcıda canlı olarak, ekran
kartında çalışan ayrı bir yol izleyiciyle çiziliyor.

```powershell
cd web
npm install
npm run dev
npm run build
```

`npm run dev` geliştirme sunucusunu açar, `npm run build` sonucu `site/` klasörüne yazar.

## Bilinen sınırlar

- Suyun yansıtma oranı sabit; gerçekte bakış açısı yataylaştıkça artar.
- Camın içinden geçen güneş ışığı yere odaklanmış parlak leke (kostik) düşürmüyor; cam,
  güneşin önünde ışığı kesen bir engel sayılıyor.
- OBJ dosyasından yalnızca köşeler ve yüzeyler okunuyor. Malzeme, kaplama ve köşe normalleri
  atlanıyor; ikiden çok üçgenli yüzeyler dışbükey olmalı.
- 9-12. aşama görselleri ve Kapadokya, parlak yüzey seçimi iyileştirilmeden önce çizildi.
  Şimdiki kodla çizilen görüntüde gürültü taneleri başka yerlere düşer; bayt bayt aynısı
  çıkmaz.

## Kaynaklar

Kod bu yayınlardan kopyalanmadı; kullanılan yöntemlerin ilk anlatıldığı ya da ayrıntısıyla
işlendiği yerler.

**Yöntemler**

- T. Whitted, "An improved illumination model for shaded display", *Communications of the ACM*
  23(6), 1980. [doi:10.1145/358876.358882](https://doi.org/10.1145/358876.358882).
  Yansıma ve kırılma ışınları, `hizli` yöntemi.
- J. T. Kajiya, "The rendering equation", *SIGGRAPH Computer Graphics* 20(4), 1986.
  [doi:10.1145/15886.15902](https://doi.org/10.1145/15886.15902). Path tracing.
- C. Schlick, "An inexpensive BRDF model for physically-based rendering", *Computer Graphics
  Forum* 13(3), 1994. [doi:10.1111/1467-8659.1330233](https://doi.org/10.1111/1467-8659.1330233).
  Camın yansıtma oranı.
- J. F. Blinn, "Simulation of wrinkled surfaces", *SIGGRAPH*, 1978.
  [doi:10.1145/800248.507101](https://doi.org/10.1145/800248.507101). Su dalgası.
- T. L. Kay, J. T. Kajiya, "Ray tracing complex scenes", *SIGGRAPH Computer Graphics* 20(4),
  1986. [doi:10.1145/15886.15916](https://doi.org/10.1145/15886.15916). Kutu testi.
- I. Wald, "On fast construction of SAH-based bounding volume hierarchies", *IEEE Symposium on
  Interactive Ray Tracing*, 2007.
  [doi:10.1109/RT.2007.4342588](https://doi.org/10.1109/RT.2007.4342588). Kovalı SAH.
- T. Möller, B. Trumbore, "Fast, minimum storage ray-triangle intersection", *Journal of
  Graphics Tools* 2(1), 1997.
  [doi:10.1080/10867651.1997.10487468](https://doi.org/10.1080/10867651.1997.10487468).
  Seçilmeyen üçgen testi.
- G. L. Steele, D. Lea, C. H. Flood, "Fast splittable pseudorandom number generators",
  *OOPSLA*, 2014. [doi:10.1145/2660193.2660195](https://doi.org/10.1145/2660193.2660195).
  SplitMix64.

**Biçimler ve genel başvuru**

- [Ray Tracing in One Weekend](https://raytracing.github.io/) ve
  [Physically Based Rendering](https://pbr-book.org/): konunun açık erişimli kitapları
- [BITMAPINFOHEADER](https://learn.microsoft.com/en-us/windows/win32/api/wingdi/ns-wingdi-bitmapinfoheader):
  BMP başlığı
- [Wavefront OBJ](https://paulbourke.net/dataformats/obj/): model dosyası biçimi
- [sRGB](https://www.w3.org/Graphics/Color/sRGB): renk dönüşümü
- [RFC 9923](https://www.rfc-editor.org/rfc/rfc9923): FNV-1a özeti
- [OpenMP](https://www.openmp.org/specifications/): iş parçacıkları
