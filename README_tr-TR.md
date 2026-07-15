# Velocity Car Race

**ISO C99** ile yazılmış, **OpenGL 1.0** kullanan retro tarzı 3B bir yarış
oyunudur. Tüm dokular, 3B modeller, müzikler ve ses efektleri çalışma
sırasında programın kendisi tarafından üretilir; hiçbir dış varlık
dosyası kullanılmaz.

## Özellikler

- Üç yarış türü: **tur yarışı** (1–9 tur), **kısa yarış** ve
  **düz yol yarışı**; her tür için gömülü 5 pist (toplam 15).
- Farklı son hız / yol tutuşu / fren özellikli 3 araba modeli ve
  yükseltilebilir parçalar (motor / lastik / fren, 3'er seviye).
- Otomatik veya manuel 6 ileri vites kutusu (manuelde varsayılan
  A / Z tuşları, değiştirilebilir).
- 33 araba rengi: siyah, beyaz, gri ve her ana ile ara rengin 5 tonu.
- Yarış içi göstergeler: sıralama tablosu, harita (başlangıç/bitiş
  çizgisi işaretli), hız göstergesi ve dikiz aynası — yarıştan önce veya
  yarış sırasında (F1–F4) açılıp kapatılabilir.
- Yapay zekâlı rakipler (0–7) — oyun bilgisayar oyuncusu olmadan da
  oynanabilir; ESC ile duraklatma menüsü (ayarlar dahil), yarış sonu
  skor tablosu.
- Menü sistemi: Oyun / Ayarlar (grafik, ses, klavye, dil, varsayılanlara
  dön) / Hakkında / Çıkış.
- Yordamsal müzik: dahili yazılım sentezleyicisiyle üretilen bir menü
  teması ve iki yarış teması; ayrıca motor, patinaj, rüzgâr, çarpışma ve
  arayüz sesleri.
- Diller: **İngiliz İngilizcesi**, **Amerikan İngilizcesi** (varsayılan),
  **Türkçe**.
- Ayarlar, çalıştırılabilir dosyanın bulunduğu dizindeki
  `velocity-car-race.cfg` dosyasına kaydedilir.

## Derleme

Bağımlılıklar (Debian/Ubuntu paket adları):

```
sudo apt install gcc make libgl1-mesa-dev libx11-dev libasound2-dev
sudo apt install gcc-mingw-w64                          # Windows derlemeleri
sudo dpkg --add-architecture i386 && sudo apt update    # 32-bit Linux derlemesi
sudo apt install gcc-multilib libgl1-mesa-dev:i386 \
                 libx11-dev:i386 libasound2-dev:i386
```

Hedefler:

```
make linux64  # 64-bit Linux (velocity-car-race-linux64)
make linux32  # 32-bit Linux (velocity-car-race-linux32)
make win64    # 64-bit Windows (velocity-car-race-win64.exe)
make win32    # 32-bit Windows (velocity-car-race-win32.exe)
make linux    # linux64 + linux32
make win      # win64 + win32
make          # hepsi (varsayılan, "make all" ile aynı)
```

Windows derlemeleri varsayılan olarak MinGW-w64 çapraz
derleyicilerini (`x86_64-w64-mingw32-gcc` / `i686-w64-mingw32-gcc`)
kullanır; `make win64 WIN64CC=...` ve `make win32 WIN32CC=...` ile
değiştirilebilir.

## Varsayılan denetimler

| Tuş         | İşlev           |
| ----------- | --------------- |
| Yön tuşları | Sürüş           |
| Boşluk      | El freni        |
| A / Z       | Vites yükselt / düşür (manuel vites) |
| F1–F4       | Göstergeleri aç/kapat |
| ESC         | Duraklat        |

Tüm sürüş tuşları *Ayarlar → Klavye* bölümünden değiştirilebilir.

## Lisans

Telif hakkı (c) 2026 Ercan Ersoy. MIT Lisansı altında yayımlanmıştır;
ayrıntılar için [LICENSE](LICENSE) dosyasına bakınız.
