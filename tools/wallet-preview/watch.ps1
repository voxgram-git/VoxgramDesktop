param(
    [string]$Libraries = 'F:\TBuild\Libraries\win64',
    [string]$DevShell = 'F:\VS\Common7\Tools\Launch-VsDevShell.ps1',
    [switch]$Once
)
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path "$PSScriptRoot\..\..\Telegram").Path
$cache = "$env:LOCALAPPDATA\Voxgram\DesignPreview"
$kit = @{
    Qmake = "$Libraries\Qt-5.15.18\bin\qmake.exe"
    TelegramAngle = "$Libraries\tg_angle\out\Release\tg_angle.lib"
    Zlib = "$Libraries\zlib\Release\zlibstatic.lib"
    LiveDirectory = $cache
}

function Get-PreviewInputs {
    $files = @(
        "$root\SourceFiles\info\profile\info_profile_wallet.cpp"
        "$root\SourceFiles\info\info.style"
        "$root\Resources\langs\lang.strings"
        "$PSScriptRoot\preview.cpp"
        "$PSScriptRoot\profile.h"
        "$PSScriptRoot\timeline.h"
        "$PSScriptRoot\studio.h"
        "$PSScriptRoot\build.ps1"
        "$PSScriptRoot\scenes\*.cpp"
        "$root\Resources\icons\menu\edit.png"
        "$root\Resources\icons\menu\qr_code.png"
        "$root\Resources\icons\menu\gift_premium.png"
        "$root\Resources\icons\info\info_close.png"
        "$root\Resources\icons\info\info_stories_archive.png"
        "$root\Resources\icons\info\info_stories_recent.png"
    )
    $stamp = Get-Item $files -ErrorAction SilentlyContinue | ForEach-Object {
        $_.Name + ':' + $_.LastWriteTimeUtc.Ticks + ':' + $_.Length
    }
    return $stamp -join '|'
}

function Start-DesignWindow {
    $run = "$cache\window-$PID.exe"
    Copy-Item "$cache\preview.exe" $run -Force
    return Start-Process -FilePath $run -ArgumentList '--live', ('"' + $cache + '\values.json"') -PassThru
}

$guard = [Threading.Mutex]::new($false, 'Local\VoxgramDesignWatcher')
try {
    try { $owner = $guard.WaitOne(0) } catch [Threading.AbandonedMutexException] { $owner = $true }
    if (!$owner) { throw 'Design watcher is already running.' }
    $window = $null
    $previous = ''
    do {
        $current = Get-PreviewInputs
        if ($current -ne $previous) {
            Start-Sleep -Milliseconds 250
            $previous = Get-PreviewInputs
            try {
                $timer = [Diagnostics.Stopwatch]::StartNew()
                if (!(Get-Command nmake -ErrorAction SilentlyContinue)) {
                    try {
                        & "$PSScriptRoot\build.ps1" @kit -RequireCache
                    } catch {
                        if ($_.Exception.Message -notlike 'Preview cache miss*') { throw }
                        & $DevShell -Arch amd64 -HostArch amd64 -SkipAutomaticLocation
                        & "$PSScriptRoot\build.ps1" @kit
                    }
                } else {
                    & "$PSScriptRoot\build.ps1" @kit
                }
                if ($Once) { return }
                if ($window -and $window.HasExited) { break }
                $revision = [IO.File]::ReadAllText("$cache\build.key")
                if (!$window -or $revision -ne $loaded) {
                    if ($window) {
                        if (!$window.CloseMainWindow() -or !$window.WaitForExit(5000)) {
                            throw 'Close the save dialog, then save the source again.'
                        }
                    }
                    $window = Start-DesignWindow
                    $loaded = $revision
                }
                Write-Host "Preview updated in $($timer.ElapsedMilliseconds) ms. Close the preview to stop." -ForegroundColor Cyan
            } catch {
                if ($Once -or !$window) { throw }
                Write-Warning $_.Exception.Message
                Write-Host 'Fix the source and save again. The last working window stays open.'
            }
        }
        Start-Sleep -Milliseconds 450
    } while (!$window.HasExited)
    if ($window -and $window.HasExited) {
        Remove-Item -LiteralPath "$cache\window-$PID.exe" -ErrorAction SilentlyContinue
    }
} finally {
    if ($owner) { $guard.ReleaseMutex() }
    $guard.Dispose()
}
