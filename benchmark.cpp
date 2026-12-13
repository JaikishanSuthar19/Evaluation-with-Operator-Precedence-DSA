#include "evaluator.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <new>
#include <random>
#include <sstream>
#include <string>
#include <vector>

// ==============================================================================
// Lightweight Heap Allocation Tracker (for Peak Memory Measurement)
// ==============================================================================

namespace {

bool g_tracking = false;
std::size_t g_current_bytes = 0;
std::size_t g_peak_bytes = 0;
constexpr std::size_t kHeaderSize = 16; // 16-byte aligned header on 64-bit platforms

} // namespace

void* operator new(std::size_t size) {
    void* raw = std::malloc(size + kHeaderSize);
    if (!raw) {
        throw std::bad_alloc();
    }
    *static_cast<std::size_t*>(raw) = size;
    if (g_tracking) {
        g_current_bytes += size;
        if (g_current_bytes > g_peak_bytes) {
            g_peak_bytes = g_current_bytes;
        }
    }
    return static_cast<char*>(raw) + kHeaderSize;
}

void operator delete(void* ptr) noexcept {
    if (!ptr) return;
    void* raw = static_cast<char*>(ptr) - kHeaderSize;
    std::size_t size = *static_cast<std::size_t*>(raw);
    if (g_tracking) {
        g_current_bytes = (g_current_bytes >= size) ? (g_current_bytes - size) : 0;
    }
    std::free(raw);
}

void operator delete(void* ptr, std::size_t) noexcept {
    ::operator delete(ptr);
}

// ==============================================================================
// Benchmark Helpers
// ==============================================================================

struct BenchmarkRow {
    std::string size_label;
    int target_tokens;
    std::size_t actual_tokens;
    std::size_t operation_count;
    int runs;
    double rd_avg_time_ms;
    double sy_avg_time_ms;
    double rd_peak_mem_kb;
    double sy_peak_mem_kb;
    bool results_match;
    std::string rd_status;
    std::string sy_status;
};

static std::string generate_expression(int target_tokens, unsigned int seed) {
    std::mt19937 rng(seed);
    std::uniform_int_distribution<int> num_dist(1, 20);
    std::uniform_int_distribution<int> op_dist(0, 3);
    std::uniform_real_distribution<double> prob_dist(0.0, 1.0);
    const char ops[4] = {'+', '-', '*', '/'};

    std::vector<std::string> parts;
    int token_count = 0;

    while (token_count < target_tokens) {
        if (token_count + 5 <= target_tokens && prob_dist(rng) < 0.25) {
            int a = std::uniform_int_distribution<int>(2, 20)(rng);
            int b = std::uniform_int_distribution<int>(1, a - 1)(rng);
            char inner_op = (prob_dist(rng) < 0.5) ? '+' : '-';
            parts.push_back("(" + std::to_string(a) + " " + inner_op + " " + std::to_string(b) + ")");
            token_count += 5;
        } else {
            parts.push_back(std::to_string(num_dist(rng)));
            token_count += 1;
        }

        if (token_count < target_tokens) {
            parts.emplace_back(1, ops[op_dist(rng)]);
            token_count += 1;
        }
    }

    if (!parts.empty()) {
        const std::string& last = parts.back();
        if (last == "+" || last == "-" || last == "*" || last == "/") {
            parts.push_back(std::to_string(num_dist(rng)));
        }
    }

    std::ostringstream oss;
    for (std::size_t i = 0; i < parts.size(); ++i) {
        if (i > 0) oss << ' ';
        oss << parts[i];
    }
    return oss.str();
}

static std::size_t count_operations(const std::vector<std::string>& tokens) {
    std::size_t ops = 0;
    for (const auto& tok : tokens) {
        if (tok == "+" || tok == "-" || tok == "*" || tok == "/") {
            ++ops;
        }
    }
    return ops;
}

