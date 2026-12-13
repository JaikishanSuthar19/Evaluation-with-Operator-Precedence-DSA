#include "evaluator.hpp"

#include <cmath>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

struct ValidTestCase {
    std::string category;
    std::string expression;
    double expected;
};

enum class ErrorType {
    Tokenization,
    Parsing,
    Arithmetic
};

struct InvalidTestCase {
    std::string category;
    std::string expression;
    ErrorType expected_error;
};

static std::string error_name(ErrorType err) {
    switch (err) {
        case ErrorType::Tokenization: return "TokenizationError";
        case ErrorType::Parsing:      return "ParsingError";
        case ErrorType::Arithmetic:   return "ArithmeticEvalError";
    }
    return "UnknownError";
}

template <typename Func>
static std::string run_and_capture(Func fn, const std::string& expr, bool& is_error, ErrorType& err_type) {
    is_error = false;
    try {
        double val = fn(expr);
        return format_number(val);
    } catch (const TokenizationError&) {
        is_error = true;
        err_type = ErrorType::Tokenization;
        return "TokenizationError";
    } catch (const ParsingError&) {
        is_error = true;
        err_type = ErrorType::Parsing;
        return "ParsingError";
    } catch (const ArithmeticEvalError&) {
        is_error = true;
        err_type = ErrorType::Arithmetic;
        return "ArithmeticEvalError";
    } catch (...) {
        is_error = true;
        return "UnexpectedError";
    }
}

static std::string truncate_str(const std::string& s, std::size_t max_len) {
    if (s.size() <= max_len) return s;
    return s.substr(0, max_len - 3) + "...";
}

