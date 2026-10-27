# CarDrive

Unreal Engine 5 (C++) ile geliştirilen araba sürüş oyunu. Fizik için **Chaos Vehicles**, kontroller için **Enhanced Input** kullanılır.

## Gereksinimler

- Unreal Engine **5.7** (Epic Games Launcher)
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

## İlk sürüşe kadar (editörde)

1. **Araç mesh'i:** Kemikleri olan bir Skeletal Mesh gerekir (gövde kökü + 4 tekerlek kemiği). En hızlısı: Launcher'dan geçici bir **Vehicle** template projesi oluşturup `SportsCar` klasörünü *Migrate* ile bu projenin `Content`'ine taşımak.
2. Mesh için bir **Physics Asset** olduğundan emin ol (tekerlek gövdeleri *Kinematic*, gövde *Simulated*).
3. `Content/CarDrive/Blueprints` altında `CarDrivePawn`'dan türeyen **BP_Car** oluştur, Mesh'i ata. Tekerlek kemik isimleri farklıysa `Vehicle Movement > Wheel Setups`'tan düzelt (varsayılan: `Phys_Wheel_FL/FR/BL/BR`).
4. `CarDriveGameMode`'dan **BP_CarDriveGameMode** türet, *Default Pawn Class* = `BP_Car`. Project Settings > Maps & Modes'dan bunu seç.
5. Bir zemin + Player Start içeren test haritası oluştur (`Content/CarDrive/Maps/L_TestTrack`), *Editor Startup Map* ve *Game Default Map* olarak ayarla.

## Yol haritası

- [ ] Test pisti ve ilk araç
- [ ] UMG hız göstergesi (debug HUD yerine)
- [ ] Motor sesi (RPM'e bağlı)
- [ ] Tur/zaman sistemi, checkpoint'ler
- [ ] Ana menü, ayarlar
- [ ] Birden fazla araç ve araç seçimi

## Not

Proje OneDrive klasöründe duruyor. OneDrive senkronizasyonu `Intermediate/`, `Saved/` gibi klasörlerde dosya kilitleme sorunlarına yol açabilir; sorun yaşarsan projeyi OneDrive dışında bir klasöre (ör. `C:\Dev\cardrive`) klonla.