template <typename Func>
static void benchmark_algorithm(Func fn,
                                const std::string& expr,
                                int runs,
                                double& avg_time_ms,
                                double& peak_mem_kb,
                                double& last_result,
                                std::string& status) {
    avg_time_ms = 0.0;
    peak_mem_kb = 0.0;
    last_result = 0.0;
    status = "OK";

    try {
        // 1. Measure peak heap memory on a dedicated traced run
        g_current_bytes = 0;
        g_peak_bytes = 0;
        g_tracking = true;
        last_result = fn(expr);
        g_tracking = false;
        peak_mem_kb = static_cast<double>(g_peak_bytes) / 1024.0;

        // 2. Measure average execution time over `runs` iterations
        double total_ms = 0.0;
        for (int i = 0; i < runs; ++i) {
            auto start = std::chrono::steady_clock::now();
            last_result = fn(expr);
            auto end = std::chrono::steady_clock::now();
            std::chrono::duration<double, std::milli> elapsed = end - start;
            total_ms += elapsed.count();
        }
        avg_time_ms = total_ms / static_cast<double>(runs);
    } catch (const std::exception& err) {
        g_tracking = false;
        status = err.what();
    }
}

static void save_csv(const std::vector<BenchmarkRow>& rows, const std::string& filename) {
    std::ofstream out(filename);
    out << "SizeLabel,TargetTokens,ActualTokens,OperationCount,Runs,"
           "RD_AvgTime_ms,SY_AvgTime_ms,RD_PeakMem_KB,SY_PeakMem_KB,"
           "ResultsMatch,RD_Status,SY_Status\n";
    for (const auto& r : rows) {
        out << r.size_label << ","
            << r.target_tokens << ","
            << r.actual_tokens << ","
            << r.operation_count << ","
            << r.runs << ","
            << std::fixed << std::setprecision(4) << r.rd_avg_time_ms << ","
            << std::fixed << std::setprecision(4) << r.sy_avg_time_ms << ","
            << std::fixed << std::setprecision(2) << r.rd_peak_mem_kb << ","
            << std::fixed << std::setprecision(2) << r.sy_peak_mem_kb << ","
            << (r.results_match ? "True" : "False") << ","
            << r.rd_status << ","
            << r.sy_status << "\n";
    }
}

