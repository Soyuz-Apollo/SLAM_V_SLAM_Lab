# Реализации MonoSLAM

Для изучения **авторского алгоритма с добавлением новых точек** начни с
[SceneLib 1.0 в legacy](legacy/README.md):
[Ubuntu](legacy/UBUNTU.md), [macOS](legacy/MACOS.md),
[происхождение](legacy/PROVENANCE.md), [проверки](legacy/VERIFICATION.md).
Это отдельная сборка `build/monoslam-original/bin/monoslam-original`.

Краткие команды обновления, сборки и запуска: [памятка для Абдулы и участников лаборатории](UBUNTU_QUICKSTART.md).

Для `github_marcromani_MonoSLAM` добавлены актуальная [инструкция Ubuntu](UBUNTU.md), [контейнер](containers/README.md) и [отчёт проверок](containers/BUILD_VERIFICATION.md).

| Каталог | Происхождение | Что перенесено |
| --- | --- | --- |
| `legacy/` | Авторская SceneLib 1.0, MonoSLAMGlow, VW34 | Современный CMake, запускатель OpenCV, macOS/Ubuntu, отдельный Docker; архивы и лицензии сверены |
| `github_marcromani_MonoSLAM/` | `marcromani/MonoSLAM` | Снимок рабочей папки на базе commit `e622c1063213313b6df9264830c16b8cf33b8f8f`, включая локальные исправления |
| `github_rrg-polito_mono-slam/` | `rrg-polito/mono-slam` | Снимок ROS-реализации на базе commit `9fdb300914d5ce3f99d1b8085fab3ce4499e9873`, с исходной лицензией |

Подробности: [import_report.json](import_report.json). Снимки не содержат вложенных `.git`, сборок, архивов и записей датасетов. Их изменения теперь можно отслеживать основным репозиторием лаборатории. Официальные исходники и сторонние реализации не считаются взаимозаменяемыми без проверки.

## Учебная Сторонняя Реализация

У `marcromani/MonoSLAM` карта не пополняется новыми 3D-точками:
отслеживаются начальные точки доски. Для изучения полноценной инициализации
новых признаков используй авторскую реализацию выше.

У импортированной `github_marcromani_MonoSLAM` уже есть локальный CMake для C++14 и OpenCV 4. Из корня лаборатории:

```bash
cmake -S papers/Davison_A_J_et_al_2007_MonoSLAM_Real_Time_Single_Camera_SLAM/code/github_marcromani_MonoSLAM -B build/monoslam -DCMAKE_BUILD_TYPE=Release
cmake --build build/monoslam --parallel
```

Исполняемые файлы: `build/monoslam/bin/monoslam` и `build/monoslam/bin/calibration`. Для проверки без физической камеры выполни `ctest --test-dir build/monoslam --output-on-failure`. Команды реальной калибровки и запуска приведены в [UBUNTU.md](UBUNTU.md). Исторические заметки могут содержать старый синтаксис аргументов.

Авторскую запись теперь можно скачать воспроизводимо:
`python3 papers/Davison_A_J_et_al_2007_MonoSLAM_Real_Time_Single_Camera_SLAM/code/legacy/tests/download_example.py data/monoslam-original`.
Запуск и проверка описаны в [инструкции SceneLib](legacy/UBUNTU.md).
Реальные записи в Git не добавлены.

## Контейнеры

В `containers/` находятся независимые `Dockerfile.marcromani` и
[`Dockerfile.original`](containers/Dockerfile.original). Последний собирает
SceneLib с новым интерфейсом OpenCV, без старого GLOW. Образы и команды
двух реализаций различаются. ROS-реализация этими контейнерами не собирается.

## Лицензии

Лицензия ROS-реализации сохранена в `github_rrg-polito_mono-slam/LICENSE.md`.
Для `marcromani/MonoSLAM` отдельный файл лицензии при импорте не обнаружен.
Лицензии авторской SceneLib и VW34, включая отдельную лицензию VNL,
перечислены в [PROVENANCE.md](legacy/PROVENANCE.md).
