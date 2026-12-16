
Clear-Host
$ErrorActionPreference = 'Stop'

$version = '1.28.9'
$expected = 'CE4008705E8C6FE92803535B82FB3D6551E183F438E6EF26682AC4D0ACA61076'

$installRoot = Join-Path $env:LOCALAPPDATA 'Programs\gstreamer\1.0\msvc_x86_64'
$build = Join-Path $PSScriptRoot 'client\project\build'
$exe = Join-Path $build 'volstream-desktop.exe'
$data = Join-Path $build 'volstream-desktop_Data'
$video = Join-Path $data 'StreamingAssets\volumetric_video.mp4'
$renderInfo = Join-Path $data 'StreamingAssets\volumetric_video_info.json'
$config = Join-Path $env:USERPROFILE 'AppData\LocalLow\com_nokia\volstream-desktop\AppConfig.json'

$logs = Join-Path $env:LOCALAPPDATA 'VolStream\Logs'
New-Item -ItemType Directory -Force -Path $logs | Out-Null

Start-Transcript -Path (Join-Path $logs 'install.log') -Force | Out-Null
$rc = 0

$elements = @(
    'filesrc',
    'queue',
    'decodebin3',
    'videoconvert',
    'glupload',
    'glcolorconvert',
    'fakesink'
)

function Set-RuntimeEnvironment($root) {
    $bin = Join-Path $root 'bin'
    $plugins = Join-Path $root 'lib\gstreamer-1.0'

    $env:Path = $bin + ';' + (
        ($env:Path -split ';' |
            Where-Object {
                $_ -and $_ -notmatch '(?i)gstreamer'
            }) -join ';'
    )

    $env:GSTREAMER_1_0_ROOT_MSVC_X86_64 = $root
    $env:GSTREAMER_1_0_ROOT_X86_64 = $root
    $env:GST_PLUGIN_SYSTEM_PATH_1_0 = $plugins

    Remove-Item Env:GST_PLUGIN_PATH -ErrorAction SilentlyContinue
    Remove-Item Env:GST_PLUGIN_PATH_1_0 -ErrorAction SilentlyContinue

    $sha = [System.Security.Cryptography.SHA256]::Create()
    try {
        $bytes = [System.Text.Encoding]::UTF8.GetBytes($root.ToLowerInvariant())
        $key = [BitConverter]::ToString($sha.ComputeHash($bytes)).Replace('-', '')
    } finally {
        $sha.Dispose()
    }

    $env:GST_REGISTRY = Join-Path $logs "gst-registry-$key.bin"
}

function Test-Runtime($root) {
    if (!$root) { return $false }

    $launch = Join-Path $root 'bin\gst-launch-1.0.exe'
    $inspect = Join-Path $root 'bin\gst-inspect-1.0.exe'
    $plugins = Join-Path $root 'lib\gstreamer-1.0'

    if (!(Test-Path $launch -PathType Leaf) -or
        !(Test-Path $inspect -PathType Leaf) -or
        !(Test-Path $plugins -PathType Container)) {
        return $false
    }

    try {
        Set-RuntimeEnvironment $root

        $v = & $launch --version 2>$null

        if ($LASTEXITCODE -ne 0 -or
            (($v -join ' ') -notmatch 'version 1\.28\.9\b')) {
            return $false
        }

        foreach ($element in $elements) {
            & $inspect $element 2>$null | Out-Null

            if ($LASTEXITCODE -ne 0) {
                return $false
            }
        }

        return $true
    } catch {
        return $false
    }
}