int main() {
    const std::vector<ValidTestCase> valid_cases = {
        // A. Normal Cases
        {"Normal - Addition", "12 + 8", 20.0},
        {"Normal - Subtraction", "25 - 9", 16.0},
        {"Normal - Multiplication", "6 * 7", 42.0},
        {"Normal - Division", "45 / 9", 5.0},
        {"Normal - Mixed Precedence", "10 + 5 * 2", 20.0},
        {"Normal - Left Associativity (-)", "10 - 3 - 2", 5.0},
        {"Normal - Left Associativity (/, *)", "20 / 5 * 2", 8.0},

        // B. Boundary Cases
        {"Boundary - Single Number", "42", 42.0},
        {"Boundary - Zero", "0", 0.0},
        {"Boundary - Unary Minus * Binary", "-5 * 2", -10.0},
        {"Boundary - Binary + Unary Minus", "5 + -2", 3.0},
        {"Boundary - Double Unary Minus", "--5", 5.0},
        {"Boundary - Unary Minus Parentheses", "-(5 + 2)", -7.0},
        {"Boundary - Unary Plus", "+7 + 3", 10.0},
        {"Boundary - Decimal Numbers", "3.5 + 2.25 * 2", 8.0},
        {"Boundary - Nested Parentheses", "((2 + 3) * (4 - 1)) / 3", 5.0},

        // D. Stress Cases (independently calculated)
        {"Stress - Long Expression (21 terms)",
         "2 + 2 + 2 + 2 + 2 + 2 + 2 + 2 + 2 + 2 + 2 + 2 + 2 + 2 + 2 + 2 + 2 + 2 + 2 + 2 + 2",
         42.0},
        {"Stress - Alternating + and * (10 terms)",
         "1 + 2 * 3 + 4 * 5 + 6 * 7 + 8 * 9 + 10",
         151.0},
        {"Stress - Deeply Nested (depth 50)",
         std::string(50, '(') + "7 + 3" + std::string(50, ')'),
         10.0},
    };

    const std::vector<InvalidTestCase> invalid_cases = {
        {"Invalid - Empty String", "", ErrorType::Parsing},
        {"Invalid - Whitespace Only", "   ", ErrorType::Parsing},
        {"Invalid - Invalid Character", "2 & 3", ErrorType::Tokenization},
        {"Invalid - Multiple Decimal Points", "1.2.3 + 4", ErrorType::Tokenization},
        {"Invalid - Standalone Decimal Point", ". + 5", ErrorType::Tokenization},
        {"Invalid - Missing Right Operand", "2 +", ErrorType::Parsing},
        {"Invalid - Missing Left Operand", "* 5", ErrorType::Parsing},
        {"Invalid - Empty Parentheses", "()", ErrorType::Parsing},
        {"Invalid - Missing Operator (Numbers)", "2 3", ErrorType::Parsing},
        {"Invalid - Missing Operator (Paren)", "2 (3 + 1)", ErrorType::Parsing},
        {"Invalid - Consecutive Binary Ops", "2 + * 3", ErrorType::Parsing},
        {"Invalid - Missing Closing Paren", "(2 + 3", ErrorType::Parsing},
        {"Invalid - Extra Closing Paren", "2 + 3)", ErrorType::Parsing},
        {"Invalid - Division by Zero", "5 / 0", ErrorType::Arithmetic},
        {"Invalid - Division by Zero (Expr)", "10 / (4 - 2 * 2)", ErrorType::Arithmetic},
    };

    std::cout << "\n" << std::string(95, '=') << "\n";
    std::cout << "CASE STUDY 194 - C++ TEST VALIDATION REPORT\n";
    std::cout << std::string(95, '=') << "\n";
    std::cout << "| " << std::left << std::setw(38) << "Input"
              << " | " << std::setw(19) << "Expected Result"
              << " | " << std::setw(17) << "Recursive Descent"
              << " | " << std::setw(15) << "Shunting-Yard"
              << " | " << std::setw(6) << "Status" << " |\n";
    std::cout << "|" << std::string(40, '-')
              << "|" << std::string(21, '-')
              << "|" << std::string(19, '-')
              << "|" << std::string(17, '-')
              << "|" << std::string(8, '-') << "|\n";

    int total = 0;
    int passed = 0;

    for (const auto& tc : valid_cases) {
        ++total;
        bool rd_err = false, sy_err = false;
        ErrorType rd_et{}, sy_et{};
        std::string rd_str = run_and_capture(evaluate_recursive_descent, tc.expression, rd_err, rd_et);
        std::string sy_str = run_and_capture(evaluate_shunting_yard, tc.expression, sy_err, sy_et);
        std::string exp_str = format_number(tc.expected);

        bool ok = (!rd_err && !sy_err &&
                   std::abs(std::stod(rd_str) - tc.expected) < 1e-9 &&
                   std::abs(std::stod(sy_str) - tc.expected) < 1e-9);
        if (ok) ++passed;

        std::cout << "| " << std::left << std::setw(38) << truncate_str(tc.expression, 36)
                  << " | " << std::setw(19) << exp_str
                  << " | " << std::setw(17) << rd_str
                  << " | " << std::setw(15) << sy_str
                  << " | " << std::setw(6) << (ok ? "PASS" : "FAIL") << " |\n";
    }

    for (const auto& tc : invalid_cases) {
        ++total;
        bool rd_err = false, sy_err = false;
        ErrorType rd_et{}, sy_et{};
        std::string rd_str = run_and_capture(evaluate_recursive_descent, tc.expression, rd_err, rd_et);
        std::string sy_str = run_and_capture(evaluate_shunting_yard, tc.expression, sy_err, sy_et);
        std::string exp_str = error_name(tc.expected_error);

        bool ok = (rd_err && sy_err && rd_et == tc.expected_error && sy_et == tc.expected_error);
        if (ok) ++passed;

        std::string disp = tc.expression.empty() ? "''" : (tc.expression == "   " ? "'   '" : tc.expression);
        std::cout << "| " << std::left << std::setw(38) << truncate_str(disp, 36)
                  << " | " << std::setw(19) << exp_str
                  << " | " << std::setw(17) << rd_str
                  << " | " << std::setw(15) << sy_str
                  << " | " << std::setw(6) << (ok ? "PASS" : "FAIL") << " |\n";
    }

    int failed = total - passed;
    std::cout << std::string(95, '-') << "\n";
    std::cout << "Testing Summary: Total = " << total
              << ", Passed = " << passed
              << ", Failed = " << failed << "\n";
    std::cout << std::string(95, '=') << "\n\n";

    return (failed == 0) ? 0 : 1;
}
