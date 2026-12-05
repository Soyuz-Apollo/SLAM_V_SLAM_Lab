FROM ubuntu:26.04

ENV DEBIAN_FRONTEND=noninteractive

# Установка необходимых инструментов и библиотек
RUN apt-get update && apt-get install -y --no-install-recommends \
    build-essential \
    cmake \
    pkg-config \
    libopencv-dev \
    ca-certificates \
    && rm -rf /var/lib/apt/lists/*

# Рабочая директория контейнера
WORKDIR /workspace/MonoSLAM

# Копирование исходного кода MonoSLAM
COPY github_marcromani_MonoSLAM/ .

# Сборка проекта
RUN cmake -S . -B build \
    -DCMAKE_BUILD_TYPE=Release \
    && cmake --build build --parallel 4

# Запуск оболочки при старте контейнера
CMD ["/bin/bash"]
