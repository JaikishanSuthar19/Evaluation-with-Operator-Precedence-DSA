# Expression Evaluation with Operator Precedence (DSA-2 Case Study 194 — C++17)

A beginner-friendly **C++17** project demonstrating how **Stacks** and **Parsing** solve arithmetic expression evaluation with operator precedence, associativity, nested parentheses, unary operators, and categorized error handling—without using external libraries or `eval()`.

---

## 1. Project Overview

- **Subject:** Data Structures and Algorithms II (DSA-2)
- **Case Study:** 194 — Expression Evaluation with Operator Precedence
- **Language:** C++17 (`g++` / `clang++`, standard library only)
- **Algorithms Implemented:**
  1. **Recursive Descent Parsing** (Primary): Grammar-driven top-down parser using the call stack (`tokenize`, `parse_expression`, `parse_term`, `parse_factor`, `parse_number`).
  2. **Shunting-Yard Algorithm + Postfix Evaluation** (Alternative): Stack-based infix-to-postfix conversion and RPN evaluation (`infix_to_postfix`, `evaluate_postfix`).
- **Supported Operators:** `+`, `-`, `*`, `/`, parentheses `( )`, and unary `+` / `-`.

---

## 2. Project Structure

```text
expression_calculator/
├── evaluator.hpp     # Declarations for exceptions, tokenizer, RD, and Shunting-Yard
├── evaluator.cpp     # Implementations of tokenizer, RD, and Shunting-Yard
├── main.cpp          # Interactive terminal calculator
├── tests.cpp         # 34 automated test cases (Normal, Boundary, Invalid, Stress)
├── benchmark.cpp     # Runtime (std::chrono) & heap memory benchmarks + SVG chart generator
├── Makefile          # Build, test, benchmark, and clean targets
├── README.md         # Project overview and execution guide
├── report.md         # Complete 5–7 page academic report
└── presentation.md   # 4 presentation slides + 20 viva Q&A
```

Running `benchmark` also generates:
- `benchmark_results.csv`
- `runtime_comparison.svg`
- `memory_comparison.svg`

---

## 3. Compilation & Execution (VS Code Terminal)

Open the terminal in VS Code (`Ctrl + ~` or `Cmd + J`) inside `expression_calculator`:

### Using `make`
```zsh
cd expression_calculator

# Compile all executables (calculator, tests, benchmark)
make all

# 1. Run the interactive terminal calculator
make run

# 2. Run all 34 automated unit tests
make test

# 3. Run the benchmark and generate CSV + SVG graphs
make bench
```

### Or directly with `g++`
```zsh
g++ -std=c++17 -O2 -Wall -Wextra main.cpp evaluator.cpp -o calculator && ./calculator
g++ -std=c++17 -O2 -Wall -Wextra tests.cpp evaluator.cpp -o tests && ./tests
g++ -std=c++17 -O2 -Wall -Wextra benchmark.cpp evaluator.cpp -o benchmark && ./benchmark
```

---

## 4. Example Inputs and Outputs

| Expression | Recursive Descent | Shunting-Yard | Postfix Form | Notes |
|---|---|---|---|---|
| `10 + 5 * 2` | `20` | `20` | `10 5 2 * +` | `*` before `+` |
| `10 - 3 - 2` | `5` | `5` | `10 3 - 2 -` | Left-associative `-` |
| `20 / 5 * 2` | `8` | `8` | `20 5 / 2 *` | Left-associative `/`, `*` |
| `-5 * 2` | `-10` | `-10` | `5 u- 2 *` | Unary minus precedence |
| `5 + -2` | `3` | `3` | `5 2 u- +` | Unary minus after `+` |
| `--5` | `5` | `5` | `5 u- u-` | Double unary minus |
| `-(5 + 2)` | `-7` | `-7` | `5 2 + u-` | Unary minus on group |
| `5 / 0` | `ArithmeticEvalError` | `ArithmeticEvalError` | — | Division by zero caught |
| `2 + * 3` | `ParsingError` | `ParsingError` | — | Invalid operator sequence |
| `2 & 3` | `TokenizationError` | `TokenizationError` | — | Invalid character |
