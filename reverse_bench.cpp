// reverse_bench.cpp
// Times in-place integer array reversal and writes CSV for plotting.

#include <algorithm>
#include <chrono>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <random>
#include <string>
#include <vector>

void reverse_in_place(std::vector<int>& arr) {
    int i = 0, j = static_cast<int>(arr.size()) - 1;
    while (i < j) {
        int tmp = arr[i]; arr[i] = arr[j]; arr[j] = tmp;
        ++i; --j;
    }
}

int main() {
    std::vector<int> sizes = {500, 1500, 2500};
    const int trials = 300;     // increase for smoother averages
    std::mt19937 rng(42);
    std::uniform_int_distribution<int> dist(-1000000000, 1000000000);

    std::ofstream csv("inplace_reverse_runtime_cpp.csv");
    if (!csv) { std::cerr << "Cannot open CSV for writing\n"; return 1; }
    csv << "n,avg_us,stdev_us,min_us,max_us,trials\n";

    for (int n : sizes) {
        std::vector<double> dur_us;
        dur_us.reserve(trials);

        for (int t = 0; t < trials; ++t) {
            std::vector<int> a(n);
            for (int i = 0; i < n; ++i) a[i] = dist(rng);

            auto t0 = std::chrono::high_resolution_clock::now();
            reverse_in_place(a);
            auto t1 = std::chrono::high_resolution_clock::now();

            double us = std::chrono::duration<double, std::micro>(t1 - t0).count();
            dur_us.push_back(us);
        }

        double sum = 0.0; for (double x : dur_us) sum += x;
        double avg = sum / dur_us.size();
        double var = 0.0; for (double x : dur_us) var += (x - avg) * (x - avg);
        var /= dur_us.size();                     // population variance
        double stdev = std::sqrt(var);

        auto [min_it, max_it] = std::minmax_element(dur_us.begin(), dur_us.end());
        csv << n << "," << std::fixed << std::setprecision(6)
            << avg << "," << stdev << "," << *min_it << "," << *max_it << "," << trials << "\n";

        std::cout << "n=" << n << " avg=" << avg/1000.0 << " ms, stdev=" << stdev/1000.0
                  << " ms, min=" << *min_it/1000.0 << " ms, max=" << *max_it/1000.0 << " ms\n";
    }

    std::cout << "Wrote inplace_reverse_runtime_cpp.csv\n";
    return 0;
}
