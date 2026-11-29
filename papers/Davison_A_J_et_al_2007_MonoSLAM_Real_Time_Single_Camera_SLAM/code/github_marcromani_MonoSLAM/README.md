# MonoSLAM

Актуальная инструкция лаборатории: [Ubuntu, калибровка и запуск](../UBUNTU.md). Контейнер и результаты проверок: [containers/README.md](../containers/README.md).

Для выбора камеры теперь используется `--camera 0` или `--camera /dev/video0`; последний позиционный аргумент программы `calibration` задаёт выходной XML-файл. `--diagnostics` выводит сведения об OpenCV и графическом сеансе.

Ниже сохранено исходное описание автора реализации.

A concise and thoroughly documented C++ implementation of the seminal work by [Davison et *al.* 2007](https://www.doc.ic.ac.uk/~ajd/Publications/davison_etal_pami2007.pdf), with parallel feature integration.

Runs at 30 Hz on commodity hardware, check the [sample videos](https://www.youtube.com/watch?v=zg3O0ZN1_rI&list=PLQjxkIPDI8hgJj4gUFwuYeaorkd8JWDpo).
