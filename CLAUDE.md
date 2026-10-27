# CarDrive — geliştirme ortamı

Unreal Engine 5.8 C++ projesi (Windows, VS Code). Tek modül: `Source/CarDrive` (Chaos Vehicles + Enhanced Input).

## Kurulu araçlar

| Araç | Konum / sürüm | Not |
|---|---|---|
| Unreal Engine | `D:\UE_5.8` (5.8.4) | `CarDrive.uproject` → `EngineAssociation: 5.8` |
| Visual Studio Community 2026 | `D:\VS`, MSVC **14.51.36231**, Windows SDK 10.0.26100 | UE 5.8'in tercihi 14.50; 14.51 çalışıyor ama "not preferred" uyarısı verir |
| LLVM / clang + clangd | `C:\Program Files\LLVM` (**20.1.8**) | clang DB üretimi ve clangd için; UE 5.8 clang 20.1.x tercih ediyor |
| .NET | UE'nin kendi SDK'sı (`Engine\Binaries\ThirdParty\DotNet\10.0`) | Ayrı kurulum gerekmez |
| VS Code eklentileri | `llvm-vs-code-extensions.vscode-clangd`, `ms-vscode.cpptools` | cpptools sadece `cppvsdbg` debugger için; IntelliSense'i kapalı |

İsteğe bağlı: önerilen MSVC 14.50 toolset'ini eklemek için **Visual Studio'yu kapatıp**:

```powershell
& "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\setup.exe" modify --installPath "D:\VS" --add Microsoft.VisualStudio.Component.VC.14.50.18.0.x86.x64 --add Microsoft.VisualStudio.Component.VC.14.50.18.0.ATL --quiet --norestart
```

## ÖNEMLİ: her şey `C:\Dev\cardrive` üzerinden

Gerçek klasör `C:\Users\arda0\OneDrive\Masaüstü\cardrive`. UBT `.rsp` dosyalarını BOM'suz UTF-8 yazıyor, cl.exe ise sistem kod sayfasıyla (1254) okuyor → `Masaüstü` yolu bozuluyor ve PCH derlemesi `C1083` ile düşüyor. Bu yüzden ASCII bir junction kullanılıyor:

```powershell
New-Item -ItemType Junction -Path C:\Dev\cardrive -Target "C:\Users\arda0\OneDrive\Masaüstü\cardrive"
```

