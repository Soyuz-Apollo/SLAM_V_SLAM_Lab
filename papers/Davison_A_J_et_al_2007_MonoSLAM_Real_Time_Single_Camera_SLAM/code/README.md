# Реализации MonoSLAM

Краткие команды обновления, сборки и запуска: [памятка для Абдулы и участников лаборатории](UBUNTU_QUICKSTART.md).

Для `github_marcromani_MonoSLAM` добавлены актуальная [инструкция Ubuntu](UBUNTU.md), [контейнер](containers/README.md) и [отчёт проверок](containers/BUILD_VERIFICATION.md).

| Каталог | Происхождение | Что перенесено |
| --- | --- | --- |
| `legacy/` | Старый SceneLib/MonoSLAMGlow и зависимости | Исходники, локальный CMake и настройки камеры; версию архивов и лицензии нужно уточнить |
| `github_marcromani_MonoSLAM/` | `marcromani/MonoSLAM` | Снимок рабочей папки на базе commit `e622c1063213313b6df9264830c16b8cf33b8f8f`, включая локальные исправления |
| `github_rrg-polito_mono-slam/` | `rrg-polito/mono-slam` | Снимок ROS-реализации на базе commit `9fdb300914d5ce3f99d1b8085fab3ce4499e9873`, с исходной лицензией |

Подробности: [import_report.json](import_report.json). Снимки не содержат вложенных `.git`, сборок, архивов и записей датасетов. Их изменения теперь можно отслеживать основным репозиторием лаборатории. Официальные исходники и сторонние реализации не считаются взаимозаменяемыми без проверки.

## Начать с CMake-реализации

У импортированной `github_marcromani_MonoSLAM` уже есть локальный CMake для C++14 и OpenCV 4. Из корня лаборатории:

```bash
cmake -S papers/Davison_A_J_et_al_2007_MonoSLAM_Real_Time_Single_Camera_SLAM/code/github_marcromani_MonoSLAM -B build/monoslam -DCMAKE_BUILD_TYPE=Release
cmake --build build/monoslam --parallel
```

Исполняемые файлы: `build/monoslam/bin/monoslam` и `build/monoslam/bin/calibration`. Для проверки без физической камеры выполни `ctest --test-dir build/monoslam --output-on-failure`. Команды реальной калибровки и запуска приведены в [UBUNTU.md](UBUNTU.md). Исторические заметки могут содержать старый синтаксис аргументов.

Исходная тестовая последовательность остаётся в прежнем проекте: `/Users/m/Desktop/SLAM_V_SLAM/monoslam_code/TestSeqMonoSLAM`. При использовании размести её в `data/monoslam/TestSeqMonoSLAM/` и передай новый путь приложению. Реальные записи в Git не добавлены.

## Контейнеры

В `containers/` находится Dockerfile Ubuntu 24.04 для `github_marcromani_MonoSLAM` и скрипт сборки/запуска с камерой, X11/XWayland либо записью без GUI. `legacy/` с GLOW/OpenGL и ROS-реализация используют другие зависимости и этим контейнером не собираются.

## Лицензии

Лицензия ROS-реализации сохранена в `github_rrg-polito_mono-slam/LICENSE.md`. Для `marcromani/MonoSLAM` отдельный файл лицензии при импорте не обнаружен. Для остальных исходников нужно проверить уведомления в исходных файлах и условия автора до внешнего распространения.
