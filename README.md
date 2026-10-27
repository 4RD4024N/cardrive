# CarDrive

Unreal Engine 5 (C++) ile geliştirilen araba sürüş oyunu. Fizik için **Chaos Vehicles**, kontroller için **Enhanced Input** kullanılır.

## Gereksinimler

- Unreal Engine **5.8** (Epic Games Launcher)
- Visual Studio 2022/2026: "Game development with C++" iş yükü + Windows SDK
- Git LFS (`git lfs install`)

> Farklı bir motor sürümü kullanıyorsan `CarDrive.uproject` > sağ tık > **Switch Unreal Engine version**.

## Kurulum

```bash
git clone https://github.com/4RD4024N/cardrive.git
cd cardrive
git lfs install
git lfs pull
```

1. `CarDrive.uproject` > sağ tık > **Generate Visual Studio project files**
2. `CarDrive.sln`'i aç, `Development Editor | Win64` ile derle (F5 editörü açar)

## Kod yapısı

| Dosya | Görev |
|---|---|
| `Source/CarDrive/Public/CarDrivePawn.h` | Araç: kameralar (takip + iç), motor/şanzıman/diferansiyel ayarları, girdiler |
| `Source/CarDrive/Public/CarDriveWheels.h` | Ön/arka tekerlek sınıfları (direksiyon, el freni, sürtünme) |
| `Source/CarDrive/Public/CarDriveGameMode.h` | Varsayılan pawn ve HUD |
| `Source/CarDrive/Public/CarDriveHUD.h` | Geçici debug HUD: hız, vites, RPM |

## Kontroller

Input asset'leri atanmamışsa `ACarDrivePawn` bunları çalışma anında kendisi oluşturur. Kendi `IMC_`/`IA_` asset'lerini BP'nin **Input** kategorisinden atayarak bunları geçersiz kılabilirsin.

| Eylem | Klavye | Gamepad |
|---|---|---|
| Gaz | W / ↑ | Sağ tetik |
| Fren / geri | S / ↓ | Sol tetik |
| Direksiyon | A D / ← → | Sol analog |
| El freni | Space | A |
| Kamera bakış | Fare | Sağ analog |
| Kamera değiştir | C | Y |
| Aracı düzelt | R | Back |
| Menü (araç, hava, saat, grafik ayarları) | Esc / F10* | Start |

\* Editörde (PIE) Esc oturumu kapatır; orada F10 kullan.

## Araçlar

Esc menüsünün en üstündeki **Araç** satırından seçilir; araç yerinde değişir ve seçim kaydedilir (bir sonraki açılışta o araçla başlanır).

| # | Araç | Gövde / renk | Sürüş | Ses kaydı (banka) |
|---|---|---|---|---|
| 0 | **Spor (V8 biturbo)** | Spor, turuncu | Arkadan itiş, 750 Nm, 7000 devir | Temerario dyno (`Sports`, yerel) |
| 1 | **Arazi (4x4)** | Arazi buggy | 4x4, 50 cm tekerlek, uzun süspansiyon | 4WD Engine & Rev (`Offroad`, CC0) |
| 2 | **Ralli (V6 biturbo)** | Spor, metalik mavi | Dört çeker, 8200 devir | GT-R dyno (`Rally`, yerel) |
| 3 | **Süper (V12)** | Spor, yeşil | Dört çeker, 720 Nm, 8500 devir | Aventador S + SVJ (`V12`, yerel) |
| 4 | **Drag (Supra 2JZ)** | Spor, beyaz | Arkadan itiş, 1400 Nm (5000 üstü turbo) | 1687whp Supra dyno (`Supra`, yerel) |
| 5 | **Sedan (V10)** | Spor, metalik siyah | Arkadan itiş, 8250 devir | E60 M5 dyno (`M5`, yerel) |
| 6 | **GT (Boxer 6)** | Spor, gümüş | Arkadan itiş, 9000 devir | GT3 RS (`GT3`, yerel) |
| 7 | **Klasik yarış** | Spor, kırmızı | Arkadan itiş, 380 Nm | Vintage race car (`Classic`, CC0) |
| 8 | **Kompakt (Boxer 4)** | Spor, sarı | Arkadan itiş, 260 Nm, 7500 devir | FR-S dyno ×2 (`Boxer`, CC0 + CC BY) |
| 9 | **Tuner (turbo)** | Spor, mor | Dört çeker, 450 Nm | Import turbo dyno (`Tuner`, CC0) |
| 10 | **Kas (V8)** | Spor, lacivert | Arkadan itiş, 850 Nm | V8 revs ×2 (`Muscle`, yerel) |

Kaynaklar ve lisanslar: [CREDITS.md](CREDITS.md). "Yerel" kayıtlar git'e girmez; yoksa araç sentezlenmiş sese geçer.

### Motor sesi

Motor sesleri **gerçek kayıtlardan granüler olarak** üretilir: kayıt analiz edilir (her 10 ms için devir ve gaz altında / bırakılmış; sonuç `Saved/EngineAudioCache`'te saklanır), oyunda anlık devre ve gaza uyan kısa taneler perde düzeltilerek çalınır. Kayıtta o devirde istenen yük tipi yoksa diğer tip, o da çok uzaksa (perde ×2'den fazla) sentez kullanılır.

