"""Plot measured drawing time and print per-frequency summary statistics."""

import argparse
import csv
from collections import defaultdict
from pathlib import Path
from statistics import mean


TEST_LABELS = {
    "full": "Весь экран",
    "block": "Блок 100×100 одним окном",
    "separate_pixels": "Блок 100×100 по пикселю",
    "horizontal": "Горизонталь",
    "vertical": "Вертикаль",
    "diagonal": "Диагональ",
    "text": "Строка",
    "pixel_100": "Пиксель",
    "pixel_1000": "Пиксель",
}


def read_measurements(path):
    groups = defaultdict(list)
    with path.open(encoding="utf-8-sig", newline="") as handle:
        for line, row in enumerate(csv.DictReader(handle), start=2):
            if "example_only" in (row.get("notes") or ""):
                continue
            try:
                frequency = int(row["spi_hz"])
                repeat = int(row["repeat"])
                elapsed = float(row["elapsed_us"])
                test = row["test"].strip()
                if not test or frequency < 1 or repeat < 1 or not 0 < elapsed < float("inf"):
                    raise ValueError("invalid measurement")
            except (ValueError, TypeError, KeyError, AttributeError) as error:
                raise ValueError(f"{path}:{line}: некорректная строка измерений") from error
            groups[test, repeat, frequency].append(elapsed / repeat)
    return groups


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("csv", type=Path)
    parser.add_argument("figure", type=Path)
    parser.add_argument("--tests", nargs="+", choices=TEST_LABELS, help="Сценарии для графика")
    args = parser.parse_args()
    try:
        groups = read_measurements(args.csv)
    except (ValueError, OSError) as error:
        parser.exit(1, f"{error}\n")
    if args.tests:
        groups = {key: values for key, values in groups.items() if key[0] in args.tests}
    if not groups:
        parser.exit(1, "CSV не содержит реальных измерений.\n")

    import matplotlib

    matplotlib.use("Agg")
    matplotlib.rcParams["svg.fonttype"] = "none"
    from matplotlib import pyplot as plt

    series = defaultdict(list)
    print("test,repeat,spi_hz,samples,min_us,mean_us,max_us")
    for (test, repeat, frequency), values in sorted(groups.items()):
        average, low, high = mean(values), min(values), max(values)
        series[test, repeat].append((frequency / 1e6, average / 1e3,
                                     (average - low) / 1e3, (high - average) / 1e3))
        print(f"{test},{repeat},{frequency},{len(values)},{low:.3f},{average:.3f},{high:.3f}")

    figure, axis = plt.subplots(figsize=(9, 5), layout="constrained")
    for (test, repeat), points in series.items():
        frequency, average, low_error, high_error = zip(*points)
        label = TEST_LABELS.get(test, test)
        if repeat != 1:
            label = f"{label} ({repeat} повторов)"
        style = {}
        if test in ("vertical", "pixel_1000"):
            style = {"linestyle": "--", "markerfacecolor": "none", "markersize": 8}
        axis.errorbar(frequency, average, yerr=[low_error, high_error],
                      marker="o", capsize=3, label=label, **style)
    frequencies = sorted({key[2] / 1e6 for key in groups})
    axis.set_xticks(frequencies, [f"{hz:g}".replace(".", ",") for hz in frequencies])
    axis.set_xlabel("Номинальная частота SPI, МГц")
    axis.set_ylabel("Время одной операции, мс")
    axis.set_yscale("log")
    axis.grid(True, axis="y", which="major", alpha=0.3)
    axis.legend(loc="upper left", bbox_to_anchor=(1.01, 1), borderaxespad=0)
    figure.savefig(args.figure)


if __name__ == "__main__":
    main()
