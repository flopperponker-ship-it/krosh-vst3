KROSH — Одноползунковый биткрашер VST3 для FL Studio
====================================================

В этом архиве содержится готовый C++ / JUCE 8 проект плагина KROSH Bitcrusher
с точно такой же математикой искажения (1 макро-ползунок CRUSH) и живой
анимацией квантования, как в веб-прототипе.

СПОСОБ 1 — Собрать .vst3 бесплатно в облаке (без установки Visual Studio):
1. Создайте новый репозиторий на GitHub и загрузите туда все файлы из архива.
2. Откройте вкладку Actions -> "Build KROSH VST3 for FL Studio" -> Run workflow.
3. Через ~4 минуты скачайте готовый архив "KROSH-Windows-VST3" (или macOS).

СПОСОБ 2 — Собрать локально на Windows / macOS:
1. Установите CMake (3.22+) и Visual Studio 2022 (Desktop development with C++)
   или Xcode на macOS.
2. Выполните в терминале внутри папки проекта:
   cmake -B build -DCMAKE_BUILD_TYPE=Release
   cmake --build build --config Release --target KROSH_VST3
3. Готовый плагин появится в:
   build/KROSH_artefacts/Release/VST3/KROSH Bitcrusher.vst3

УСТАНОВКА В FL STUDIO:
1. Скопируйте папку "KROSH Bitcrusher.vst3" в:
   Windows: C:\Program Files\Common Files\VST3\
   macOS:   /Library/Audio/Plug-Ins/VST3/
2. Откройте FL Studio -> Options -> Manage Plugins -> Find installed plugins.
3. Найдите "KROSH Bitcrusher" в списке эффектов, поставьте звёздочку и добавьте
   в любой слот микшера! Ползунок "Crush" полностью поддерживает автоматизацию
   (Create automation clip).
