# Voxgram Design for Windows

## Правка геометрии в полном клиенте

1. Запустите Desktop в режиме Design и разблокируйте аккаунт.
2. Наведите мышь на виджет главного окна и нажмите Ctrl + Alt + Shift + G.
   Если выбрана вложенная кнопка, нажмите «Родитель» для перехода на уровень выше.
3. Измените числа в поле панели или нажмите «Строка C++…» и выберите
   файл до 4 МБ и номер строки. При сохранении проверяется та же строка
   примерно каждые 600 мс. Ввод вручную отключает чтение файла.
4. Нажмите «Вернуть» для отмены. При смене выбора, закрытии панели
   или блокировке правка тоже отменяется, если клиент сам не изменил геометрию.

Поддерживаются одиночные вызовы с целыми числами, например
`_card->setGeometry(16, 104, 360, 146);`, `move(20, 90);` или `resize(320, 120);`.
Координаты отсчитываются от родителя. Получатель вызова всегда выбран вручную.
Редактор не исполняет C++ и не записывает изменения в исходники.
Выражения, вложенные вызовы и создание компонентов требуют сборки.
Штатная раскладка может вернуть размеры при следующем пересчёте.
Элементы, нарисованные внутри одного QWidget, выбираются вместе с ним.

## Режим полного клиента

Полностью завершите предыдущий экземпляр, включая значок в трее.
Для Windows x64 в архиве GitHub Actions откройте «Voxgram Design.cmd»
рядом с Voxgram.exe. На Linux запускайте `VOXGRAM_DESIGN=1 ./Voxgram`.
На macOS из каталога с Voxgram.app выполните
`VOXGRAM_DESIGN=1 ./Voxgram.app/Contents/MacOS/"$(/usr/libexec/PlistBuddy -c 'Print :CFBundleExecutable' Voxgram.app/Contents/Info.plist)"`.
Обычный запуск без переменной окружения оставляет панель выключенной.

Работает настоящая сессия. Отправка сообщений, покупки и изменения
настроек действуют на аккаунт. Для экспериментов используйте тестовый
аккаунт. Навигация в панели открывает десять частых разделов. Остальные
экраны открываются обычным способом в самом клиенте.

Двойной клик по цвету меняет палитру в памяти. «Экспорт» записывает
развёрнутые значения в файл .tdesktop-palette и включает наблюдение.
«Файл…» загружает такую же палитру. Поддерживаются строки вида
`windowBg: #17212b;` или `windowBg: #17212bff;`. Ссылки между цветами
не обрабатываются. Ручной выбор цвета отключает наблюдение.
«Сброс» возвращает палитру. Закрытие панели также восстанавливает
скорость. Повторное открытие — Ctrl+Alt+Shift+D.

Замедление влияет на новые переходы, использующие anim::SlowMultiplier.
Кнопка записи вручную собирает 60 кадров основного окна с интервалом 50 мс
для просмотра ползунком. В кадре могут быть личные сообщения. Кадры
не сохраняются на диск и удаляются при очистке, закрытии панели и блокировке.
Отдельные окна, аппаратные видеослои и системные диалоги могут не попасть
в запись. Для изменения кода самого Desktop нужна новая сборка.

Для проверки панели отдельно от клиента передайте `-PanelTest` команде
build.ps1 с отдельным путём Output. Запустите полученный тестовый EXE,
при необходимости указав путь PNG первым аргументом. Код возврата 0
означает успех.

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
