# Voxgram Design for Windows

## Быстрый запуск

Откройте `start.cmd` или запустите `.\watch.ps1` из PowerShell 7.
Скрипт использует x64 MSVC из F:\VS и статическую Qt 5.15.18 из
F:\TBuild\Libraries\win64. Для другой установки укажите параметры
`-DevShell` и `-Libraries`. Запускайте только доверенные исходники.

Держите окно открытым во время редактирования. При сохранении меняются
числовые аргументы Px, QColor(R,G,B), QColor(R,G,B,A), QColor("#RRGGBB")
и длительность перехода VXC. Для этого достаточно сохранить файл с тем же
числом параметров в тех же местах. При правке структуры функций утилита
соберёт отдельное окно и перезапустит его. Диагностика компилятора
выводится в консоли. После ошибки сохраните исправленный файл ещё раз.
Закройте окно предпросмотра, чтобы завершить наблюдение.

- Карточка берётся из Telegram/SourceFiles/info/profile/info_profile_wallet.cpp.
  Поддержаны FormatBalance, title, action, resizeGetHeight и paintEvent.
- Макет профиля задаёт profile.h вместе с выбранными размерами info.style.
  Появление секции имитирует раскрытие по высоте. Для суммы и блика
  используется прогресс из функции отрисовки карточки.
- Для новой демонстрации скопируйте scenes/Inbox.cpp в файл с уникальным
  именем, допустимым для пространства имён C++. Сохраните title и функцию
  paint(QPainter &, QRect, double, bool). Последние аргументы задают прогресс
  от 0 до 1 и светлую тему. Длительность примера составляет 640 мс.
  Для виджетов с зависимостями Desktop нужен адаптер и тестовые данные.
- Пробел переключает паузу. Стрелки сдвигают время примерно на 1/60 секунды.
  Ползунок позволяет выбрать любой момент. PNG сохраняет только сцену.
- Для проверки запустите `.\watch.ps1 -Once`, затем `.\test.ps1`.
  Проверка работает с копией исходника и временными файлами.

## Standalone build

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
