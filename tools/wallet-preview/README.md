# My Profile and WalletCard preview for Windows

Run in an x64 MSVC developer PowerShell with a static Qt SDK. This standalone
tool extracts the current WalletCard paint, sizing, label and amount routines
from the working tree at build time. Rebuild the preview after editing them.
It does not build Desktop, access accounts or contact the network.

```powershell
$libs = 'F:\TBuild\Libraries\win64'
.\build.ps1 -Qmake "$libs\Qt-5.15.18\bin\qmake.exe" -TelegramAngle "$libs\tg_angle\out\Release\tg_angle.lib" -Zlib "$libs\zlib\Release\zlibstatic.lib"
& "$env:TEMP\VoxgramWalletPreview.exe"
```

Omit both library overrides for a standard Qt kit. The Telegram kit
uses a combined ANGLE library. Only the temporary Makefile is patched.

For a smoke test, run the executable with `--png preview.png`. Expect a
visible amount, hidden amount, unlinked wallet and unavailable balance.
In the window, change the width, theme or nanoVXC input and click the eye.
Run with `--profile comparison.png` for the whole profile before and after.
Toggle the VXC checkbox, change the theme and scroll the window. The
surrounding profile is simulated using info.style dimensions and the
client's icon masks. It models a self profile with no posted stories,
some archived stories and gifts. It does not instantiate the session,
live story lists, dynamic headers or edit controls.
The wrapper supplies sample data, a 100% layout scale, Russian strings and
a Qt animation clock. Fonts, rasterization, hover and timing may differ
from Desktop. The Wallet link is inert.
