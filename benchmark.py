## @file benchmark_pi.py
#  @brief Skrypt do uruchamiania testów wydajnościowych programu obliczającego liczbę Pi.
#
#  Skrypt automatycznie uruchamia plik wykonywalny C++ dla różnych liczb podziałów
#  całkowania oraz różnej liczby wątków. Zapisuje zmierzone czasy wykonania i obliczone
#  wartości Pi do pliku CSV, a następnie generuje wykres zależności czasu od liczby wątków.

import subprocess
import re
import csv
import matplotlib.pyplot as plt

## @var EXECUTABLE
#  @brief Ścieżka do pliku wykonywalnego obliczającego liczbę Pi.
EXECUTABLE = r".\calc_pi.exe"  # Na Windows zmien na "calc_pi.exe"

## @var DIVISIONS
#  @brief Lista badanych liczb podziałów (przedziałów całkowania).
DIVISIONS = [100_000_000, 1_000_000_000, 3_000_000_000]

## @var THREADS
#  @brief Lista testowanych liczb wątków (od 1 do 50).
THREADS = list(range(1, 51))

## @var results
#  @brief Słownik przechowujący zmierzone czasy wykonania dla każdej liczby podziałów.
#  Kluczem jest liczba podziałów (int), a wartością lista czasów w sekundach (list[float | None]).
results = {}

with open("wyniki.csv", "w", newline="") as csvfile:
    writer = csv.writer(csvfile)
    writer.writerow(["Podzialy", "Watki", "Czas_s", "PI"])

    for n in DIVISIONS:
        times = []
        print(f"Testowanie dla N = {n:,}...")
        for t in THREADS:
            proc = subprocess.run(
                [EXECUTABLE, str(n), str(t)],
                capture_output=True,
                text=True
            )
            output = proc.stdout
            time_match = re.search(r"Czas \[s\]:\s*([0-9.]+)", output)
            pi_match = re.search(r"PI:\s*([0-9.]+)", output)

            if time_match and pi_match:
                elapsed = float(time_match.group(1))
                pi_val = pi_match.group(1)
                times.append(elapsed)
                writer.writerow([n, t, elapsed, pi_val])
                print(f"  Watki: {t:2d} | Czas: {elapsed:.6f} s | PI: {pi_val}")
            else:
                print(f"  Blad dla N={n}, watki={t}: {proc.stderr}")
                times.append(None)

        results[n] = times

# Rysowanie wykresu zależności czasu obliczeń od liczby wątków
plt.figure(figsize=(10, 6))
for n, times in results.items():
    label = f"N = {n:,}".replace(",", " ")
    plt.plot(THREADS, times, marker="o", markersize=3, label=label)

plt.title("Czas obliczania liczby PI w zaleznosci od liczby watkow")
plt.xlabel("Liczba watkow")
plt.ylabel("Czas obliczen [s]")
plt.xticks(range(0, 51, 5))
plt.grid(True, linestyle="--", alpha=0.6)
plt.legend()
plt.tight_layout()
plt.savefig("wykres_pi.png", dpi=300)
plt.show()