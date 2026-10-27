# Kaynaklar

## Motor sesleri (Freesound)

Bu kayıtlar `EngineAudio/` altında oyunla birlikte dağıtılır.

| Banka | Kayıt | Kaydeden | Lisans |
|---|---|---|---|
| Offroad | [4WD Engine & Rev](https://freesound.org/people/Alex_hears_things/sounds/379914/) | Alex_hears_things | CC0 |
| Classic | [Ignition Starting and Engine Rev on a Vintage Race Car](https://freesound.org/people/timothyd4y/sounds/472610/) | timothyd4y | CC0 |
| Boxer | [DynoJet Scion FR-S](https://freesound.org/people/dezoris/sounds/183654/) | dezoris | CC0 |
| Boxer | [FR-S BRZ GT-86 Vortech Supercharged Dyno Run](https://freesound.org/people/dezoris/sounds/191194/) | dezoris | **CC BY 4.0** — oyunda kaynak gösterilmeli |
| Tuner | [Import car revs on Chassis Dyno with Turbo](https://freesound.org/people/editboy23/sounds/496171/) | editboy23 | CC0 |

## Yalnız yerel kayıtlar (dağıtılamaz)

`EngineAudio_Local/` altındakiler git'e girmez ve oyunun dağıtılan sürümünde **bulunmamalıdır**:

- **Sports, Rally, V12, Supra, M5, GT3:** YouTube videolarından alınmış kayıtlar; telif sahiplerine ait.
- **Muscle:** Freesound'dan ([369486](https://freesound.org/people/jimmygu3/sounds/369486/), [651534](https://freesound.org/people/overmedium/sounds/651534/)); lisansı doğrulanmadığı için yerelde tutuluyor. Lisans uygunsa `Scripts/PrepareEngineAudio.ps1`'de `Local = $false` yapılabilir.

Bunlar yoksa ilgili araçlar sentezlenmiş motor sesine geçer.

## 3B modeller

- SportsCar, OffroadCar: Unreal Engine Vehicle şablonu (Epic Games).
