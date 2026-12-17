# Модуль отображения информации на TFT

Готовый отчёт — TFT.pdf. Страницы 1–20 содержат основную часть, 21–27 — приложения А–Д. Для пересборки нужны Typst, Times New Roman, Arial и Consolas. Выполните в каталоге report команду `typst compile main.typ TFT.pdf`. Сетевые пакеты не требуются.

Для обновления листингов из проекта используйте `python listings.py`. Новые векторные схемы строятся командой `python draw.py`. Для рисунков compare, reset, spi и flow также приложены исходники draw.io. Рисунки reset, timing, pixel и dma теперь строятся из данных VCD командой `python timing.py`. Старые исходники reset и spi в draw.io сохранены для справки. Методика приведена в [traces/README.md](traces/README.md). При изменении схемы повторите сборку отчёта. Названия источников, адреса и даты обращения хранятся в references.bib.

В [основном README](../README.md) собраны четыре веб-проекта Wokwi и две видеозаписи работы на плате. В архив для СДО входят PDF и каталог firmware с исходниками двух прошивок. Для сборки откройте firmware и используйте пресеты Demo и Monitor.

## Воспроизведение опыта

В папке experiment находятся копии исходников графического уровня и драйвера с заголовками, тестовая реализация транспорта и результаты. Для проверки в PowerShell с GCC выполните из этой папки

```powershell
gcc -std=c11 -Wall -Wextra test.c st7789.c tft_graphics.c -o test.exe
if ($LASTEXITCODE -ne 0) { throw "Ошибка сборки" }
$rows = .\test.exe
if ($LASTEXITCODE -ne 0) { throw "Ошибка проверки" }
Compare-Object (Get-Content results.csv) $rows -SyncWindow 0
```

При совпадении вывода с results.csv команда сравнения ничего не печатает. Пары separate и merged идут для промежутков от 0 до 6 столбцов по возрастанию. График в plot.typ строится из CSV. Время ideal_ms рассчитано для 15 МГц. Электрические измерения в опыт не входят.

Для рисунка 15 соберите и запустите capture.c из docs/animation по инструкции в этой папке. Затем из каталога report выполните `python screens.py ../docs/animation`. Векторный рисунок содержит русские подписи поверх кадров Demo 34 и 39 и Monitor 13 при нумерации с нуля. Данные Monitor тестовые.
