#pragma once

#include <cstdint>
#include "gap_timing.hpp"
#include "rate_of_change.hpp"
#include "sequence_integrity.hpp"
#include "signal_flatline.hpp"
#include "spike_detection.hpp"

// Included after the common CSV parsing and JSON serialization helpers.
inline int runSeriesMonitor(int argc, char* argv[]) {
    try {
        if (argc < 3) throw std::invalid_argument("--series requires a CSV path");
        double interval = 1.0, rate = 10.0, tolerance = 0.0, flatline = 3.0, loss = 1.0;
        bool fail = true;
        std::set<std::string> seen;
        for (int i = 3; i < argc; ++i) {
            const std::string option = argv[i];
            if (!seen.insert(option).second || i + 1 >= argc)
                throw std::invalid_argument("duplicate or incomplete series option: " + option);
            const std::string value = argv[++i];
            if (option == "--fail-on") {
                if (value != "degraded" && value != "never")
                    throw std::invalid_argument("series --fail-on must be degraded or never");
                fail = value == "degraded";
                continue;
            }
            const double n = parseNumber(value);
            if (!std::isfinite(n) || n < 0 || n > 1e12)
                throw std::invalid_argument("invalid series threshold");
            if (option == "--expected-interval" && n > 0) interval = n;
            else if (option == "--max-rate" && n > 0) rate = n;
            else if (option == "--flatline-tolerance") tolerance = n;
            else if (option == "--flatline-seconds" && n > 0) flatline = n;
            else if (option == "--max-loss-percent" && n <= 100) loss = n;
            else throw std::invalid_argument("invalid series option or threshold: " + option);
        }
        std::ifstream file;
        std::istream* input = &std::cin;
        if (std::string(argv[2]) != "-") {
            file.open(argv[2]);
            if (!file) throw std::invalid_argument("cannot open series CSV");
            input = &file;
        }
        struct Samples {
            std::vector<double> timestamps, values;
            std::vector<std::uint64_t> sequences;
        };
        std::map<std::string, Samples> channels;
        std::string line;
        auto next = [&]() {
            if (!readBoundedLine(*input, line, 65536)) return false;
            if (!line.empty() && line.back() == '\r') line.pop_back();
            return true;
        };
        if (!next() || line != "channel,timestamp_seconds,sequence,value")
            throw std::invalid_argument("invalid series CSV header");
        std::size_t rows = 0;
        while (next()) {
            if (++rows > 100000) throw std::length_error("series row limit exceeded");
            const auto cells = parseCsvRow(line);
            if (cells.size() != 4 || cells[0].empty() || cells[0].size() > 256 ||
                containsControlCharacter(cells[0]) || !isValidUtf8(cells[0]))
                throw std::invalid_argument("invalid series row at line " + std::to_string(rows + 1));
            const double timestamp = parseNumber(cells[1]), value = parseNumber(cells[3]);
            if (!std::isfinite(timestamp) || timestamp < 0 || timestamp > 1e12 ||
                !std::isfinite(value) || std::fabs(value) > 1e12)
                throw std::invalid_argument("series timestamp or value out of range");
            if (cells[2].empty() || cells[2].size() > 13 ||
                !std::all_of(cells[2].begin(), cells[2].end(),
                    [](char c) { return c >= '0' && c <= '9'; }))
                throw std::invalid_argument("invalid series sequence");
            const auto sequence = std::stoull(cells[2]);
            if (sequence > 1000000000000ULL) throw std::invalid_argument("sequence out of range");
            if (channels.find(cells[0]) == channels.end() && channels.size() >= 10000)
                throw std::length_error("series channel limit exceeded");
            auto& samples = channels[cells[0]];
            if (!samples.timestamps.empty() &&
                (timestamp <= samples.timestamps.back() || sequence <= samples.sequences.back()))
                throw std::invalid_argument("timestamps and sequences must increase within each channel");
            samples.timestamps.push_back(timestamp);
            samples.sequences.push_back(sequence);
            samples.values.push_back(value);
        }
        if (input->bad()) throw std::runtime_error("series read failed");
        if (channels.empty()) throw std::invalid_argument("series CSV contains no samples");
        std::ostringstream report;
        report << std::boolalpha << std::setprecision(12)
            << "{\"schema_version\":\"1\",\"mode\":\"series\",\"channels\":[";
        std::size_t degraded = 0;
        bool first = true;
        for (const auto& entry : channels) {
            const auto& c = entry.second;
            if (c.values.size() < 3) throw std::invalid_argument("each series channel requires three samples");
            const auto gaps = analyze_gap_timing(c.timestamps, interval);
            const auto seq = analyze_sequence_integrity(c.sequences, loss);
            const auto frozen = analyze_flatline(c.values, c.timestamps, tolerance, flatline);
            const auto spikes = analyze_spikes(c.values);
            std::size_t rapid = 0;
            double max_rate = 0.0;
            for (std::size_t i = 1; i < c.values.size(); ++i) {
                const auto change = telemetry::analyze_rate_of_change(c.values[i-1], c.values[i],
                    c.timestamps[i] - c.timestamps[i-1], rate);
                max_rate = std::max(max_rate, change.absolute_per_second);
                if (change.rapid_change) ++rapid;
            }
            const bool warning = gaps.degraded || seq.degraded || frozen.degraded || spikes.degraded || rapid > 0;
            if (warning) ++degraded;
            if (!first) report << ',';
            first = false;
            report << "{\"channel\":\"" << jsonEscape(entry.first)
                << "\",\"samples\":" << c.values.size()
                << ",\"degraded\":" << warning
                << ",\"gap_count\":" << gaps.gap_count
                << ",\"maximum_interval_seconds\":" << gaps.maximum_interval_seconds
                << ",\"gap_degraded\":" << gaps.degraded
                << ",\"missing_packets\":" << seq.missing_packets
                << ",\"loss_percent\":" << seq.loss_percent
                << ",\"loss_degraded\":" << seq.degraded
                << ",\"longest_flatline_seconds\":" << frozen.longest_duration_seconds
                << ",\"flatline_degraded\":" << frozen.degraded
                << ",\"spike_count\":" << spikes.spike_count
                << ",\"spike_degraded\":" << spikes.degraded
                << ",\"rapid_changes\":" << rapid
                << ",\"maximum_absolute_rate\":" << max_rate << '}';
        }
        report << "],\"total_samples\":" << rows
            << ",\"degraded_channels\":" << degraded << ",\"status\":\""
            << (degraded ? "DEGRADED" : "NOMINAL") << "\"}\n";
        std::cout << report.str();
        return fail && degraded ? 1 : 0;
    } catch (const std::exception& error) {
        std::cerr << "Series validation failed: " << error.what() << '\n';
        return 3;
    }
}
