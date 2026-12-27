# Реконструкция кадра в Unreal Engine 5.6

В Windows-клиенте по умолчанию используется TSR. **F8** перебирает доступные режимы в порядке TSR → NVIDIA DLSS SR → AMD FSR → Intel XeSS SR → TSR. При отсутствии доступных плагинов остаётся TSR. Для проверки используйте Standalone Game или сборку Development под Win64 с DirectX 12 и SM6.

## Как подключить плагины

1. Закройте редактор. Скачайте нужные плагины именно для UE 5.6. Бинарные файлы в проект не включены. Устанавливать все три необязательно.
2. Распакуйте плагины по таблице. Один и тот же плагин устанавливайте в одном месте.
3. Откройте `Posadka35.uproject`, зайдите в **Edit → Plugins**, включите установленные плагины и перезапустите редактор. При сборке из исходников движка пересоберите плагины с той же версией движка.
4. В **Project Settings → Rendering** оставьте метод сглаживания **Temporal Super Resolution** и включите **Temporal Upsampling**. Отключите автоматическую активацию сторонних методов реконструкции и динамическое разрешение на время проверки.

| Плагин | Установка | Что запрашивает игра |
|---|---|---|
| [NVIDIA DLSS Super Resolution/Ray Reconstruction/DLAA](https://developer.nvidia.com/rtx/dlss) 8.9.0 | Из архива UE 5.6 скопируйте папки `Plugins/DLSS` и `Plugins/StreamlineNGXCommon` в `unreal/Plugins/`, сохранив имена папок. Нужна совместимая RTX. | `r.NGX.DLSS.Enable 1`, `r.ScreenPercentage 66.67`. Проверяются `r.NGX.Enable` и `UDLSSLibrary::IsDLSSSupported()`. Оставьте Ray Reconstruction выключенным. Идентификатор проекта берётся из UE. |
| [AMD FSR Upscaling](https://gpuopen.com/learn/ue-fsr/) 4.1.2 | Поместите папку `FSR` из раздела архива для UE 5.6 в `Engine/Plugins/Marketplace/`. Вместо неё поддерживается [FSR 3.1](https://gpuopen.com/learn/ue-fsr3/) для UE 5.6. | `r.FidelityFX.FSR.Enabled 1`, `r.FidelityFX.FSR.QualityMode 1` (Quality). Для старого плагина префикс `r.FidelityFX.FSR3.`. Реализацию выбирает сам плагин. |
| [Intel XeSS](https://github.com/GameTechDev/XeSSUnrealPlugin/releases/tag/v3.2.2) | Распакуйте `XeSS_UE5.6_Plugin_v3.2.2.zip` в `unreal/Plugins/XeSS/`, чтобы там находился `XeSS.uplugin`. | После проверки `r.XeSS.Supported` задаются `r.XeSS.Quality 4` (Ultra Quality), оптимальный `r.ScreenPercentage` и `r.XeSS.Enabled 1`. |

Игра выключает предыдущий внешний метод до включения следующего. Для сравнения запрашивается масштаб около 1,5× по каждой оси. При возврате к TSR восстанавливается исходное значение `r.ScreenPercentage`. Если настройку заблокировала консоль, отмените ручное переопределение и перезапустите игру. F8 не включает генерацию кадров, режимы низкой задержки и реконструкцию лучей.

## Как подтвердить работу на видеокарте

- Надпись «Запрошен» подтверждает приём настроек плагином. Для проверки фактической обработки откройте консоль в Development и выполните `stat GPU` или `ProfileGPU`. Найдите проход DLSS, FSR или XeSS. При возврате к TSR проверьте, что сторонний проход исчез.
- Для DLSS в `Saved/Logs/Posadka35.log` проверьте `LogDLSS: NVIDIA NGX DLSS supported 1`. Для XeSS доступны `stat XeSS` и `Saved/Logs/xess.log`. Поддержка драйвером сама по себе не доказывает обработку кадра.
- Проверьте движение вдоль ограды, поворот камеры и переход в гараж с каждым режимом. При шлейфах проверьте векторы движения колёс и кузова. В режиме Play In Editor редактор может заменять масштаб игры своим значением.
