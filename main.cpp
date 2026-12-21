#include <iostream>
#include <vector>
#include <thread>
#include <chrono>
#include <iomanip>
#include <numeric>
#include <stdexcept>
#include <new>
#include <algorithm>

// 1) Struktura z alignment eliminująca false sharing
struct alignas(std::hardware_destructive_interference_size) PaddedSum {
    double value = 0.0;
};

int main(int argc, char* argv[]) {
    if (argc != 3) {
        std::cerr << "Uzycie: " << argv[0] << " <liczba_podzialow> <liczba_watkow>\n";
        return 1;
    }

    unsigned long long num_steps;
    unsigned int num_threads;
    try {
        size_t pos = 0;
        num_steps = std::stoull(argv[1], &pos);
        if (pos != std::string(argv[1]).size()) throw std::invalid_argument("num_steps");
        pos = 0;
        num_threads = std::stoul(argv[2], &pos);
        if (pos != std::string(argv[2]).size()) throw std::invalid_argument("num_threads");
    } catch (const std::exception& e) {
        std::cerr << "Blad: argumenty musza byc liczbami calkowitymi.\n";
        return 1;
    }

    if (num_steps == 0 || num_threads == 0) {
        std::cerr << "Blad: liczba podzialow i watkow musi byc > 0.\n";
        return 1;
    }

    // 2) Umiarkowane ograniczenie liczby watkow
    const unsigned int hw = std::max(1u, std::thread::hardware_concurrency());
    if (num_threads > 4 * hw) {
        std::cerr << "Blad: liczba watkow przekracza sensowny limit (" << 4 * hw << ").\n";
        return 1;
    }

    const double step = 1.0 / static_cast<double>(num_steps);
    std::vector<PaddedSum> partial(num_threads);   // 3) brak false sharing
    std::vector<std::thread> threads;
    threads.reserve(num_threads);

    auto start_time = std::chrono::high_resolution_clock::now();

    auto worker = [step, num_steps, num_threads, &partial](unsigned int tid) {
        const unsigned long long chunk = num_steps / num_threads;
        const unsigned long long begin = tid * chunk;
        const unsigned long long end   = (tid == num_threads - 1) ? num_steps : begin + chunk;
        double local = 0.0;
        for (unsigned long long i = begin; i < end; ++i) {
            const double x = (static_cast<double>(i) + 0.5) * step;
            local += 4.0 / (1.0 + x * x);
        }
        partial[tid].value = local;   // jeden zapis na koniec = brak false sharing w petli
    };

    try {
        for (unsigned int i = 0; i < num_threads; ++i)
            threads.emplace_back(worker, i);
    } catch (const std::system_error& e) {
        // 4) join juz uruchomionych watkow przed propagacja bledu
        for (auto& t : threads) if (t.joinable()) t.join();
        std::cerr << "Blad: nie mozna utworzyc watku: " << e.what() << "\n";
        return 1;
    }

    for (auto& t : threads) if (t.joinable()) t.join();

    double total = 0.0;
    for (const auto& p : partial) total += p.value;
    const double pi = total * step;

    auto end_time = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double> elapsed = end_time - start_time;

    std::cout << std::fixed << std::setprecision(15) << "PI: " << pi << "\n";
    std::cout << std::setprecision(6) << "Czas [s]: " << elapsed.count() << "\n";
    return 0;
}