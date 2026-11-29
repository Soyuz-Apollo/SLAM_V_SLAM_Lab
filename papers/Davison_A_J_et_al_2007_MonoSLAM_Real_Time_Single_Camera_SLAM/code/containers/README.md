# Контейнер MonoSLAM для Ubuntu

Для **авторской SceneLib с добавлением новых 3D-точек** используется отдельный
[Dockerfile.original](Dockerfile.original). Сборка, тесты и запуск:
[инструкция SceneLib](../legacy/UBUNTU.md#6-docker).
Ниже описан контейнер прежней сторонней реализации, не авторского движка.

Реализация: `../github_marcromani_MonoSLAM`. Dockerfile: [Dockerfile.marcromani](Dockerfile.marcromani). Полная инструкция и диагностика ошибки Абдулы: [UBUNTU.md](../UBUNTU.md).

Из папки реализации:

```bash
bash ../containers/docker-monoslam.sh build
bash ../containers/docker-monoslam.sh self-test
bash ../containers/docker-monoslam.sh calibration 8 8 0.0335 1.5 camera.xml --camera /dev/video0
bash ../containers/docker-monoslam.sh monoslam camera.xml 8 8 0.0335 --camera /dev/video0
```

Образ собирается из текущего кода на базе Ubuntu 24.04. Во время сборки выполняются синтетические проверки без GUI и с виртуальным X11-дисплеем. По умолчанию контейнер выводит `monoslam --help`.

Для записи без GUI передай `--video recording.avi --headless`; для реальной камеры и окна нужен локальный Docker Engine на Linux и X11/XWayland. На macOS тестируется работа с синтетическими изображениями, а не прямой доступ к USB-камере.

Явная сборка под x86_64 на ARM-машине:

```bash
MONOSLAM_IMAGE=slam-v-slam-lab/monoslam:ubuntu24.04-amd64 bash ../containers/docker-monoslam.sh build --platform linux/amd64
```

Имя образа для запуска задаётся той же переменной `MONOSLAM_IMAGE`. Выполненные проверки: [BUILD_VERIFICATION.md](BUILD_VERIFICATION.md).