- Build, proje dosyası ve clang DB üretimi **daima** `C:\Dev\cardrive\CarDrive.uproject` ile yapılmalı.
- VS Code'da `C:\Dev\cardrive\CarDrive.code-workspace` açılmalı (compile_commands.json'daki yollar `C:/Dev/cardrive/...`).
- OneDrive yolundan build alınmışsa `Intermediate\Build` silinip junction yolundan tekrar derlenmeli (eski makefile/rsp'ler bozuk yolu tutar).

## Komutlar

```powershell
# Development Editor derle (VS Code: Ctrl+Shift+B → "CarDrive: Build Editor (Development)")
& D:\UE_5.8\Engine\Build\BatchFiles\Build.bat CarDriveEditor Win64 Development -project="C:\Dev\cardrive\CarDrive.uproject" -waitmutex

# VS Code proje dosyaları + compile_commands.json + workspace yaması (yeni .h/.cpp, Build.cs değişikliği sonrası)
powershell -NoProfile -ExecutionPolicy Bypass -File C:\Dev\cardrive\Scripts\RegenerateVSCode.ps1
```

Script'in yaptığı (elle gerekirse):

```powershell
$B = "D:\UE_5.8\Engine\Build\BatchFiles\Build.bat"
& $B -projectfiles -project="C:\Dev\cardrive\CarDrive.uproject" -game -engine -VSCode
& $B -mode=GenerateClangDatabase -project="C:\Dev\cardrive\CarDrive.uproject" CarDriveEditor Win64 Development -OutputDir="C:\Dev\cardrive"
# + CarDrive.code-workspace içine C_Cpp.intelliSenseEngine=disabled ve clangd ayarlarını yazar (UBT her üretimde siler)
```

clangd'yi tek dosyada doğrulamak: `& "C:\Program Files\LLVM\bin\clangd.exe" --check=C:\Dev\cardrive\Source\CarDrive\Private\CarDrivePawn.cpp --compile-commands-dir=C:\Dev\cardrive`

## İçerik / editör otomasyonu

- `Content/Vehicles/` — `D:\UE_5.8\Templates\TemplateResources\Standard\Vehicles\Content` kopyası (template'le aynı `/Game/Vehicles/...` yolu, referanslar bu yüzden sağlam). FBX kaynakları kopyalanmadı.
- BP'ler ve harita editör Python'uyla üretilir (`PythonScriptPlugin` + `EditorScriptingUtilities`, sadece Editor hedefi):

```powershell
# Editör KAPALIYKEN
powershell -NoProfile -ExecutionPolicy Bypass -File C:\Dev\cardrive\Scripts\SetupTestTrack.ps1
```

- Headless editör script bittikten sonra kapanırken `0xC0000005` ile çıkabiliyor (log'da `LogExit: Exiting.` sonrası, D3D12 kapanışı). Asset'ler önceden kaydedilmiş olur; log'da `[CarDriveSetup] TAMAM` satırına bak.
- Oyunu hızlıca denemek: `UnrealEditor.exe C:\Dev\cardrive\CarDrive.uproject /Game/CarDrive/Maps/L_TestTrack -game -log`
- Tekerlek ölçüleri (`CarDriveWheels.cpp`) SportsCar mesh'ine göre (ön r=39/w=35, arka r=40/w=40). Mesh değişirse bunlar da değişmeli.

## Grafik / ayarlar mimarisi

- Render: `Config/DefaultEngine.ini` → SM6, `r.RayTracing`, `r.Lumen.HardwareRayTracing`, `r.SkinCache.CompileShaders`, `r.AllowStaticLighting=False`, TSR. Bunları değiştirmek tüm shader'ları yeniden derletir (ilk açılış uzun).
- `UCarDriveGameUserSettings` (`GameUserSettingsClassName` ile etkin): motorun kalite/çözünürlük ayarları + `bMotionBlur`, `AntiAliasingMethod`, `bHardwareRayTracing`. Ek ayarlar `ApplyNonResolutionSettings` içinde CVar olarak `ECVF_SetByCode` ile uygulanır (proje ayarı önceliğini ezmek için).
- `UCarDriveSettingsWidget` / `UCarDriveOptionRow`: WBP'siz, tamamen C++'ta `WidgetTree` ile kurulan menü. Yeni ayar = `BuildLayout`'ta `AddRow` + `RefreshFromSettings`'te okuma.
- `ACarDrivePlayerController`: `IMC_UI` (Esc/F10/Start) → `UCarDrivePauseMenuWidget` (hava, saat, grafik ayarları, çıkış); grafik ayarları menüden açılır, kapanınca menüye döner. Oyun duraklatılır (`bTriggerWhenPaused`). Menü stil yardımcıları `Private/CarDriveUIStyle.h`.

## Araçlar ve motor sesi

- Sınıflar: `ACarDrivePawn` (Spor V8, varsayılanlar), `ACarDriveOffroadPawn`, `ACarDriveRallyPawn` — fizik/motor/ses profili C++ constructor'larında; BP'ler (`BP_Car`, `BP_Car_Offroad`, `BP_Car_Rally`) sadece mesh/malzeme taşır (`setup_test_track.py` → `CARS`). Yeni araç: C++ alt sınıfı + `CARS`'a giriş; liste `BP_CarDriveGameMode.AvailableCars`'a yazılır.
- Görsel tekerlekler `SetupVisualWheels(soketler, sol, sağ dönüş)` ile (constructor'da). SportsCar: `Phys_Wheel_*` kemikleri + hesaplanmış dönüşler; Offroad: `VisWheel_*` soketleri, sağ 180°. Offroad iskeletinin kendi görünür geometrisi (süspansiyon) var; fizik kemikleri `PhysWheel_*`.
- Seçim: `UCarDriveGameUserSettings::SelectedCar` (hemen kaydedilir) → `ACarDriveGameMode::GetDefaultPawnClassForController`; değişim `SwitchCar` (eski pawn yok edilir, yenisi 80 cm yukarıda spawn + possess).
- `UCarDriveEngineSoundComponent` (USynthComponent, AudioMixer modülü): oyun thread'i `Tick`'te devir/normalize devir/gazı atomiklerle verir, `OnGenerateAudio` ses thread'inde sentezler. Profil `Init`'te kopyalanır (çalışırken değişmez). 2B ses (oyuncunun aracı).
- **Granüler motor sesi:** `FCarDriveEngineSampleBank` (proje kökü `EngineAudio_Local/<Bank>` → `EngineAudio/<Bank>`, mono 16-bit WAV; `Scripts/PrepareEngineAudio.ps1` üretir). Analiz C++'ta: 12 kHz'e seyreltme, 10 ms adımlı 4096 FFT, 30-700 Hz harmonik toplam + süreklilik cezası, medyan; eğim+seviyeden gaz altında/bırakılmış. NormPitch = perde / bankanın %98 perdesi ≈ devir/maks devir (`SampleMaxRPMFraction` ile kalibre; kayıt kesmeye çıkmıyorsa < 1). Çalma: 43 ms Hann taneler %50 örtüşme, iki akış (gaz altında/bırakılmış) gazla karışır, akış kayıtta uyuyorsa doğal sırayla ilerler, perde ×1.6'dan fazla kaydırılıyorsa sentez karışır. Bankalar `ACarDriveGameMode::StartPlay`'de tek arka plan görevinde sırayla önceden yüklenir (seçili araç önce; bellekte güçlü önbellek). Analiz sonuçları `Saved/EngineAudioCache/*.bin`'e yazılır (WAV boyutu + zamanı anahtar, `CacheVersion` analiz parametreleri değişince artırılmalı) → önbellekle 11 banka ~0.3 sn, önbelleksiz ~30 sn. Normalizasyon (perde zirvesi, seviye) dosya başına. İstenen yük tipinde perde farkı > ln 0.4 ise diğer tip denenir (dyno kayıtlarında düşük devirli gaz altı yok). Sentez karışımı perde ×2 üstünde başlar; çıkış `tanh` ile yumuşak sınırlanır.
- Ek araçlar `CarDriveExtraCars.h/.cpp` (hepsi SportsCar gövdesi, boya `setup_test_track.py` → `sports_car(..., paint)` → `MI_SportsCarBody_<ad>`). Ortak kurulum: `SetupDrivetrain`, `SetupEngineSound`. `CARS` sırası = menü sırası = `SelectedCar` indeksi; yeni araçları sona ekle.
- Lisans: `Source/Audio/` (ham indirmeler) ve `EngineAudio_Local/` (YouTube) `.gitignore`'da. Dağıtılacak build'e bunlar girmemeli. Paketleme için `EngineAudio/` henüz staging'e eklenmedi (DirectoriesToAlwaysStageAsNonUFS Content altı ister) — paketlemeden önce çözülmeli.
- Ses testi: `-DeterministicAudio` ile ses kartına çıkış olmadan çalışır. Zamanlama için `-UseFixedTimeStep -fps=60` ekle (`-benchmark` sesi kapatıyor). Çıktıyı spektrogramla incele: `ffmpeg -i X.wav -lavfi showspectrumpic=s=1400x380:fscale=log:stop=3000 X.png`. **`UAudioMixerBlueprintLibrary::StartRecordingOutput` bu modda sessiz WAV yazıyor** — bu yüzden `StartDebugCapture`/`StopDebugCaptureToWav` sentez çıktısını doğrudan kaydeder. Tur komutu:
  `UnrealEditor.exe C:\Dev\cardrive\CarDrive.uproject /Game/CarDrive/Maps/L_TestTrack -game -RenderOffscreen -DeterministicAudio -unattended -ExecCmds="r.SetRes 1920x1080w, r.ScreenPercentage 100, CarDriveCarTour"` (log'da `Araç turu` satırları: hız, devir, buffer sayısı, tepe genlik).

## Hava sistemi

- `ACarDriveWeatherController`: haritada yoksa `ACarDriveGameMode::StartPlay` oluşturur. Sahnedeki ilk DirectionalLight/SkyLight/HeightFog/VolumetricCloud/unbound PPV'yi bulur. Hava (7) × saat (5) ön ayarları `CarDriveWeatherController.cpp` başındaki tablolarda; hedef durum = saat + hava, `FCarDriveAtmosphere::InterpTo` ile yumuşak geçiş. `bTickEvenWhenPaused` (menüde önizleme).
- Bulutlar: motorun bulut malzemesinin MID'i — `Cloud_GlobalCoverage`, `Cloud_GlobalDensity`, `StormClouds` (yerleşik şimşek).
- Pozlama: saat EV aralığı + hava ofseti (gece ofset etkisi azaltılmış). Sisin sabit saçılma rengi saatle ölçeklenir (gece ~0).
- `MPC_Weather` (Wetness, Rain, Snow) → `M_Surface` (ıslaklık, su birikintisi, kar örtüsü) ve `M_Precipitation`. Yağış: kamerayı izleyen iki silindir (6 m, 15 m); desen Custom HLSL (`PRECIPITATION_HLSL`, setup_test_track.py) — açıya göre sütunlar. **Noise düğümü burada kullanılmaz**: anizotropik ölçekte güvenilir değil ve ince detayı filtreleyip yok ediyor. Yağış malzemesi `TLM_SURFACE_PER_PIXEL_LIGHTING` + yukarı dünya normali (hacimsel ışıkta taneler koyu çıkıyordu).
- SkyAtmosphere zemin albedosu koyu (pist 400 m; ötesinde gezegen zemini görünür).
- Görsel doğrulama: oyun içi tur —
  `UnrealEditor.exe C:\Dev\cardrive\CarDrive.uproject /Game/CarDrive/Maps/L_TestTrack -game -RenderOffscreen -nosound -unattended -ExecCmds="r.SetRes 1920x1080w, r.ScreenPercentage 100, CarDriveWeatherTour"` → `Saved/Screenshots/WeatherTour/*.png`. Düşük çözünürlükte (720p) bulutlar noktalı görünür, değerlendirmeyi 1080p+ yap.
- Hava sadece oyunda (BeginPlay) çalışır; editör viewport'u ve `CapturePreview.ps1` varsayılan (açık) havayı gösterir.

## Motor kaydı

`.uproject` `EngineAssociation: "5.8"`. D:\UE_5.8 Launcher listesinde (`LauncherInstalled.dat`) olmadığı için motor kendini `HKCU\Software\Epic Games\Unreal Engine\Builds` kaydından tanır. Kayıt **yalnızca** `"5.8" = "D:/UE_5.8"` olmalı: aynı klasöre iki kayıt varsa motor açılışta birini mükerrer diye siler (önce bulunan GUID kalır, `"5.8"` silinir) ve kendini GUID ile tanır → "Projeyi Dönüştür" penceresi. Pencere çıkarsa: **Dönüştürmeyi Atla** (dosyalara dokunmaz), sonra kayıtta GUID'li değeri silip `"5.8"`i bırak. Dönüştürme hiçbir zaman gerekmez.
- Harita görselleri `setup_test_track.py` → `upgrade_map_visuals()` ile her çalıştırmada yeniden uygulanır (aktörler etiketle bulunur: `Floor`, `Wall_*`, `Ramp`, `Cone_*`, `Line_*`, `Sun`, `HeightFog`, `PostProcess`). Elle editörde değiştirdiğin bu ayarlar script tekrar çalışınca ezilir.
- **Araç görselleri:** `SKM_SportsCar` sadece kemik/fizik taşır (görünür geometrisi yok). Görünen gövde/cam/tekerlekler `ACarDrivePawn`'daki `BodyMesh`, `GlassMesh`, `WheelMesh*` statik mesh bileşenleri; tekerlekler `Phys_Wheel_*` kemiklerine bağlı. Kemik yönelimleri mesh'i yatırdığı için `CarDrivePawn.cpp`'deki relatif dönüşler şart (sol tarafta ek 180°). Başka araç mesh'inde bunlar yeniden ayarlanmalı.
- **Görsel kontrol:** `Scripts/CapturePreview.ps1` → `Saved/Screenshots/Preview/shot_0.png` (sol yan, yakın), `shot_1.png` (pist genel). Görsel değişiklikten sonra kareleri incele.
- `-ExecutePythonScript` script bittiği anda editörü kapatır; birkaç frame bekleyen (tick callback) scriptler için `-ExecCmds="py <yol>"` kullan. Pencereli çalıştırma kullanıcının ekranında editör açar, `-RenderOffscreen` tercih et.
- Pozlama: güneş 75.000 lux, PPV'de EV100 13.5–15 sabit. Işık şiddetini değiştirirsen pozlama aralığını da değiştir.
- Python özellik adları UE sürümüne göre değişebilir; `set_props` bulunamayan özelliği uyarıyla geçer — log'da `[CarDriveSetup] ... ayarlanamadı` satırlarını kontrol et.

## VS Code yapılandırması

- `.vscode/settings.json` — cpptools IntelliSense/autocomplete/squiggle kapalı, `clangd.path` LLVM 20.1.8, background index.
- `.vscode/tasks.json` — `CarDrive: Build Editor (Development)` (varsayılan build), `CarDrive: Regenerate VS Code + clangd files`.
- `.vscode/launch.json` — `CarDrive: Editor (Development)`: `cppvsdbg`, önce build, `UnrealEditor.exe C:\Dev\cardrive\CarDrive.uproject`, Unreal.natvis.
- UBT'nin ürettiği workspace'te ayrıca `Launch CarDriveEditor (Development)` vb. hazır konfigürasyonlar var.
- `.clangd` — UE için include-cleaner uyarıları kapalı.
- `.vscode/`, `*.code-workspace`, `compile_commands.json`, `.cache/` gitignore'da (makineye özel).

## Bilinen tuzaklar

- `GenerateClangDatabase` varsayılan olarak Clang toolchain ister; `-Compiler=VisualStudio2026` ile üretilen MSVC DB'sinde UE makroları clangd'de sahte hatalar verir — Clang ile üret.
- clangd sürümü derleyici clang'ı ile eşleşmeli (20.1.8); winget'teki `LLVM.clangd` 23.x `_m_prefetch` builtin hatası verdi, kullanılmıyor.
- Build PCH'sı eksik include'ları gizler; clangd PCH'sız derler. clangd'nin "incomplete type" hatası gerçek bir IWYU eksiğidir (örn. `ULocalPlayer` için `Engine/LocalPlayer.h`).
- Motor başlıklarından gelen C4996 deprecation uyarıları (MSVC 14.51) beklenen durum; proje kodundan değil.
- Windows PowerShell 5.1 için `.ps1` dosyaları **UTF-8 BOM'lu** kaydedilmeli, yoksa Türkçe karakterler bozulur.
