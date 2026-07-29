#include "testing/stress_cpu.hpp"

#include <thread>
#include <vector>
#include <atomic>
#include <chrono>
#include <cmath>

namespace laptopdiag::testing {

namespace {

bool IsPrime(int n) {
    if (n < 2) return false;
    if (n == 2) return true;
    if (n % 2 == 0) return false;
    for (int i = 3; i * i <= n; i += 2) {
        if (n % i == 0) return false;
    }
    return true;
}

void PrimeWorker(std::atomic<bool>& running, std::atomic<uint64_t>& primesFound) {
    int candidate = 2;
    while (running.load()) {
        if (IsPrime(candidate)) {
            primesFound.fetch_add(1);
        }
        ++candidate;
    }
}

} // namespace

bool RunCpuStressTest(int durationSeconds) {
    std::atomic<bool> running{true};
    std::atomic<uint64_t> primesFound{0};

    unsigned int threadCount = std::thread::hardware_concurrency();
    if (threadCount == 0) threadCount = 4;

    std::vector<std::thread> threads;
    threads.reserve(threadCount);
    for (unsigned int i = 0; i < threadCount; ++i) {
        threads.emplace_back(PrimeWorker, std::ref(running), std::ref(primesFound));
    }

    auto start = std::chrono::steady_clock::now();
    std::this_thread::sleep_for(std::chrono::seconds(durationSeconds));
    running.store(false);

    for (auto& t : threads) {
        if (t.joinable()) t.join();
    }

    auto elapsed = std::chrono::steady_clock::now() - start;
    double seconds = std::chrono::duration<double>(elapsed).count();

    return primesFound.load() > 100 && seconds >= durationSeconds * 0.9;
}

} // namespace laptopdiag::testing
