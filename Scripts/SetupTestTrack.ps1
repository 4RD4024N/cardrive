# Editörü headless açıp Scripts/Editor/setup_test_track.py'yi çalıştırır, sonra kapatır.
# Editör açıkken çalıştırma (asset'ler kilitli olur).
param(
	[string]$EngineDir = "D:\UE_5.8",
	[string]$ProjectDir = "C:\Dev\cardrive"
)

$ErrorActionPreference = "Stop"
$Editor = Join-Path $EngineDir "Engine\Binaries\Win64\UnrealEditor-Cmd.exe"
$UProject = Join-Path $ProjectDir "CarDrive.uproject"
$Script = Join-Path $ProjectDir "Scripts\Editor\setup_test_track.py"

& $Editor "$UProject" -ExecutePythonScript="$Script" -unattended -nosplash -nosound -NoLiveCoding -stdout -FullStdOutLogOutput -RenderOffscreen
Write-Host "== Editör çıktı kodu: $LASTEXITCODE (log: $ProjectDir\Saved\Logs\CarDrive.log)"