static void write_svg_chart(const std::vector<BenchmarkRow>& rows,
                            bool is_memory,
                            const std::string& title,
                            const std::string& ylabel,
                            const std::string& filename) {
    const int width = 820;
    const int height = 460;
    const int margin_left = 85;
    const int margin_right = 30;
    const int margin_top = 60;
    const int margin_bottom = 80;
    const int plot_w = width - margin_left - margin_right;
    const int plot_h = height - margin_top - margin_bottom;

    double max_val = 0.0;
    for (const auto& r : rows) {
        double v1 = is_memory ? r.rd_peak_mem_kb : r.rd_avg_time_ms;
        double v2 = is_memory ? r.sy_peak_mem_kb : r.sy_avg_time_ms;
        max_val = std::max(max_val, std::max(v1, v2));
    }
    if (max_val <= 0.0) max_val = 1.0;
    max_val *= 1.18;

    std::ofstream svg(filename);
    svg << "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"" << width << "\" height=\"" << height
        << "\" viewBox=\"0 0 " << width << " " << height << "\" style=\"background:#ffffff;font-family:Arial,sans-serif;\">\n";

    // Title
    svg << "  <text x=\"" << (width / 2) << "\" y=\"34\" text-anchor=\"middle\" font-size=\"18\" font-weight=\"bold\" fill=\"#1a202c\">"
        << title << "</text>\n";

    // Legend
    svg << "  <rect x=\"" << (margin_left + 12) << "\" y=\"" << (margin_top + 6) << "\" width=\"16\" height=\"12\" fill=\"#2b6cb0\"/>\n";
    svg << "  <text x=\"" << (margin_left + 34) << "\" y=\"" << (margin_top + 16) << "\" font-size=\"12\" fill=\"#2d3748\">Recursive Descent</text>\n";
    svg << "  <rect x=\"" << (margin_left + 12) << "\" y=\"" << (margin_top + 26) << "\" width=\"16\" height=\"12\" fill=\"#dd6b20\"/>\n";
    svg << "  <text x=\"" << (margin_left + 34) << "\" y=\"" << (margin_top + 36) << "\" font-size=\"12\" fill=\"#2d3748\">Shunting-Yard</text>\n";

    // Horizontal grid lines & Y-axis ticks
    const int ticks = 5;
    for (int i = 0; i <= ticks; ++i) {
        double frac = static_cast<double>(i) / ticks;
        int y = margin_top + plot_h - static_cast<int>(frac * plot_h);
        double val = frac * max_val;

        svg << "  <line x1=\"" << margin_left << "\" y1=\"" << y << "\" x2=\"" << (margin_left + plot_w)
            << "\" y2=\"" << y << "\" stroke=\"#e2e8f0\" stroke-dasharray=\"4,4\"/>\n";

        std::ostringstream lbl;
        lbl << std::fixed << std::setprecision(is_memory ? 1 : 3) << val;
        svg << "  <text x=\"" << (margin_left - 10) << "\" y=\"" << (y + 4)
            << "\" text-anchor=\"end\" font-size=\"11\" fill=\"#4a5568\">" << lbl.str() << "</text>\n";
    }

    // Axes
    svg << "  <line x1=\"" << margin_left << "\" y1=\"" << margin_top << "\" x2=\"" << margin_left
        << "\" y2=\"" << (margin_top + plot_h) << "\" stroke=\"#2d3748\" stroke-width=\"1.5\"/>\n";
    svg << "  <line x1=\"" << margin_left << "\" y1=\"" << (margin_top + plot_h) << "\" x2=\"" << (margin_left + plot_w)
        << "\" y2=\"" << (margin_top + plot_h) << "\" stroke=\"#2d3748\" stroke-width=\"1.5\"/>\n";

    // Axis Labels
    svg << "  <text x=\"" << (margin_left + plot_w / 2) << "\" y=\"" << (height - 16)
        << "\" text-anchor=\"middle\" font-size=\"13\" font-weight=\"bold\" fill=\"#2d3748\">Input Size (Token Count)</text>\n";
    svg << "  <text x=\"22\" y=\"" << (margin_top + plot_h / 2)
        << "\" text-anchor=\"middle\" font-size=\"13\" font-weight=\"bold\" fill=\"#2d3748\" transform=\"rotate(-90 22 "
        << (margin_top + plot_h / 2) << ")\">" << ylabel << "</text>\n";

    // Bars
    const int n = static_cast<int>(rows.size());
    const double group_w = static_cast<double>(plot_w) / n;
    const double bar_w = group_w * 0.28;

    for (int i = 0; i < n; ++i) {
        const auto& r = rows[i];
        double v1 = is_memory ? r.rd_peak_mem_kb : r.rd_avg_time_ms;
        double v2 = is_memory ? r.sy_peak_mem_kb : r.sy_avg_time_ms;

        double center_x = margin_left + (i + 0.5) * group_w;
        int h1 = static_cast<int>((v1 / max_val) * plot_h);
        int h2 = static_cast<int>((v2 / max_val) * plot_h);
        int x1 = static_cast<int>(center_x - bar_w - 3);
        int x2 = static_cast<int>(center_x + 3);
        int y1 = margin_top + plot_h - h1;
        int y2 = margin_top + plot_h - h2;

        svg << "  <rect x=\"" << x1 << "\" y=\"" << y1 << "\" width=\"" << static_cast<int>(bar_w)
            << "\" height=\"" << h1 << "\" fill=\"#2b6cb0\"/>\n";
        svg << "  <rect x=\"" << x2 << "\" y=\"" << y2 << "\" width=\"" << static_cast<int>(bar_w)
            << "\" height=\"" << h2 << "\" fill=\"#dd6b20\"/>\n";

        std::ostringstream l1, l2;
        l1 << std::fixed << std::setprecision(is_memory ? 2 : 4) << v1;
        l2 << std::fixed << std::setprecision(is_memory ? 2 : 4) << v2;

        svg << "  <text x=\"" << (x1 + static_cast<int>(bar_w / 2)) << "\" y=\"" << (y1 - 5)
            << "\" text-anchor=\"middle\" font-size=\"10\" fill=\"#1a202c\">" << l1.str() << "</text>\n";
        svg << "  <text x=\"" << (x2 + static_cast<int>(bar_w / 2)) << "\" y=\"" << (y2 - 5)
            << "\" text-anchor=\"middle\" font-size=\"10\" fill=\"#1a202c\">" << l2.str() << "</text>\n";

        // X tick labels
        svg << "  <text x=\"" << static_cast<int>(center_x) << "\" y=\"" << (margin_top + plot_h + 20)
            << "\" text-anchor=\"middle\" font-size=\"12\" font-weight=\"bold\" fill=\"#2d3748\">"
            << r.size_label << "</text>\n";
        svg << "  <text x=\"" << static_cast<int>(center_x) << "\" y=\"" << (margin_top + plot_h + 36)
            << "\" text-anchor=\"middle\" font-size=\"11\" fill=\"#4a5568\">("
            << r.actual_tokens << " tok)</text>\n";
    }

    svg << "</svg>\n";
}

