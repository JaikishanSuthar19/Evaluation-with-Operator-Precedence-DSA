#include "evaluator.hpp"

#include <cctype>
#include <cmath>
#include <sstream>
#include <stack>

namespace {

bool is_whitespace(char ch) {
    return std::isspace(static_cast<unsigned char>(ch)) != 0;
}

bool is_digit_char(char ch) {
    return std::isdigit(static_cast<unsigned char>(ch)) != 0;
}

bool is_number_token(const std::string& token) {
    if (token.empty()) {
        return false;
    }
    if (token == "+" || token == "-" || token == "*" || token == "/" ||
        token == "(" || token == ")" || token == "u+" || token == "u-") {
        return false;
    }
    try {
        std::size_t parsed_chars = 0;
        (void)std::stod(token, &parsed_chars);
        return parsed_chars == token.size();
    } catch (...) {
        return false;
    }
}

int get_precedence(const std::string& op) {
    if (op == "+" || op == "-") {
        return 1;
    }
    if (op == "*" || op == "/") {
        return 2;
    }
    if (op == "u+" || op == "u-") {
        return 3;
    }
    return 0;
}

bool is_right_associative(const std::string& op) {
    return op == "u+" || op == "u-";
}

} // namespace

// ==============================================================================
// Step 1: Tokenization
// ==============================================================================

std::vector<std::string> tokenize(const std::string& expression) {
    bool has_non_space = false;
    for (char ch : expression) {
        if (!is_whitespace(ch)) {
            has_non_space = true;
            break;
        }
    }
    if (!has_non_space) {
        throw ParsingError("Empty expression. Please enter an arithmetic expression.");
    }

    std::vector<std::string> tokens;
    std::size_t index = 0;
    const std::size_t length = expression.size();

    while (index < length) {
        char ch = expression[index];

        // Skip whitespace
        if (is_whitespace(ch)) {
            ++index;
            continue;
        }

        // Parse integer or decimal number
        if (is_digit_char(ch) || ch == '.') {
            std::size_t start = index;
            int dot_count = 0;

            while (index < length && (is_digit_char(expression[index]) || expression[index] == '.')) {
                if (expression[index] == '.') {
                    ++dot_count;
                    if (dot_count > 1) {
                        throw TokenizationError(
                            "Invalid number with multiple decimal points near position " +
                            std::to_string(start) + "."
                        );
                    }
                }
                ++index;
            }

            std::string number_str = expression.substr(start, index - start);
            if (number_str == ".") {
                throw TokenizationError(
                    "Standalone decimal point '.' is not a valid number at position " +
                    std::to_string(start) + "."
                );
            }

            tokens.push_back(number_str);
            continue;
        }

        // Single-character operators and parentheses
        if (ch == '+' || ch == '-' || ch == '*' || ch == '/' || ch == '(' || ch == ')') {
            tokens.emplace_back(1, ch);
            ++index;
            continue;
        }

        // Any other character is invalid
        throw TokenizationError(
            std::string("Invalid character '") + ch + "' at position " + std::to_string(index) + "."
        );
    }

    return tokens;
}

// ==============================================================================
// Algorithm 1: Recursive Descent Parsing
// Grammar:
//   expression -> term ((+ | -) term)*
//   term       -> factor ((* | /) factor)*
//   factor     -> (+ | -) factor | number | (expression)
//   number     -> integer or decimal number
// ==============================================================================

double parse_number(const std::vector<std::string>& tokens, std::size_t& pos) {
    if (pos >= tokens.size()) {
        throw ParsingError("Unexpected end of expression: expected a number.");
    }

    const std::string& token = tokens[pos];
    if (!is_number_token(token)) {
        throw ParsingError("Expected a number, but found '" + token + "' at token " + std::to_string(pos) + ".");
    }

    double value = std::stod(token);
    ++pos;
    return value;
}

