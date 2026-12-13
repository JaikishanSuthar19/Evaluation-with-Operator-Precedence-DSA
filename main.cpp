#include "evaluator.hpp"

#include <iostream>
#include <string>
#include <vector>

int main() {
    std::cout << "============================================================\n";
    std::cout << "  Expression Evaluator (Case Study 194: Stacks & Parsing)\n";
    std::cout << "  Language: C++17 | Operators: +  -  *  /  ( )  unary +/-\n";
    std::cout << "  Type 'exit' or 'quit' to close.\n";
    std::cout << "============================================================\n";

    std::string expression;
    while (true) {
        std::cout << "\nEnter expression: ";
        if (!std::getline(std::cin, expression)) {
            std::cout << "\nExiting calculator.\n";
            break;
        }

        // Trim leading/trailing whitespace for exit check
        std::size_t first = expression.find_first_not_of(" \t\r\n");
        std::string trimmed = (first == std::string::npos)
                                  ? ""
                                  : expression.substr(first, expression.find_last_not_of(" \t\r\n") - first + 1);

        if (trimmed == "exit" || trimmed == "quit") {
            std::cout << "Exiting calculator.\n";
            break;
        }

        try {
            double rd_result = evaluate_recursive_descent(expression);
            double sy_result = evaluate_shunting_yard(expression);
            std::vector<std::string> postfix = infix_to_postfix(tokenize(expression));

            std::cout << "Recursive Descent : " << format_number(rd_result) << "\n";
            std::cout << "Shunting-Yard     : " << format_number(sy_result) << "\n";
            std::cout << "Postfix Form      : ";
            for (std::size_t i = 0; i < postfix.size(); ++i) {
                if (i > 0) std::cout << " ";
                std::cout << postfix[i];
            }
            std::cout << "\n";
        } catch (const TokenizationError& err) {
            std::cout << "[Tokenization Error] " << err.what() << "\n";
        } catch (const ParsingError& err) {
            std::cout << "[Syntax Error] " << err.what() << "\n";
        } catch (const ArithmeticEvalError& err) {
            std::cout << "[Arithmetic Error] " << err.what() << "\n";
        }
    }

    return 0;
}
