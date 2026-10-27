# L_TestTrack'ten iki önizleme karesi alır: Saved\Screenshots\Preview\shot_0.png, shot_1.png
# Editör görünmez çalışır (-RenderOffscreen). Editör açıkken çalıştırma.
param(
	[string]$EngineDir = "D:\UE_5.8",
	[string]$ProjectDir = "C:\Dev\cardrive"
)

$Editor = Join-Path $EngineDir "Engine\Binaries\Win64\UnrealEditor.exe"
$Script = (Join-Path $ProjectDir "Scripts\Editor\capture_preview.py") -replace '\\', '/'

# -ExecutePythonScript script bitince editörü kapatır; tick callback'li script için konsol "py" komutu gerekir.
$Process = Start-Process $Editor -PassThru -ArgumentList @(
	(Join-Path $ProjectDir "CarDrive.uproject"),
	"-ExecCmds=`"py $Script`"",
	"-unattended", "-nosplash", "-nosound", "-NoLiveCoding", "-RenderOffscreen", "-ResX=1920", "-ResY=1080"
)
$Process.WaitForExit()
Write-Host "== Kareler: $ProjectDir\Saved\Screenshots\Preview"
