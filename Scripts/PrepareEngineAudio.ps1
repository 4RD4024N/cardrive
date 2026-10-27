# Ham motor kayıtlarını (Source/Audio) oyunun okuduğu mono 48 kHz 16-bit WAV'a çevirir.
#   EngineAudio/<Bank>/        : lisansı doğrulanmış kayıtlar (Freesound CC0/CC-BY) — git'e girer
#   EngineAudio_Local/<Bank>/  : YouTube vb. lisanssız / doğrulanmamış kayıtlar — .gitignore'da, sadece bu bilgisayarda
# Oyun önce EngineAudio_Local/<Bank>, yoksa EngineAudio/<Bank>, o da yoksa sentezi kullanır.
# Kaynak gösterilmesi gereken kayıtlar CREDITS.md'de.
param(
	[string]$ProjectDir = "C:\Dev\cardrive",
	[string]$FFmpeg = "$env:LOCALAPPDATA\Microsoft\WinGet\Packages\Gyan.FFmpeg.Essentials_Microsoft.Winget.Source_8wekyb3d8bbwe\ffmpeg-9.0.1-essentials_build\bin\ffmpeg.exe"
)

$ErrorActionPreference = "Stop"
$SourceDir = Join-Path $ProjectDir "Source\Audio"

# Bank = ACarDrivePawn alt sınıfındaki SetupEngineSound/SampleBank. Patterns: Source/Audio içinde dosya adı kalıpları.
$Banks = @(
	@{ Bank = "Sports";  Local = $true;  Patterns = @("*Temerario*") },
	@{ Bank = "Rally";   Local = $true;  Patterns = @("*Nissan GT-R*") },
	@{ Bank = "Offroad"; Local = $false; Patterns = @("379914__*") },
	@{ Bank = "V12";     Local = $true;  Patterns = @("*Aventador*", "*SVJ*") },
	@{ Bank = "Supra";   Local = $true;  Patterns = @("*1687WHP*Supra*", "*Toyota Supra*") },
	@{ Bank = "M5";      Local = $true;  Patterns = @("*E60 M5*") },
	@{ Bank = "GT3";     Local = $true;  Patterns = @("*GT3 RS*") },
	@{ Bank = "Classic"; Local = $false; Patterns = @("472610__*") },
	@{ Bank = "Boxer";   Local = $false; Patterns = @("183654__*", "191194__*") },
	@{ Bank = "Tuner";   Local = $false; Patterns = @("496171__*") },
	# Lisansı sayfadan doğrulanmadı: yerelde tut
	@{ Bank = "Muscle";  Local = $true;  Patterns = @("369486__*", "651534__*") }
)

if (-not (Test-Path $FFmpeg)) { throw "ffmpeg bulunamadı: $FFmpeg (winget install Gyan.FFmpeg.Essentials)" }

foreach ($Entry in $Banks) {
	$Root = if ($Entry.Local) { "EngineAudio_Local" } else { "EngineAudio" }
	$OutDir = Join-Path $ProjectDir "$Root\$($Entry.Bank)"
	New-Item -ItemType Directory -Force $OutDir | Out-Null

	$Index = 0
	foreach ($Pattern in $Entry.Patterns) {
		$Sources = @(Get-ChildItem $SourceDir -File -Filter $Pattern)
		if ($Sources.Count -eq 0) { Write-Warning "$($Entry.Bank): '$Pattern' bulunamadı"; continue }
		foreach ($Source in $Sources) {
			$Out = Join-Path $OutDir ("{0:D2}.wav" -f $Index++)
			& $FFmpeg -hide_banner -loglevel error -y -i $Source.FullName -ac 1 -ar 48000 -c:a pcm_s16le $Out
			Write-Host "$($Entry.Bank): $($Source.Name) -> $Root\$($Entry.Bank)\$(Split-Path $Out -Leaf)"
		}
	}
}