int main() {
    struct Config {
        std::string label;
        int target_tokens;
        int runs;
    };

    const std::vector<Config> configs = {
        {"Small", 10, 50},
        {"Medium", 100, 30},
        {"Large", 1000, 20},
        {"Stress", 5000, 10},
    };

    std::vector<BenchmarkRow> rows;
    std::cout << std::string(96, '=') << "\n";
    std::cout << "CASE STUDY 194 - C++ BENCHMARK RESULTS (Recursive Descent vs. Shunting-Yard)\n";
    std::cout << std::string(96, '=') << "\n";

    for (const auto& cfg : configs) {
        std::string expr = generate_expression(cfg.target_tokens, static_cast<unsigned int>(42 + cfg.target_tokens));
        std::vector<std::string> tokens = tokenize(expr);
        std::size_t actual_tokens = tokens.size();
        std::size_t op_count = count_operations(tokens);

        double rd_time = 0.0, rd_mem = 0.0, rd_val = 0.0;
        double sy_time = 0.0, sy_mem = 0.0, sy_val = 0.0;
        std::string rd_status, sy_status;

        benchmark_algorithm(evaluate_recursive_descent, expr, cfg.runs, rd_time, rd_mem, rd_val, rd_status);
        benchmark_algorithm(evaluate_shunting_yard, expr, cfg.runs, sy_time, sy_mem, sy_val, sy_status);

        bool match = (rd_status == "OK" && sy_status == "OK" &&
                      std::abs(rd_val - sy_val) <= 1e-9 * std::max(1.0, std::abs(rd_val)));

        BenchmarkRow row{
            cfg.label, cfg.target_tokens, actual_tokens, op_count, cfg.runs,
            rd_time, sy_time, rd_mem, sy_mem, match, rd_status, sy_status
        };
        rows.push_back(row);

        std::cout << std::left << std::setw(7) << cfg.label
                  << " | Tokens: " << std::setw(5) << actual_tokens
                  << " | Ops: " << std::setw(5) << op_count
                  << " | RD: " << std::fixed << std::setprecision(4) << rd_time << " ms / "
                  << std::setprecision(2) << rd_mem << " KB"
                  << " | SY: " << std::setprecision(4) << sy_time << " ms / "
                  << std::setprecision(2) << sy_mem << " KB"
                  << " | Match: " << (match ? "True" : "False") << "\n";
    }

    save_csv(rows, "benchmark_results.csv");
    write_svg_chart(rows, false,
                    "Runtime Comparison: Recursive Descent vs. Shunting-Yard (C++17)",
                    "Average Execution Time (ms)",
                    "runtime_comparison.svg");
    write_svg_chart(rows, true,
                    "Peak Heap Memory Comparison: Recursive Descent vs. Shunting-Yard (C++17)",
                    "Peak Heap Memory (KB)",
                    "memory_comparison.svg");

    std::cout << std::string(96, '-') << "\n";
    std::cout << "Generated: benchmark_results.csv, runtime_comparison.svg, memory_comparison.svg\n";
    std::cout << std::string(96, '=') << "\n";

    return 0;
}
