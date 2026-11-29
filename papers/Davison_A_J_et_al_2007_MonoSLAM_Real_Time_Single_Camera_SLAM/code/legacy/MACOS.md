# Авторская MonoSLAM На macOS

Проверена нативная сборка на Apple Silicon. Команды выполняются из корня
`SLAM_V_SLAM_Lab`. Исходники старого GLOW и FireWire не компилируются:
ввод изображений и окно обеспечивает OpenCV.

```bash
xcode-select --install
brew install cmake opencv@4 python
ORIG="papers/Davison_A_J_et_al_2007_MonoSLAM_Real_Time_Single_Camera_SLAM/code/legacy"
cmake -S "$ORIG" -B build/monoslam-original \
  -DCMAKE_BUILD_TYPE=Release \
  -DOpenCV_DIR="$(brew --prefix opencv@4)/lib/cmake/opencv4"
cmake --build build/monoslam-original --parallel 4
ctest --test-dir build/monoslam-original --output-on-failure
python3 "$ORIG/tests/download_example.py" data/monoslam-original
./build/monoslam-original/bin/monoslam-original \
  --settings "$ORIG/MonoSLAMGlow/monoslam_state.ini" \
  --sequence data/monoslam-original/TestSeqMonoSLAM \
  --csv build/monoslam-original/trajectory.csv
```

Если инструменты Xcode уже установлены, первый шаг не нужен.
Для повторной загрузки данных выбирай новую папку: скрипт не перезаписывает
существующую последовательность.

Полная автоматическая проверка роста карты:

```bash
cmake -S "$ORIG" -B build/monoslam-original \
  -DSCENELIB_TEST_SEQUENCE="$PWD/data/monoslam-original/TestSeqMonoSLAM"
ctest --test-dir build/monoslam-original --output-on-failure
```

Для камеры используй индекс `--camera 0` вместо Linux-пути `/dev/video2`.
Пример с уже подготовленным XML:

```bash
./build/monoslam-original/bin/monoslam-original \
  --calibration camera.xml --camera 0 --cols 8 --rows 8 --square 0.036
```

macOS должна разрешить доступ к камере приложению, из которого запущена
команда, например Terminal. XML должен соответствовать этой камере и её
разрешению. Доступ к физической камере Mac в этой проверке не испытывался.

Подробности начальной доски, масштаба, отображаемых счётчиков, режима без окна
и ограничений алгоритма одинаковы с [инструкцией Ubuntu](UBUNTU.md).
Intel Mac отдельно не проверялся. Ubuntu x86_64 в Docker на Apple Silicon
проверяется через эмуляцию и не заменяет тест нативного Intel Mac.
