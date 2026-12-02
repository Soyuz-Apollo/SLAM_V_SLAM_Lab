# Саид: сборка и запуск авторской MonoSLAM

Дата: 2 декабря 2026 года. Ветка: `said/monoslam`.
Исходный commit: `4f3cd6ecb551b0894a34f5b4c30cfbe63995e9d9`.
Сборка и тесты выполнены на компьютере Саида.

## Цель и окружение

Собрать авторскую SceneLib 1.0 из `code/legacy/`, выполнить тесты и подтвердить добавление новых 3D-точек на авторской записи.

- Windows, Ubuntu 26.04.1 LTS через WSL2, x86_64.
- Ядро: `6.18.58.1-microsoft-standard-WSL2`.
- GCC/G++ 15.2.0, CMake 4.2.3, OpenCV 4.10.0, Python 3.14.4.
- Release, C++14, сборка в четыре потока. Запуск без GUI и физической камеры.

## Команды

В Ubuntu, из корня репозитория:

```bash
sudo apt update
sudo apt install cmake libopencv-dev pkg-config
ORIG=papers/Davison_A_J_et_al_2007_MonoSLAM_Real_Time_Single_Camera_SLAM/code/legacy
python3 "$ORIG/tests/download_example.py" data/monoslam-original
cmake -S "$ORIG" -B build/monoslam-original -DCMAKE_BUILD_TYPE=Release \
  -DSCENELIB_TEST_SEQUENCE="$PWD/data/monoslam-original/TestSeqMonoSLAM"
cmake --build build/monoslam-original --parallel 4
ctest --test-dir build/monoslam-original --output-on-failure
build/monoslam-original/bin/monoslam-original \
  --settings "$ORIG/MonoSLAMGlow/monoslam_state.ini" \
  --sequence data/monoslam-original/TestSeqMonoSLAM --headless \
  --csv build/monoslam-original/trajectory.csv
```

Загрузчик отказывается перезаписывать существующий датасет; при повторном запуске шаг скачивания пропустить.
SHA-256 авторского архива проверен загрузчиком:
`78605cd814daf16d6c7393af9369ebcf76e85560ae94853e12f95b1cd38b3068`.

## Возникшая ошибка и исправление

Первоначально прошли два теста из трёх. Тест авторской записи завершился ошибкой чтения `known_patch0.pgm`: Windows преобразовал окончания строк `monoslam_state.ini` в CRLF, а исторический парсер сохранил CR в имени файла.
INI переведён в LF, добавлено правило `*.ini text eol=lf` в корневой `.gitattributes`.
Алгоритмический C++-код не изменялся. Во время сборки были предупреждения о старом синтаксисе библиотек; сборка завершилась успешно.

## Результаты

После исправления:

```text
original_zero_rotation: Passed
original_runner: Passed
original_map_growth: Passed
100% tests passed, 0 tests failed out of 3
Total Test time (real) = 18.96 sec
```

Отдельный запуск авторской записи:

```text
SUMMARY frames=1000 initial=4 max_features=26 max_full=25 matched_frames=1000
```

- Обработаны все 1000 кадров.
- Начальная карта: 4 известные точки.
- Максимум полностью инициализированных 3D-точек: 25.
- Максимум признаков вместе с частично инициализированными: 26. Эти максимумы могут приходиться на разные кадры.
- На каждом из 1000 кадров было хотя бы одно успешное визуальное сопоставление.

Локальные артефакты: `build/monoslam-original/{configure.log,build.log,ctest.log,run.log,trajectory.csv}`.
Сборка, сырые кадры и траектория в Git не включаются.

## Вывод и ограничения

Сборка авторской MonoSLAM в данной среде работает. Рост карты с 4 до 25 полностью инициализированных точек подтверждает выполнение практического сценария с добавлением новых точек.
Число точек и успешные сопоставления не измеряют точность траектории. ATE/RPE не вычислялись; физическая камера, GUI и релокализация не проверялись.
Изучение SVO и сравнение алгоритмов остаются отдельной учебной частью задания; этот отчёт их выполнение не утверждает.
