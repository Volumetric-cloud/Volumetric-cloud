$repo = $PSScriptRoot

if (-not (Test-Path "$repo\.venv\Scripts\python.exe")) {
    Write-Host "Python environment not found. Run scripts\setup-windows.ps1 first." -ForegroundColor Red
    exit 1
}

if (-not (Get-Command npm -ErrorAction SilentlyContinue)) {
    Write-Host "npm not found. Run scripts\setup-windows.ps1 first." -ForegroundColor Red
    exit 1
}

Write-Host "Starting Volumetric-3d..." -ForegroundColor Cyan

Start-Process powershell -ArgumentList "-NoExit", "-Command", @"
Set-Location '$repo\controller\backend'
& '$repo\.venv\Scripts\python.exe' -m app.main
"@

Start-Process powershell -ArgumentList "-NoExit", "-Command", @"
Set-Location '$repo\controller\frontend'
npm run dev
"@

Start-Sleep -Seconds 4
Start-Process "http://localhost:3000"

Write-Host "Volumetric-3d started." -ForegroundColor Green