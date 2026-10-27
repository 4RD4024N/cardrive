# VS Code proje dosyalarını ve clangd için compile_commands.json'u yeniden üretir.
# Proje yolu ASCII olmalı: UBT .rsp dosyalarını BOM'suz UTF-8 yazıyor, cl.exe ise ANSI (1254) okuyor,
# bu yüzden "Masaüstü" yolu kırılıyor. Her şey C:\Dev\cardrive junction'ı üzerinden çalışır.
param(
	[string]$EngineDir = "D:\UE_5.8",
	[string]$ProjectDir = "C:\Dev\cardrive"
)

$ErrorActionPreference = "Stop"
$Build = Join-Path $EngineDir "Engine\Build\BatchFiles\Build.bat"
$UProject = Join-Path $ProjectDir "CarDrive.uproject"

if (-not (Test-Path $UProject)) {
	throw "$UProject bulunamadı. Junction'ı oluştur: New-Item -ItemType Junction -Path C:\Dev\cardrive -Target <proje klasörü>"
}

Write-Host "== VS Code proje dosyaları üretiliyor"
& $Build -projectfiles -project="$UProject" -game -engine -VSCode
if ($LASTEXITCODE -ne 0) { throw "Proje dosyası üretimi başarısız ($LASTEXITCODE)" }

Write-Host "== compile_commands.json üretiliyor (Clang toolchain)"
& $Build -mode=GenerateClangDatabase -project="$UProject" CarDriveEditor Win64 Development -OutputDir="$ProjectDir"
if ($LASTEXITCODE -ne 0) { throw "Clang veritabanı üretimi başarısız ($LASTEXITCODE)" }

# UBT workspace ayarlarını her seferinde sıfırlıyor; UE5 klasöründe de cpptools IntelliSense'i kapat.
Write-Host "== CarDrive.code-workspace clangd için yamalanıyor"
$WorkspacePath = Join-Path $ProjectDir "CarDrive.code-workspace"
$Workspace = Get-Content $WorkspacePath -Raw -Encoding UTF8 | ConvertFrom-Json

$Overrides = [ordered]@{
	"C_Cpp.intelliSenseEngine" = "disabled"
	"C_Cpp.autocomplete" = "disabled"
	"C_Cpp.errorSquiggles" = "disabled"
	"clangd.path" = "C:\Program Files\LLVM\bin\clangd.exe"
	"clangd.arguments" = @(
		"--compile-commands-dir=$ProjectDir",
		"--background-index",
		"--header-insertion=never",
		"--completion-style=detailed",
		"--pch-storage=memory",
		"-j=8"
	)
}
foreach ($Key in $Overrides.Keys) {
	$Workspace.settings | Add-Member -NotePropertyName $Key -NotePropertyValue $Overrides[$Key] -Force
}
$Workspace.extensions.recommendations = @("llvm-vs-code-extensions.vscode-clangd", "ms-vscode.cpptools", "ms-dotnettools.csharp")

$Json = $Workspace | ConvertTo-Json -Depth 32
[IO.File]::WriteAllText($WorkspacePath, $Json, (New-Object Text.UTF8Encoding $false))

Write-Host "== Tamam. VS Code'da C:\Dev\cardrive\CarDrive.code-workspace dosyasını aç, sonra 'clangd: Restart language server'."
