param(
    [Parameter(Mandatory)][string]$Qmake,
    [string]$TelegramAngle,
    [string]$Zlib,
    [string]$Output = "$env:TEMP\VoxgramWalletPreview.exe"
)
$ErrorActionPreference = 'Stop'
$root = Resolve-Path "$PSScriptRoot\..\..\Telegram"
$source = Get-Content "$root\SourceFiles\info\profile\info_profile_wallet.cpp" -Raw -Encoding UTF8
$translations = Get-Content "$root\Resources\langs\lang.strings" -Raw -Encoding UTF8
$work = New-Item -ItemType Directory -Path (Join-Path $env:TEMP ("vl2-" + [guid]::NewGuid()))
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
$keys = [regex]::Matches($translations, '(?m)^"(lng_vxc_\w+)"\s*=\s*("[^"]*");')
$strings = foreach ($key in $keys) {
    'inline QString ' + $key.Groups[1].Value + '(int) { return QStringLiteral(' + $key.Groups[2].Value + '); }'
}
[IO.File]::WriteAllLines("$work\card.inc", [string[]]$functions, $utf8)
[IO.File]::WriteAllLines("$work\strings.inc", [string[]]$strings, $utf8)
Copy-Item "$PSScriptRoot\preview.cpp" $work.FullName
Push-Location $work.FullName
try {
    @'
QT += widgets
CONFIG += release c++17
CONFIG -= debug_and_release debug
QMAKE_CXXFLAGS += /utf-8
TARGET = VoxgramWalletPreview
SOURCES = preview.cpp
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
Copy-Item $binary.FullName -Destination $Output -Force
Write-Output "Built $Output"