Yeni kayıt eklemek: ham dosyayı `Source/Audio/`'ya koy, `Scripts/PrepareEngineAudio.ps1` içindeki tabloya ekle ve çalıştır (ffmpeg gerekir). Lisanssız kayıtlar `EngineAudio_Local/`'a gider ve **git'e girmez** — oyunu dağıtacaksan bunları lisanslı kayıtlarla değiştir. En iyi kaynak: kesmeye kadar çıkan dyno çekişi + rölanti kaydı.

Konsoldan: `CarDriveCar 0-10`, `CarDriveCarTour` (her aracı sürüp `Saved/Screenshots/CarTour/` altına kare, `Saved/Audio/CarTour/` altına motor sesi WAV'ı yazar ve çıkar).

## Hava durumu

Esc menüsünden **Hava durumu** ve **Günün saati** seçilir; geçiş birkaç saniyede yumuşakça olur ve menü açıkken arkada izlenebilir.

| Hava | Etki |
|---|---|
| Açık / Parçalı bulutlu | Volumetrik bulut örtüsü, güçlü güneş |
| Kapalı | Kalın bulut katmanı, dağınık ışık, yumuşak gölgeler |
| Sisli | Yoğun yükseklik sisi + volumetrik sis |
| Yağmurlu | Yağmur çizgileri, ıslak/koyu asfalt, ışın izlemeli yansıyan su birikintileri |
| Fırtına | Yağmurlu + fırtına bulutları ve şimşek çakmaları |
| Karlı | Kar yağışı, yukarı bakan yüzeylerde kar örtüsü |

Günün saati: Sabah, Öğle, Akşamüstü, Gün batımı, Gece. Konsoldan (geliştirme): `CarDriveWeather 0-6`, `CarDriveTime 0-4`, `CarDriveWeatherTour` (tüm kombinasyonlardan `Saved/Screenshots/WeatherTour/` altına kare alır ve çıkar).

## Grafik

- Lumen GI + yansımalar, **donanımsal ışın izleme** (RTX/RDNA2+; desteklenmeyen GPU'da yazılımsal Lumen), Virtual Shadow Maps, TSR, DX12 SM6.
- `L_TestTrack`: dünya koordinatlı gürültülü asfalt/beton malzemeleri (`M_Surface` + `MI_*`), alçak açılı sıcak güneş, volumetrik sis ve bulutlar, unbound post-process (Lumen kalite 2, local exposure, hafif motion blur).
- **Grafik ayarları** (Esc menüsü → Grafik ayarları): ekran modu, çözünürlük, render çözünürlüğü (%50–100, TSR), VSync, FPS limiti, genel kalite ön ayarı + 10 ayrı kalite grubu, AA yöntemi, hareket bulanıklığı, ışın izleme. *Otomatik algıla* donanım benchmark'ı çalıştırır. Ayarlar `Saved/Config/Windows/GameUserSettings.ini`'ye kaydedilir; menü *Uygula* denmeden kapatılırsa değişiklikler geri alınır.

## Test pisti ve araç

Proje hazır sürülebilir durumda: editör `L_TestTrack` ile açılır, **Play** (Alt+P) ile sür.

| Asset | Açıklama |
|---|---|
| `Content/Vehicles/SportsCar/` | UE Vehicle template'inin SportsCar'ı (mesh, physics asset, AnimBP, malzemeler) |
| `Content/CarDrive/Blueprints/BP_Car` | `CarDrivePawn` + `SKM_SportsCar` + `ABP_SportsCar` |
| `Content/CarDrive/Blueprints/BP_CarDriveGameMode` | Default Pawn = `BP_Car`; proje varsayılan GameMode'u |
| `Content/CarDrive/Maps/L_TestTrack` | 400×400 m grid zemin, kenar duvarları, rampa, 8 slalom dubası, Lumen gökyüzü/güneş |

BP'ler ve harita `Scripts/SetupTestTrack.ps1` (→ `Scripts/Editor/setup_test_track.py`) ile üretildi; script tekrar çalıştırılabilir (BP'leri günceller, var olan haritaya dokunmaz). Başka bir araç mesh'i kullanırsan tekerlek kemik isimlerini `Vehicle Movement > Wheel Setups`'tan düzelt (varsayılan: `Phys_Wheel_FL/FR/BL/BR`).

## Yol haritası

- [x] Test pisti ve ilk araç
- [x] Grafik ayarları menüsü
- [ ] UMG hız göstergesi (debug HUD yerine)
- [ ] Motor sesi (RPM'e bağlı)
- [ ] Tur/zaman sistemi, checkpoint'ler
- [ ] Ana menü, ayarlar
- [ ] Birden fazla araç ve araç seçimi

## Not

Proje OneDrive klasöründe duruyor. OneDrive senkronizasyonu `Intermediate/`, `Saved/` gibi klasörlerde dosya kilitleme sorunlarına yol açabilir; sorun yaşarsan projeyi OneDrive dışında bir klasöre (ör. `C:\Dev\cardrive`) klonla.