double parse_factor(const std::vector<std::string>& tokens, std::size_t& pos) {
    if (pos >= tokens.size()) {
        throw ParsingError("Unexpected end of expression: missing operand.");
    }

    const std::string& token = tokens[pos];

    // Unary plus or unary minus (highest precedence)
    if (token == "+") {
        ++pos;
        return parse_factor(tokens, pos);
    }

    if (token == "-") {
        ++pos;
        return -parse_factor(tokens, pos);
    }

    // Parenthesized sub-expression
    if (token == "(") {
        if (pos + 1 < tokens.size() && tokens[pos + 1] == ")") {
            throw ParsingError("Empty parentheses '()' are not allowed.");
        }
        ++pos;
        double value = parse_expression(tokens, pos);
        if (pos >= tokens.size() || tokens[pos] != ")") {
            throw ParsingError("Mismatched parentheses: missing closing ')'.");
        }
        ++pos;
        return value;
    }

    // Unexpected operator or closing parenthesis where an operand is needed
    if (token == "*" || token == "/" || token == ")") {
        throw ParsingError("Unexpected token '" + token + "' at token " + std::to_string(pos) + ".");
    }

    return parse_number(tokens, pos);
}

double parse_term(const std::vector<std::string>& tokens, std::size_t& pos) {
    double left_value = parse_factor(tokens, pos);

    while (pos < tokens.size() && (tokens[pos] == "*" || tokens[pos] == "/")) {
        std::string op = tokens[pos];
        ++pos;
        double right_value = parse_factor(tokens, pos);

        if (op == "*") {
            left_value *= right_value;
        } else {
            if (right_value == 0.0) {
                throw ArithmeticEvalError("Division by zero is not allowed.");
            }
            left_value /= right_value;
        }
    }

    return left_value;
}

double parse_expression(const std::vector<std::string>& tokens, std::size_t& pos) {
    double left_value = parse_term(tokens, pos);

    while (pos < tokens.size() && (tokens[pos] == "+" || tokens[pos] == "-")) {
        std::string op = tokens[pos];
        ++pos;
        double right_value = parse_term(tokens, pos);

        if (op == "+") {
            left_value += right_value;
        } else {
            left_value -= right_value;
        }
    }

    return left_value;
}

double evaluate_recursive_descent(const std::string& expression) {
    std::vector<std::string> tokens = tokenize(expression);
    std::size_t pos = 0;
    double result = parse_expression(tokens, pos);

    if (pos < tokens.size()) {
        if (tokens[pos] == ")") {
            throw ParsingError("Mismatched parentheses: extra closing ')'.");
        }
        throw ParsingError(
            "Unexpected token '" + tokens[pos] + "' at token " + std::to_string(pos) + ": missing operator."
        );
    }

    return result;
}

// ==============================================================================
// Algorithm 2: Shunting-Yard Algorithm + Postfix Evaluation
// ==============================================================================

