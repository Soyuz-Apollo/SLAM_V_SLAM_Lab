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
- [Паспорт импортированных исходников](code/import_report.json)
- [Эксперименты](experiments/README.md)

Импортирован старый официальный код и две сторонние реализации. Локальные исправления сохранены. Для `github_marcromani_MonoSLAM` выполнены локальная сборка, синтетические проверки калибровки/отслеживания и сборка Ubuntu-контейнеров; см. [инструкцию](code/UBUNTU.md) и [отчёт](code/containers/BUILD_VERIFICATION.md). Соответствие всех частей статье, остальные реализации и точность на реальных датасетах требуют отдельной проверки.

Источник текущих файлов указан в [metadata.json](metadata.json). Наличие этой статьи в коллекции Яндекс Диска не проверено.
