Clear-Host
$ErrorActionPreference = 'Stop'
$version = '1.28.9'
$expected = 'CE4008705E8C6FE92803535B82FB3D6551E183F438E6EF26682AC4D0ACA61076'
$root = Join-Path $env:LOCALAPPDATA 'Programs\gstreamer\1.0\msvc_x86_64'
$build = Join-Path $PSScriptRoot 'client\project\build'
$exe = Join-Path $build 'volstream-desktop.exe'
$video = Join-Path $build 'volstream-desktop_Data\StreamingAssets\volumetric_video.mp4'
$logs = Join-Path $env:LOCALAPPDATA 'VolStream\Logs'
New-Item -ItemType Directory -Force -Path $logs | Out-Null
Start-Transcript -Path (Join-Path $logs 'install.log') -Force | Out-Null
$rc = 0
function Test-Runtime($path) {
    $launch = Join-Path $path 'bin\gst-launch-1.0.exe'
    if (!(Test-Path $launch) -or !(Test-Path (Join-Path $path 'lib\gstreamer-1.0'))) { return $false }
    try {
        $v = & $launch --version 2>$null
        return ($LASTEXITCODE -eq 0 -and (($v -join ' ') -match 'version 1\.28\.9\b'))
    } catch { return $false }
}
try {
    if (![Environment]::Is64BitOperatingSystem) { throw 'Windows x64 is required.' }
    foreach ($file in @($exe,$video,(Join-Path $build 'volstream-desktop_Data\Plugins\x86_64\GstUnityBridge.dll'))) {
        if (!(Test-Path -LiteralPath $file -PathType Leaf)) { throw "Missing build file: $file" }
    }
    if ((Get-Item -LiteralPath $video).Length -lt 1024) { throw 'Video missing or Git LFS pointer. Run git lfs pull.' }
    $candidates = @($root, [Environment]::GetEnvironmentVariable('GSTREAMER_1_0_ROOT_MSVC_X86_64','User'), $env:GSTREAMER_1_0_ROOT_MSVC_X86_64, (Join-Path $env:ProgramFiles 'gstreamer\1.0\msvc_x86_64'))
    $found = $false
    foreach ($candidate in $candidates) {
        if ($candidate -and (Test-Runtime $candidate)) { $root = $candidate; $found = $true; break }
    }
    if (!$found) {
        $name = "gstreamer-1.0-msvc-x86_64-$version.exe"
        $installer = Join-Path $env:TEMP $name
        $url = "https://gstreamer.freedesktop.org/pkg/windows/$version/msvc/$name"
        if (!(Test-Path $installer) -or (Get-FileHash $installer -Algorithm SHA256).Hash -ne $expected) {
            Write-Host 'Downloading GStreamer...'
            [Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12
            Invoke-WebRequest -UseBasicParsing -Uri $url -OutFile $installer
        }
        if ((Get-FileHash $installer -Algorithm SHA256).Hash -ne $expected) { throw 'Installer checksum mismatch.' }
        $setupLog = Join-Path $logs 'gstreamer-setup.log'
        $argsList = @('/CURRENTUSER','/SP-','/VERYSILENT','/SUPPRESSMSGBOXES','/NORESTART','/TYPE=runtime','/TASKS=environment_variables,registry_install_dir',"/DIR=`"$root`"", "/LOG=`"$setupLog`"")
        Write-Host 'Installing GStreamer runtime...'
        $p = Start-Process -FilePath $installer -ArgumentList $argsList -Wait -PassThru
        if ($p.ExitCode -ne 0) { throw "Installer exit code: $($p.ExitCode). See $setupLog" }
        if (!(Test-Runtime $root)) { throw 'Installed runtime failed version check.' }
    }
    $bin = Join-Path $root 'bin'
    $plugins = Join-Path $root 'lib\gstreamer-1.0'
    $env:Path = $bin + ';' + (($env:Path -split ';' | Where-Object { $_ -and $_ -notmatch '(?i)gstreamer' }) -join ';')
    $env:GSTREAMER_1_0_ROOT_MSVC_X86_64 = $root
    $env:GSTREAMER_1_0_ROOT_X86_64 = $root
    $env:GST_PLUGIN_SYSTEM_PATH_1_0 = $plugins
    $env:GST_PLUGIN_PATH_1_0 = ''
    $env:GST_PLUGIN_PATH = ''
    $env:GST_REGISTRY = Join-Path $logs 'gst-registry.bin'
    Write-Host "Using runtime: $root"
    foreach ($element in @('filesrc','queue','decodebin3','videoconvert','glupload','glcolorconvert','fakesink')) {
        & (Join-Path $bin 'gst-inspect-1.0.exe') $element | Out-Null
        if ($LASTEXITCODE -ne 0) { throw "Missing GStreamer element: $element" }
    }
    Write-Host 'Testing video decoding...'
    $videoPath = $video.Replace('\','/')
    & (Join-Path $bin 'gst-launch-1.0.exe') -q filesrc "location=$videoPath" '!' queue '!' decodebin3 '!' videoconvert '!' fakesink sync=false
    if ($LASTEXITCODE -ne 0) { throw 'Video decoding failed.' }
    Write-Host 'Starting VolStream...'
    Start-Process -FilePath $exe -WorkingDirectory $build
    Write-Host 'VolStream started. Confirm video playback in the player.'
} catch {
    Write-Host "ERROR: $_" -ForegroundColor Red
    Write-Host "Logs: $logs"
    $rc = 1
} finally {
    Stop-Transcript | Out-Null
}
exit $rc
