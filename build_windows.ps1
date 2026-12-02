$ErrorActionPreference = "Stop"

Write-Host "=== 1/3: Compilando interfaz WebUI (React + Vite) ===" -ForegroundColor Cyan
Push-Location "$PSScriptRoot\webui"
npm install
npm run build
Pop-Location

Write-Host "=== 2/3: Configurando y compilando VST3 + Standalone (x64 Release) ===" -ForegroundColor Cyan
cmake -B "$PSScriptRoot\build" -S "$PSScriptRoot" -A x64
cmake --build "$PSScriptRoot\build" --config Release --parallel

Write-Host "=== 3/3: Generando instalador de Windows (.exe) ===" -ForegroundColor Cyan
$isccPaths = @(
    "${env:ProgramFiles(x86)}\Inno Setup 6\ISCC.exe",
    "${env:ProgramFiles}\Inno Setup 6\ISCC.exe"
)
$iscc = $isccPaths | Where-Object { Test-Path $_ } | Select-Object -First 1

if ($iscc) {
    & $iscc "$PSScriptRoot\installer\MasterAutomation.iss"
    Write-Host "Instalador generado en: $PSScriptRoot\dist_installer\MasterAutomation_Setup_v1.0.0.exe" -ForegroundColor Green
} else {
    Write-Warning "Inno Setup 6 no encontrado. Puedes instalarlo con: winget install JRSoftware.InnoSetup"
    Write-Host "Mientras tanto, el VST3 compilado está en: $PSScriptRoot\build\MasterAutomation_artefacts\Release\VST3\Master Automation.vst3" -ForegroundColor Yellow
}
