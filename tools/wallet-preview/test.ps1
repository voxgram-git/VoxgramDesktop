param([string]$Libraries = 'F:\TBuild\Libraries\win64')
$ErrorActionPreference = 'Stop'
$cache = "$env:LOCALAPPDATA\Voxgram\DesignPreview"
$source = "$PSScriptRoot\..\..\Telegram\SourceFiles\info\profile\info_profile_wallet.cpp"
$trial = New-Item -ItemType Directory -Path (Join-Path $env:TEMP ("studio-test-" + [guid]::NewGuid()))
try {
    Copy-Item "$cache\build.key" $trial.FullName
    Copy-Item "$cache\preview.exe" $trial.FullName
    $kit = @{
        Qmake = "$Libraries\Qt-5.15.18\bin\qmake.exe"
        TelegramAngle = "$Libraries\tg_angle\out\Release\tg_angle.lib"
        Zlib = "$Libraries\zlib\Release\zlibstatic.lib"
        LiveDirectory = $trial.FullName
        RequireCache = $true
    }
    & "$PSScriptRoot\build.ps1" @kit
    $original = [IO.File]::ReadAllText("$trial\values.json")
    $modified = [IO.File]::ReadAllText($source).Replace('QColor(19, 151, 225)', 'QColor(88, 42, 225)')
    [IO.File]::WriteAllText("$trial\sample.cpp", $modified, [Text.UTF8Encoding]::new($false))
    $timer = [Diagnostics.Stopwatch]::StartNew()
    & "$PSScriptRoot\build.ps1" @kit -CardSource "$trial\sample.cpp"
    $changed = [IO.File]::ReadAllText("$trial\values.json")
    if ($original -eq $changed -or !$changed.Contains('88,42,225')) { throw 'Color did not update' }
    Write-Host "Color update without compilation in $($timer.ElapsedMilliseconds) ms"
    $process = Start-Process "$trial\preview.exe" -WorkingDirectory $trial.FullName -WindowStyle Hidden -ArgumentList '--test','studio.png' -Wait -PassThru
    if ($process.ExitCode -ne 0 -or !(Test-Path "$trial\studio.png")) {
        throw "Qt self-test failed at step $($process.ExitCode)"
    }
    Write-Host 'Frame, privacy, slide and scene tests passed'
} finally {
    Get-ChildItem -LiteralPath $trial.FullName -File | Remove-Item -Force
    Remove-Item -LiteralPath $trial.FullName
}
