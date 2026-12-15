# MV-2 Style (VST3)
Up/Down компрессор: Upward подтягивает тихое, Downward прижимает громкое.
Параметры: Threshold/Ratio для обоих, Attack, Release, Knee, Make-Up, Mix, Bypass, Delta, A/B, Undo/Redo.

## Сборка на GitHub (без установки чего-либо на компьютер)
1. Создай репозиторий на github.com и загрузи в него ВСЁ содержимое этой папки (включая скрытую папку .github).
2. Вкладка **Actions** -> дождись зелёной галочки у "Build VST3".
3. Открой завершённый запуск -> внизу **Artifacts** -> скачай `MV2Style-windows-latest`.
4. Распакуй, папку `MV-2 Style.vst3` положи в `C:\Program Files\Common Files\VST3`.

## Локальная сборка
    cmake -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build --config Release

JUCE распространяется под AGPLv3 / коммерческой лицензией; для личного использования — без проблем.