std::vector<std::string> infix_to_postfix(const std::vector<std::string>& tokens) {
    if (tokens.empty()) {
        throw ParsingError("Empty expression. Please enter an arithmetic expression.");
    }

    std::vector<std::string> output_queue;
    std::stack<std::string> operator_stack;
    bool expect_operand = true;

    for (std::size_t index = 0; index < tokens.size(); ++index) {
        const std::string& token = tokens[index];

        if (is_number_token(token)) {
            if (!expect_operand) {
                throw ParsingError(
                    "Unexpected number '" + token + "' at token " + std::to_string(index) + ": missing operator."
                );
            }
            output_queue.push_back(token);
            expect_operand = false;
        } else if (token == "(") {
            if (!expect_operand) {
                throw ParsingError(
                    "Unexpected '(' at token " + std::to_string(index) + ": missing operator."
                );
            }
            operator_stack.push(token);
            expect_operand = true;
        } else if (token == ")") {
            if (expect_operand) {
                if (index > 0 && tokens[index - 1] == "(") {
                    throw ParsingError("Empty parentheses '()' are not allowed.");
                }
                throw ParsingError(
                    "Unexpected ')' at token " + std::to_string(index) + ": missing operand."
                );
            }

            bool found_left_paren = false;
            while (!operator_stack.empty()) {
                std::string top = operator_stack.top();
                operator_stack.pop();
                if (top == "(") {
                    found_left_paren = true;
                    break;
                }
                output_queue.push_back(top);
            }

            if (!found_left_paren) {
                throw ParsingError("Mismatched parentheses: extra closing ')'.");
            }
            expect_operand = false;
        } else if (token == "+" || token == "-" || token == "*" || token == "/") {
            std::string op;
            if (expect_operand) {
                if (token == "+") {
                    op = "u+";
                } else if (token == "-") {
                    op = "u-";
                } else {
                    throw ParsingError(
                        "Unexpected operator '" + token + "' at token " +
                        std::to_string(index) + ": missing left operand."
                    );
                }
            } else {
                op = token;
            }

            while (!operator_stack.empty() && operator_stack.top() != "(") {
                const std::string& top = operator_stack.top();
                int top_prec = get_precedence(top);
                int op_prec = get_precedence(op);

                if ((!is_right_associative(op) && top_prec >= op_prec) ||
                    (is_right_associative(op) && top_prec > op_prec)) {
                    output_queue.push_back(top);
                    operator_stack.pop();
                } else {
                    break;
                }
            }

            operator_stack.push(op);
            expect_operand = true;
        } else {
            throw TokenizationError("Unknown token '" + token + "' at token " + std::to_string(index) + ".");
        }
    }

    if (expect_operand) {
        throw ParsingError("Unexpected end of expression: missing operand.");
    }

    while (!operator_stack.empty()) {
        std::string top = operator_stack.top();
        operator_stack.pop();
        if (top == "(") {
            throw ParsingError("Mismatched parentheses: missing closing ')'.");
        }
        output_queue.push_back(top);
    }

    return output_queue;
}

double evaluate_postfix(const std::vector<std::string>& postfix_tokens) {
    std::stack<double> operand_stack;

    for (const std::string& token : postfix_tokens) {
        if (is_number_token(token)) {
            operand_stack.push(std::stod(token));
        } else if (token == "u+") {
            if (operand_stack.empty()) {
                throw ParsingError("Missing operand for unary '+'.");
            }
        } else if (token == "u-") {
            if (operand_stack.empty()) {
                throw ParsingError("Missing operand for unary '-'.");
            }
            double operand = operand_stack.top();
            operand_stack.pop();
            operand_stack.push(-operand);
        } else if (token == "+" || token == "-" || token == "*" || token == "/") {
            if (operand_stack.size() < 2) {
                throw ParsingError("Missing operands for operator '" + token + "'.");
            }
            double right = operand_stack.top();
            operand_stack.pop();
            double left = operand_stack.top();
            operand_stack.pop();

            if (token == "+") {
                operand_stack.push(left + right);
            } else if (token == "-") {
                operand_stack.push(left - right);
            } else if (token == "*") {
                operand_stack.push(left * right);
            } else {
                if (right == 0.0) {
                    throw ArithmeticEvalError("Division by zero is not allowed.");
                }
                operand_stack.push(left / right);
            }
        }
    }

    if (operand_stack.size() != 1) {
        throw ParsingError("Malformed expression: invalid number of operands.");
    }

    return operand_stack.top();
}

double evaluate_shunting_yard(const std::string& expression) {
    std::vector<std::string> tokens = tokenize(expression);
    std::vector<std::string> postfix = infix_to_postfix(tokens);
    return evaluate_postfix(postfix);
}

// ==============================================================================
// Formatting Helper
// ==============================================================================

std::string format_number(double value) {
    if (std::abs(value) < 1e-12) {
        value = 0.0;
    }
    if (std::abs(value - std::round(value)) < 1e-9 && std::abs(value) < 1e15) {
        return std::to_string(static_cast<long long>(std::llround(value)));
    }
    std::ostringstream out;
    out << value;
    return out.str();
}
