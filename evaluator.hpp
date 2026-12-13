#ifndef EVALUATOR_HPP
#define EVALUATOR_HPP

#include <cstddef>
#include <stdexcept>
#include <string>
#include <vector>

// ==============================================================================
// Custom Exception Classes (Separated by Error Category)
// ==============================================================================

class CalculatorError : public std::runtime_error {
public:
    explicit CalculatorError(const std::string& message) : std::runtime_error(message) {}
};

class TokenizationError : public CalculatorError {
public:
    explicit TokenizationError(const std::string& message) : CalculatorError(message) {}
};

class ParsingError : public CalculatorError {
public:
    explicit ParsingError(const std::string& message) : CalculatorError(message) {}
};

class ArithmeticEvalError : public CalculatorError {
public:
    explicit ArithmeticEvalError(const std::string& message) : CalculatorError(message) {}
};

// ==============================================================================
// Step 1: Tokenization (Shared by Both Algorithms)
// ==============================================================================

std::vector<std::string> tokenize(const std::string& expression);

// ==============================================================================
// Algorithm 1: Recursive Descent Parsing
// ==============================================================================

double parse_number(const std::vector<std::string>& tokens, std::size_t& pos);
double parse_factor(const std::vector<std::string>& tokens, std::size_t& pos);
double parse_term(const std::vector<std::string>& tokens, std::size_t& pos);
double parse_expression(const std::vector<std::string>& tokens, std::size_t& pos);
double evaluate_recursive_descent(const std::string& expression);

// ==============================================================================
// Algorithm 2: Shunting-Yard Algorithm + Postfix Evaluation
// ==============================================================================

std::vector<std::string> infix_to_postfix(const std::vector<std::string>& tokens);
double evaluate_postfix(const std::vector<std::string>& postfix_tokens);
double evaluate_shunting_yard(const std::string& expression);

// ==============================================================================
// Formatting Helper
// ==============================================================================

std::string format_number(double value);

#endif // EVALUATOR_HPP
