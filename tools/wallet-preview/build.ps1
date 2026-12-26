param(
    [Parameter(Mandatory)][string]$Qmake,
    [string]$TelegramAngle,
    [string]$Zlib,
    [string]$Output = "$env:TEMP\VoxgramWalletPreview.exe",
    [string]$LiveDirectory,
    [switch]$RequireCache,
    [switch]$PanelTest,
    [string]$CardSource = "$PSScriptRoot\..\..\Telegram\SourceFiles\info\profile\info_profile_wallet.cpp"
)
$ErrorActionPreference = 'Stop'
$root = Resolve-Path "$PSScriptRoot\..\..\Telegram"
$source = Get-Content $CardSource -Raw -Encoding UTF8
$translations = Get-Content "$root\Resources\langs\lang.strings" -Raw -Encoding UTF8
$scratch = Join-Path $env:TEMP ("vl2-" + [guid]::NewGuid())
$work = New-Item -ItemType Directory -Path $scratch
function Build-DesignPreview {
    $utf8 = [Text.UTF8Encoding]::new($false)

    function Get-CardFunction([string]$signature) {
        $pattern = '(?ms)^' + [regex]::Escape($signature) + '[^\r\n]*\{.*?^\}'
        $found = [regex]::Matches($source, $pattern)
        if ($found.Count -ne 1) { throw "Cannot extract $signature" }
        return $found[0].Value
    }

    $functions = @(
        Get-CardFunction '[[nodiscard]] QString FormatBalance('
        Get-CardFunction 'QString WalletCard::title('
        Get-CardFunction 'QString WalletCard::action('
        Get-CardFunction 'int WalletCard::resizeGetHeight('
        Get-CardFunction 'void WalletCard::paintEvent('
    )
    if ($source -notmatch '_transition\.start\([^\r\n]*,\s*(\d+)\);') {
        throw 'Check WalletCard animation duration'
    }
    $duration = [int]$Matches[1]
    $values = [Collections.Generic.List[int]]::new()
    function ConvertTo-LiveSource([string]$text) {
        if (!$LiveDirectory) { return $text }
        $text = [regex]::Replace($text, 'QColor\("#([a-fA-F0-9]{6})"\)', {
            param($hex)
            $rgb = foreach ($pos in 0,2,4) { [Convert]::ToInt32($hex.Groups[1].Value.Substring($pos,2), 16) }
            "QColor($($rgb -join ','))"
        })
        return [regex]::Replace($text, '\b(?:Px|QColor)\(\s*\d+(?:\s*,\s*\d+)*\s*\)', {
            param($call)
            [regex]::Replace($call.Value, '\d+', {
                param($number)
                $index = $values.Count
                $values.Add([int]$number.Value)
                "Live::number($index)"
            })
        })
    }
    $values.Add($duration)
    $functions = @(ConvertTo-LiveSource ($functions -join "`n"))
    $keys = [regex]::Matches($translations, '(?m)^"(lng_vxc_\w+)"\s*=\s*("[^"]*");')
    $strings = foreach ($key in $keys) {
        'inline QString ' + $key.Groups[1].Value + '(int) { return QStringLiteral(' + $key.Groups[2].Value + '); }'
    }
    [IO.File]::WriteAllLines("$work\card.inc", [string[]]$functions, $utf8)
    [IO.File]::WriteAllLines("$work\strings.inc", [string[]]$strings, $utf8)
    if ($PanelTest) {
        Copy-Item "$PSScriptRoot\panel_test.cpp" "$work\preview.cpp"
        Copy-Item "$root\SourceFiles\core\design_panel.h" $work.FullName
        Copy-Item "$root\SourceFiles\core\design_geometry.h" $work.FullName
    } else {
        Copy-Item "$PSScriptRoot\preview.cpp" $work.FullName
    }
    $profile = ConvertTo-LiveSource ([IO.File]::ReadAllText("$PSScriptRoot\profile.h"))
    [IO.File]::WriteAllText("$work\profile.h", $profile, $utf8)
    Copy-Item "$PSScriptRoot\studio.h" $work.FullName
    Copy-Item "$PSScriptRoot\timeline.h" $work.FullName
    $scenes = Get-ChildItem "$PSScriptRoot\scenes" -Filter '*.cpp' -File | Sort-Object Name
    $entries = foreach ($scene in $scenes) {
        if ($scene.BaseName -notmatch '^[a-zA-Z_]\w*$') { throw "Invalid scene name $scene" }
        $name = $scene.BaseName
        $body = ConvertTo-LiveSource ([IO.File]::ReadAllText($scene.FullName))
        [IO.File]::WriteAllText("$work\$name.cpp", $body, $utf8)
        "namespace $name {`n#include `"$name.cpp`"`n}"
    }
    $entries = @($entries) + 'const Scene scenes[] = {'
    foreach ($scene in $scenes) {
        $entries += "{ $($scene.BaseName)::title, &$($scene.BaseName)::paint },"
    }
    $entries += '};'
    [IO.File]::WriteAllLines("$work\scenes.inc", [string[]]$entries, $utf8)
    $style = Get-Content "$root\SourceFiles\info\info.style" -Raw
    $metrics = foreach ($key in @(
        'infoDesiredWidth', 'infoMinimalWidth', 'infoProfileTopBarPhotoTop',
        'infoProfileTopBarPhotoSize', 'infoProfileTopBarTitleTop',
        'infoProfileTopBarStatusTop', 'infoLayerTopBarHeight',
        'infoProfileTopBarActionButtonSize', 'infoProfileSkip'
    )) {
        if ($style -notmatch "(?m)^${key}: (\d+)px;") { throw "Missing $key" }
        "constexpr auto $key = $($Matches[1]);"
    }
    if ($style -notmatch 'infoProfileTopBarHeightMax: (\d+)px \+ infoLayerTopBarHeight;') {
        throw 'Check profile header geometry'
    }
    $metrics += "constexpr auto headerHeight = $($Matches[1]) + infoLayerTopBarHeight - infoProfileTopBarActionButtonSize;"
    [IO.File]::WriteAllLines("$work\metrics.inc", [string[]]$metrics, $utf8)
    $icons = foreach ($icon in @(
        'menu/edit', 'menu/qr_code', 'menu/gift_premium', 'info/info_close',
        'info/info_stories_archive', 'info/info_stories_recent'
    )) {
        $name = Split-Path $icon -Leaf
        Copy-Item "$root\Resources\icons\$icon.png" "$work\$name.png"
        "<file>$name.png</file>"
    }
    [IO.File]::WriteAllText("$work\icons.qrc", "<RCC><qresource> $icons </qresource></RCC>", $utf8)
    if ($LiveDirectory) {
        $cache = New-Item -ItemType Directory -Force -Path $LiveDirectory
        $parts = @(Get-ChildItem $work.FullName -File | Sort-Object Name | Get-FileHash | ForEach-Object Hash)
        $key = (@($Qmake,$TelegramAngle,$Zlib) + $parts) -join '|'
        $stamp = "$cache\build.key"
        $json = ConvertTo-Json -Compress -InputObject $values.ToArray()
        if ((Test-Path $stamp) -and [IO.File]::ReadAllText($stamp) -eq $key -and (Test-Path "$cache\preview.exe")) {
            [IO.File]::WriteAllText("$cache\values.json", $json, $utf8)
            return
        }
        if ($RequireCache) { throw 'Preview cache miss. Run watch.ps1 -Once first.' }
    }
    $defaults = if ($LiveDirectory) { $values -join ',' } else { "$duration" }
    [IO.File]::WriteAllText("$work\defaults.inc", $defaults, $utf8)
    Push-Location $work.FullName
    try {
        @'
    QT += widgets
    CONFIG += release c++17
    CONFIG -= debug_and_release debug
    QMAKE_CXXFLAGS += /utf-8
    QMAKE_CXXFLAGS_RELEASE -= -O2
    QMAKE_CXXFLAGS_RELEASE += /Od
    TARGET = VoxgramWalletPreview
    SOURCES = preview.cpp
    RESOURCES = icons.qrc
'@ | Set-Content preview.pro -Encoding ascii
        & $Qmake preview.pro
        if ($LASTEXITCODE) { throw 'qmake failed' }
        if ($TelegramAngle) {
            $angle = (Resolve-Path $TelegramAngle).Path
            $compression = (Resolve-Path $Zlib).Path
            $makefile = [IO.File]::ReadAllText("$work\Makefile")
            $makefile = $makefile -replace '(?i)\S+\\libEGL\.lib\b', ('"' + $angle + '"')
            $makefile = $makefile -replace '(?i)\S+\\libGLESv2\.lib\b', ('"' + $compression + '" d3d9.lib')
            [IO.File]::WriteAllText("$work\Makefile", $makefile, $utf8)
        }
        & nmake /NOLOGO /S
        if ($LASTEXITCODE) { throw 'nmake failed' }
        $binary = Get-ChildItem -Filter VoxgramWalletPreview.exe -Recurse | Select-Object -First 1
    } finally {
        Pop-Location
    }
    if ($LiveDirectory) {
        Copy-Item $binary.FullName -Destination "$cache\preview.exe" -Force
        [IO.File]::WriteAllText("$cache\values.json", $json, $utf8)
        [IO.File]::WriteAllText($stamp, $key, $utf8)
        return
    }
    Copy-Item $binary.FullName -Destination $Output -Force
    Write-Output "Built $Output"
}

try {
    Build-DesignPreview
} finally {
    if ($work.FullName -eq [IO.Path]::GetFullPath($scratch) -and
        $work.Parent.FullName -eq (Get-Item -LiteralPath $env:TEMP).FullName -and
        $work.Name -match '^vl2-[a-f0-9-]{36}$') {
        Remove-Item -LiteralPath $work.FullName -Recurse -Force -ErrorAction SilentlyContinue
    }
}
