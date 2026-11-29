# Davison et al., 2007: MonoSLAM

## Статья и пояснения

- [Оригинальный PDF](Davison_A_J_et_al_2007_MonoSLAM_Real_Time_Single_Camera_SLAM.pdf)
- [[Davison_2007_MonoSLAM_translation_ru|Русский перевод с формулами и рисунками]]
- [[MonoSLAM_code_study_ru|Архитектура и изучение исходников]]
- [[MonoSLAM_сборка_калибровка_и_запуск|Сборка, калибровка и запуск]]
- [[MonoSLAM_технический_долг|Известные проблемы и задачи улучшения]]
- [[Tello_MonoSLAM_test_plan_ru|План испытаний с DJI Tello]]
- [[MonoSLAM_run_commands_ru|Исторические команды запуска]]

Общие пояснения: [[slam_probability_error_derivation_ru]], [[slam_metrics_explained_ru]], [[slam_basic_terms_ground_truth_se3_rms]].

## Код и эксперименты

- [Происхождение реализаций и сборка](code/README.md)
- [Авторская MonoSLAM / SceneLib 1.0: Ubuntu и macOS](code/legacy/README.md)
- [Паспорт импортированных исходников](code/import_report.json)
- [Эксперименты](experiments/README.md)

Авторская SceneLib 1.0 подготовлена для современных macOS и Ubuntu с отдельным
запускателем OpenCV и Dockerfile. Проверены сборка, начальная карта и её рост
на авторской последовательности; см. [инструкцию](code/legacy/README.md)
и [отчёт](code/legacy/VERIFICATION.md).

Также сохранены две сторонние реализации. Для `github_marcromani_MonoSLAM`
есть отдельные [инструкция](code/UBUNTU.md) и
[отчёт](code/containers/BUILD_VERIFICATION.md), но эта реализация не добавляет
новые 3D-точки в карту. Соответствие всех частей статье и точность на реальных
датасетах требуют отдельной проверки.

Источник текущих файлов указан в [metadata.json](metadata.json). Наличие этой статьи в коллекции Яндекс Диска не проверено.
