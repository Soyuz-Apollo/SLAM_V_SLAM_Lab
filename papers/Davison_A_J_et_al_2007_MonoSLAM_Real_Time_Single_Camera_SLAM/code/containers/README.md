# Контейнеры MonoSLAM

Docker-образ успешно собран, исполняемые файлы проверены. План: сначала проверить CMake-реализацию с OpenCV 4 на небольшой последовательности, затем зафиксировать окружение и повторить этот запуск в контейнере.

Для каждого Dockerfile в соседнем README будут указаны архитектура, версии зависимостей, команды сборки и запуска, внешний том с данными, папка результатов и проверенная последовательность. Результаты запуска нужно связать с конкретным commit кода.

## Docker: реализованная сборка

Реализация: `github_marcromani_MonoSLAM`.

Проверенное окружение:
- Архитектура: x86_64.
- Базовый образ: Ubuntu 26.04.
- Система сборки: CMake.
- Язык: C++14.
- Зависимости: OpenCV 4, GCC, CMake, pkg-config.
- Git-коммит с Dockerfile: `0a98971`.

### Сборка Docker-образа

Команды выполняются из корня репозитория:

```bash
docker build \
  -f papers/Davison_A_J_et_al_2007_MonoSLAM_Real_Time_Single_Camera_SLAM/code/containers/Dockerfile \
  -t monoslam:local \
  papers/Davison_A_J_et_al_2007_MonoSLAM_Real_Time_Single_Camera_SLAM/code

```

### Проверка сборки

```bash
docker run --rm monoslam:local ls -lh build/bin/
docker run --rm monoslam:local ./build/bin/monoslam -h
```

Ожидаемые исполняемые файлы: `monoslam` и `calibration`.

### Результаты

- Сборка Docker: успешно.
- Компиляция MonoSLAM и calibration: успешно.
- Проверка исполняемых файлов: успешно.
- Запуск с реальной камерой внутри Docker: не проверен.

Для полноценного запуска требуется видеопоток и XML-файл калибровки камеры.
