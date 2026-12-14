import subprocess
import csv
import re
import time
from pathlib import Path

# Deney parametreleri
ARRAY_SIZE = 100_000_000
THREAD_COUNTS = [1, 2, 4, 8, 16]
REPEATS = 5
EXPECTED_SUM = 338315836746

BASE_DIR = Path(__file__).resolve().parent
RESULTS_DIR = BASE_DIR / "results"
RESULTS_DIR.mkdir(exist_ok=True)

PROGRAMS = {
    "Busy-Wait": BASE_DIR / "Pthreads_1.exe",
    "Condition Variable": BASE_DIR / "Pthreads_2.exe",
}

CSV_PATH = RESULTS_DIR / "benchmark_results.csv"
LOG_PATH = RESULTS_DIR / "benchmark_outputs.txt"

FIELDS = [
    "method",
    "threads",
    "array_size",
    "repeat",
    "elapsed_ms",
    "cpu_ms",
    "cpu_usage",
    "logical_cores",
    "calculated_sum",
    "expected_sum",
    "correct",
]


def extract_value(output, label):
    pattern = re.escape(label) + r"\s*:\s*([0-9]+(?:\.[0-9]+)?)"

    match = re.search(pattern, output)

    if not match:
        raise ValueError(f"Deger bulunamadi: {label}")

    return match.group(1)


def run_test(method, executable, threads, repeat):
    result = subprocess.run(
        [str(executable), str(threads), str(ARRAY_SIZE)],
        capture_output=True,
        text=True,
        timeout=120,
    )

    output = result.stdout

    # Ham terminal ciktisini kaydet
    with LOG_PATH.open("a", encoding="utf-8") as log:
        log.write(f"\n{method} | Thread: {threads} " f"| Tekrar: {repeat}\n")
        log.write(output)
        log.write(result.stderr)
        log.write("\n")

    if result.returncode != 0:
        raise RuntimeError(
            f"Program basarisiz: {method}\n" f"{output}\n{result.stderr}"
        )

    calculated_sum = int(extract_value(output, "Hesaplanan toplam"))

    expected_sum = int(extract_value(output, "Beklenen toplam"))

    correct = calculated_sum == expected_sum == EXPECTED_SUM and "BASARILI" in output

    return {
        "method": method,
        "threads": threads,
        "array_size": ARRAY_SIZE,
        "repeat": repeat,
        "elapsed_ms": float(extract_value(output, "Calisma suresi")),
        "cpu_ms": float(extract_value(output, "CPU zamani")),
        "cpu_usage": float(extract_value(output, "CPU kullanimi")),
        "logical_cores": int(extract_value(output, "Mantiksal cekirdek")),
        "calculated_sum": calculated_sum,
        "expected_sum": expected_sum,
        "correct": correct,
    }


def main():
    for executable in PROGRAMS.values():
        if not executable.is_file():
            raise FileNotFoundError(executable)

    total_tests = len(PROGRAMS) * len(THREAD_COUNTS) * REPEATS

    completed = 0

    LOG_PATH.write_text("", encoding="utf-8")

    print("=" * 60)
    print("PTHREADS BARRIER PERFORMANCE BENCHMARK")
    print(f"Toplam deney: {total_tests}")
    print(f"Dizi boyutu: {ARRAY_SIZE}")
    print("=" * 60)

    with CSV_PATH.open("w", newline="", encoding="utf-8") as csv_file:

        writer = csv.DictWriter(csv_file, fieldnames=FIELDS)

        writer.writeheader()

        for threads in THREAD_COUNTS:
            for repeat in range(1, REPEATS + 1):

                methods = list(PROGRAMS.items())

                # Yontemlerin calisma sirasini degistir
                if repeat % 2 == 0:
                    methods.reverse()

                for method, executable in methods:

                    data = run_test(method, executable, threads, repeat)

                    writer.writerow(data)
                    csv_file.flush()

                    completed += 1

                    print(
                        f"[{completed}/{total_tests}] "
                        f"{method:20} | "
                        f"Thread: {threads:2} | "
                        f"Tekrar: {repeat} | "
                        f"Sure: {data['elapsed_ms']:.4f} ms | "
                        f"CPU: {data['cpu_ms']:.4f} ms | "
                        f"Dogru: {data['correct']}"
                    )

                    if not data["correct"]:
                        raise RuntimeError("Dogruluk testi basarisiz!")

                    time.sleep(1)

    print("\nTum deneyler tamamlandi.")
    print(f"CSV: {CSV_PATH}")
    print(f"LOG: {LOG_PATH}")


if __name__ == "__main__":
    main()