function Install-Runtime {
    $name = "gstreamer-1.0-msvc-x86_64-$version.exe"
    $installer = Join-Path $env:TEMP $name
    $url = "https://gstreamer.freedesktop.org/pkg/windows/$version/msvc/$name"

    if (!(Test-Path $installer) -or
        (Get-FileHash $installer -Algorithm SHA256).Hash -ne $expected) {

        Write-Host 'Downloading GStreamer...'

        [Net.ServicePointManager]::SecurityProtocol =
            [Net.SecurityProtocolType]::Tls12

        Invoke-WebRequest -UseBasicParsing `
            -Uri $url -OutFile $installer
    }

    if ((Get-FileHash $installer -Algorithm SHA256).Hash -ne $expected) {
        throw 'Installer checksum mismatch.'
    }

    $setupLog = Join-Path $logs 'gstreamer-setup.log'

    $argsList = @(
        '/CURRENTUSER',
        '/SP-',
        '/VERYSILENT',
        '/SUPPRESSMSGBOXES',
        '/NORESTART',
        '/TYPE=runtime',
        '/TASKS=environment_variables,registry_install_dir',
        "/DIR=`"$installRoot`"",
        "/LOG=`"$setupLog`""
    )

    Write-Host 'Installing or repairing GStreamer runtime...'

    $p = Start-Process -FilePath $installer `
        -ArgumentList $argsList -Wait -PassThru

    if ($p.ExitCode -ne 0) {
        throw "Installer exit code: $($p.ExitCode). See $setupLog"
    }

    Set-RuntimeEnvironment $installRoot

    Remove-Item -LiteralPath $env:GST_REGISTRY `
        -ErrorAction SilentlyContinue

    if (!(Test-Runtime $installRoot)) {
        throw 'Installed runtime failed validation.'
    }
}

function Repair-Config {
    if (!(Test-Path -LiteralPath $config)) {
        Write-Host 'No existing configuration. Defaults will be used.'
        return
    }

    $valid = $true

    try {
        $raw = Get-Content -LiteralPath $config -Raw

        if ([string]::IsNullOrWhiteSpace($raw)) {
            throw 'Empty configuration.'
        }

        $parsed = ConvertFrom-Json -InputObject $raw -ErrorAction Stop

        if ($null -eq $parsed -or
            $parsed -isnot [PSCustomObject]) {
            throw 'Invalid configuration object.'
        }
    } catch {
        $valid = $false
    }

    if (!$valid) {
        $backup = "$config.backup-$([Guid]::NewGuid().ToString('N'))"

        Move-Item -LiteralPath $config -Destination $backup

        Write-Host "Invalid configuration backed up: $backup"
    } else {
        Write-Host 'Configuration JSON is valid.'
    }
}

try {
    Write-Host '[1/7] Checking system and build files...'

    if (![Environment]::Is64BitOperatingSystem) {
        throw 'Windows x64 is required.'
    }

    if (Get-Process -Name 'volstream-desktop' -ErrorAction SilentlyContinue) {
        throw 'Close the running VolStream player first.'
    }

    $requiredFiles = @(
        $exe,
        $video,
        $renderInfo,
        (Join-Path $build 'UnityPlayer.dll'),
        (Join-Path $data 'Managed\com.nokia.volstream-receiver.dll'),
        (Join-Path $data 'Plugins\x86_64\GstUnityBridge.dll')
    )

    foreach ($file in $requiredFiles) {
        if (!(Test-Path -LiteralPath $file -PathType Leaf)) {
            throw "Missing build file: $file"
        }

        if ((Get-Item -LiteralPath $file).Length -eq 0) {
            throw "Empty build file: $file"
        }
    }

    if ((Get-Item -LiteralPath $video).Length -lt 1024) {
        throw 'Video missing or Git LFS pointer. Run git lfs pull.'
    }

    $renderJson = Get-Content -LiteralPath $renderInfo -Raw

    if ([string]::IsNullOrWhiteSpace($renderJson)) {
        throw 'Rendering configuration is empty.'
    }

    $renderConfig = ConvertFrom-Json `
        -InputObject $renderJson -ErrorAction Stop

    if ($null -eq $renderConfig -or
        $renderConfig -isnot [PSCustomObject]) {
        throw 'Invalid rendering configuration.'
    }

    Write-Host '[2/7] Detecting GStreamer runtime...'

    $candidates = @(
        $installRoot,
        [Environment]::GetEnvironmentVariable(
            'GSTREAMER_1_0_ROOT_MSVC_X86_64', 'User'
        ),
        $env:GSTREAMER_1_0_ROOT_MSVC_X86_64,
        (Join-Path $env:ProgramFiles 'gstreamer\1.0\msvc_x86_64')
    ) | Where-Object { $_ } | Select-Object -Unique

    $root = $null

    foreach ($candidate in $candidates) {
        Write-Host "Checking: $candidate"

        if (Test-Runtime $candidate) {
            $root = $candidate
            break
        }
    }

    Write-Host '[3/7] Preparing GStreamer runtime...'

    if (!$root) {
        Install-Runtime
        $root = $installRoot
    } else {
        Write-Host 'Valid runtime already installed.'
    }

    Set-RuntimeEnvironment $root

    $bin = Join-Path $root 'bin'

    Write-Host "Using runtime: $root"

    Write-Host '[4/7] Checking application configuration...'

    Repair-Config

    Write-Host '[5/7] Testing video decoding...'

    $videoPath = $video.Replace('\', '/')

    & (Join-Path $bin 'gst-launch-1.0.exe') `
        -q filesrc "location=$videoPath" `
        '!' queue `
        '!' decodebin3 `
        '!' videoconvert `
        '!' fakesink sync=false

    if ($LASTEXITCODE -ne 0) {
        throw 'Video decoding failed.'
    }

    Write-Host '[6/7] Preparing diagnostic logs...'

    $unityLog = Join-Path $logs 'unity-player.log'
    $gstLog = Join-Path $logs 'gstreamer-player.log'

    Remove-Item -LiteralPath $unityLog -ErrorAction SilentlyContinue
    Remove-Item -LiteralPath $gstLog -ErrorAction SilentlyContinue

    $env:GST_DEBUG = '2'
    $env:GST_DEBUG_NO_COLOR = '1'
    $env:GST_DEBUG_FILE = $gstLog

    Write-Host '[7/7] Starting VolStream...'

    Start-Process -FilePath $exe `
        -WorkingDirectory $build `
        -ArgumentList "-logFile `"$unityLog`""

    Write-Host 'VolStream started.' -ForegroundColor Green
    Write-Host 'Confirm video playback in the player.'
    Write-Host "Logs: $logs"

} catch {
    Write-Host "ERROR: $_" -ForegroundColor Red
    Write-Host "Logs: $logs"
    $rc = 1
} finally {
    Stop-Transcript | Out-Null
}

exit $rc
