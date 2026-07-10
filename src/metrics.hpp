#pragma once
#include <vector>
#include <x86intrin.h> 
#include <iostream>
#include <fstream>
#include <numeric>
#include <algorithm>

class LatencyRecorder{
     private:
    std::vector<uint64_t> cycle_deltas;
    public:
    LatencyRecorder(size_t max_events){
        cycle_deltas.reserve(max_events);
    }
    inline uint64_t get_hardware_cycles() const {
        return __rdtsc();
    }
    inline void record_delta(uint64_t start_cycles, uint64_t end_cycles) {
        cycle_deltas.push_back(end_cycles - start_cycles);
    }
    void print_stats(double cpu_ghz) {
        if (cycle_deltas.empty()) return;

        std::sort(cycle_deltas.begin(),cycle_deltas.end());
        auto to_ns = [cpu_ghz](uint64_t cycles) {
            return (cycles / cpu_ghz); 
        };

        size_t count = cycle_deltas.size();
        std::cout << "\n Tick-to-Trade Latency (" << count << " trades) \n";
        std::cout << "Min:      " << to_ns(cycle_deltas[0]) << " ns\n";
        std::cout << "Median:   " << to_ns(cycle_deltas[count / 2]) << " ns\n";
        std::cout << "90th Percentile:   " << to_ns(cycle_deltas[count * 9 / 10]) << " ns\n";
        std::cout << "99th Percentile:   " << to_ns(cycle_deltas[count * 99 / 100]) << " ns\n";
        std::cout << "Max:      " << to_ns(cycle_deltas[count - 1]) << " ns\n";}

};