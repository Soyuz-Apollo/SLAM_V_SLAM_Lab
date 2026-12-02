# Отчёт по сборке и запуску MonoSLAM

Саид, 2 декабря 2026 года
Ветка: `said/monoslam`
Исходный коммит: `4f3cd6ecb551b0894a34f5b4c30cfbe63995e9d9`

## Что нужно было сделать

По общему заданию мне нужно было собрать авторскую MonoSLAM, запустить тесты и проверить, добавляются ли новые точки в карту. Для этого использовалась SceneLib 1.0 из папки `code/legacy/`.

## На чём запускал

У меня Windows, поэтому работа шла через Ubuntu в WSL2. Окружение получилось таким:

- Ubuntu 26.04.1 LTS, x86_64;
- GCC/G++ 15.2.0;
- CMake 4.2.3;
- OpenCV 4.10.0;
- Python 3.14.4.

Сборка — Release, C++14, в четыре потока. Для проверки использовалась готовая авторская запись `TestSeqMonoSLAM`, без подключения камеры и без графического окна.

## Сборка и запуск

Ниже оставил команды, чтобы можно было повторить проверку. Они выполняются в Ubuntu из корня репозитория.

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

Запись содержит 1000 кадров. При скачивании скрипт проверил SHA-256 архива:
`78605cd814daf16d6c7393af9369ebcf76e85560ae94853e12f95b1cd38b3068`.
Если данные уже скачаны, повторно выполнять команду загрузки не нужно.

## Какая возникла проблема

Сначала прошли только два теста из трёх. На авторской записи программа не могла открыть `known_patch0.pgm`, хотя файл был на месте.

Причина оказалась в окончаниях строк: после клонирования на Windows файл `monoslam_state.ini` был в формате CRLF. Старый парсер считывал лишний символ CR вместе с именем картинки. После перевода INI в LF тест заработал. В `.gitattributes` добавлено правило `*.ini text eol=lf`, чтобы при следующем клонировании эта проблема не повторялась.

Сам алгоритм менять не потребовалось. При сборке были предупреждения о старом синтаксисе библиотек, но ошибок сборки не было.

## Что получилось

После исправления прошли все три теста:

```text
original_zero_rotation: Passed
original_runner: Passed
original_map_growth: Passed
100% tests passed, 0 tests failed out of 3
Total Test time (real) = 18.96 sec
```

При отдельном запуске на всей записи получился такой итог:

```text
SUMMARY frames=1000 initial=4 max_features=26 max_full=25 matched_frames=1000
```

Программа обработала все 1000 кадров. В начале было четыре известные точки, а максимальное число полностью определённых 3D-точек достигло 25. Значит, карта действительно пополнялась по ходу движения.

`max_features=26` учитывает также признаки, глубина которых ещё уточняется. Максимумы `max_features` и `max_full` могут быть на разных кадрах. Значение `matched_frames=1000` означает, что на каждом кадре было хотя бы одно успешное сопоставление.

Траектория сохранена в `build/monoslam-original/trajectory.csv`. Логи сборки, тестов и запуска находятся в той же папке: `configure.log`, `build.log`, `ctest.log`, `run.log`. Сборка и сырые данные в Git не добавлены.

## Вывод

В моём окружении авторская MonoSLAM собирается и проходит тесты. Основной результат этой проверки — рост карты с четырёх до 25 полностью определённых точек на авторской записи.

Точность траектории по ATE/RPE в этой работе не оценивалась. Камера, графический режим и релокализация тоже не проверялись. Следующий этап задания — изучить SVO 2014 года и сравнить его подход с MonoSLAM.
