/**
 * @file main.cpp
 * @brief Obliczanie przyblizonej wartosci liczby PI metoda calkowania numerycznego z uzyciem wielowatkowosci.
 */

#include <iostream>
#include <vector>
#include <thread>
#include <chrono>
#include <iomanip>
#include <cstdlib>
#include <numeric>

/**
 * @brief Glowna funkcja programu.
 * 
 * @param argc Liczba argumentow wiersza polecen.
 * @param argv Tablica argumentow: argv[1] = liczba podzialow, argv[2] = liczba watkow.
 * @return int Kod wyjscia programu (0 w przypadku powodzenia).
 */
int main(int argc, char* argv[]) {
    if (argc != 3) {
        std::cerr << "Uzycie: " << argv[0] << " <liczba_podzialow> <liczba_watkow>\n";
        return 1;
    }

    const unsigned long long num_steps = std::stoull(argv[1]);
    const unsigned int num_threads = std::stoul(argv[2]);

    if (num_steps == 0 || num_threads == 0) {
        std::cerr << "Blad: Liczba podzialow i watkow musi byc wieksza od zera.\n";
        return 1;
    }

    const double step = 1.0 / static_cast<double>(num_steps);
    std::vector<double> partial_sums(num_threads, 0.0);
    std::vector<std::thread> threads;
    threads.reserve(num_threads);

    // Rozpoczecie pomiaru czasu
    auto start_time = std::chrono::high_resolution_clock::now();

    // Wyrazenie lambda realizujace calkowanie dla przydzielonego zakresu
    auto worker = [step, num_steps, num_threads, &partial_sums](unsigned int thread_id) {
        unsigned long long chunk = num_steps / num_threads;
        unsigned long long start = thread_id * chunk;
        unsigned long long end = (thread_id == num_threads - 1) ? num_steps : start + chunk;

        double local_sum = 0.0;
        for (unsigned long long i = start; i < end; ++i) {
            double x = (static_cast<double>(i) + 0.5) * step;
            local_sum += 4.0 / (1.0 + x * x);
        }
        partial_sums[thread_id] = local_sum;
    };

    // Uruchomienie watkow
    for (unsigned int i = 0; i < num_threads; ++i) {
        threads.emplace_back(worker, i);
    }

    // Oczekiwanie na zakonczenie wszystkich watkow
    for (auto& t : threads) {
        if (t.joinable()) {
            t.join();
        }
    }

    // Sumowanie wynikow czesciowych
    double total_sum = std::accumulate(partial_sums.begin(), partial_sums.end(), 0.0);
    double pi = total_sum * step;

    // Zakonczenie pomiaru czasu
    auto end_time = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double> elapsed = end_time - start_time;

    // Wypisanie wynikow (format latwy do sparsowania przez skrypt Python)
    std::cout << std::fixed << std::setprecision(15);
    std::cout << "PI: " << pi << "\n";
    std::cout << std::setprecision(6);
    std::cout << "Czas [s]: " << elapsed.count() << "\n";

    return 0;
}