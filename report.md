# Academic Report: Expression Evaluation with Operator Precedence

**Course:** Data Structures and Algorithms II (DSA-2)  
**Case Study Number:** 194  
**Topic:** Stacks and Parsing  
**Language:** C++17 (Standard Library Only)  

---

## 1. Introduction

Evaluating arithmetic expressions is a fundamental problem in computer science, forming the core of compilers, interpreters, spreadsheet engines, and calculators. Humans naturally write expressions in **infix notation** (for example, `10 + 5 * 2`), where operators appear between operands and evaluation order depends on **operator precedence**, **associativity**, and **parentheses**.

A naive left-to-right scan fails on `10 + 5 * 2` because it would compute `(10 + 5) * 2 = 30` instead of `10 + (5 * 2) = 20`. To solve this systematically in C++ without external parser generators, we apply **Stacks** and **Parsing** techniques. This project implements and compares two classic algorithms:

1. **Recursive Descent Parsing** (top-down grammar-based parsing using the call stack).
2. **Shunting-Yard Algorithm + Postfix Evaluation** (bottom-up stack-based conversion to Reverse Polish Notation followed by stack evaluation).

---

## 2. Problem Statement

Develop a terminal-based arithmetic expression evaluator in **C++17** that:
- Evaluates expressions containing integers, decimal numbers, `+`, `-`, `*`, `/`, parentheses `( )`, and unary `+` / `-`.
- Enforces operator precedence (`unary +/-` > `*`, `/` > `+`, `-`).
- Enforces left-to-right associativity for binary operators (`+`, `-`, `*`, `/`) and right-to-left associativity for unary operators.
- Supports nested parentheses.
- Rejects malformed expressions with clear, categorized exceptions (`TokenizationError`, `ParsingError`, `ArithmeticEvalError`) without crashing.
- Compares both algorithms experimentally in terms of execution time (`std::chrono::steady_clock`), peak heap memory (custom `operator new`/`delete` tracker), and operation counts.

---

## 3. Input and Output Specification

### Input Specification
- **Type:** A single-line `std::string` representing an arithmetic expression.
- **Valid Characters:** Digits `0–9`, decimal point `.`, operators `+`, `-`, `*`, `/`, parentheses `(`, `)`, and whitespace.
- **Examples:** `10 + 5 * 2`, `-(5 + 2)`, `20 / 5 * 2`, `3.5 + 2.25 * 2`.

### Output Specification
- **Valid Expression:** The exact numeric result (`double`, formatted cleanly via `format_number()`), identical for both algorithms, plus the postfix representation in interactive mode.
- **Invalid Expression:** A descriptive error message identifying the category:
  - `[Tokenization Error]` for invalid characters or malformed numbers (e.g., `1.2.3`, `2 & 3`).
  - `[Syntax Error]` for empty input, missing operands/operators, or mismatched parentheses.
  - `[Arithmetic Error]` for division by zero.

---

## 4. Assumptions and Constraints

1. **Pure C++17 Standard Library:** Zero external dependencies; all parsing, testing, benchmarking, and SVG chart generation are written in C++17.
2. **Supported Operators Only:** Only `+`, `-`, `*`, `/`, unary `+`/`-`, and `( )` are supported.
3. **IEEE-754 `double` Arithmetic:** All numbers are parsed as `double`; near-zero values (`< 1e-12`) are normalized to `0` when formatting to avoid `-0`.
4. **Call-Stack Depth Limit:** Recursive Descent uses the native C++ call stack. Extremely deep nesting (tens of thousands of unclosed `(`) can overflow the OS thread stack, whereas Shunting-Yard uses heap-allocated `std::stack` / `std::vector`.
5. **No GUI / Database / Web Framework:** Strictly a lightweight terminal application.

---

## 5. Data Structures Used

| Data Structure | Where Used | Purpose | Justification |
|---|---|---|---|
| **`std::vector<std::string>`** | `tokenize()` | Stores the sequence of tokens. | Contiguous memory, $O(1)$ amortized `push_back`, $O(1)$ indexed access. |
| **Implicit Call Stack** | Recursive Descent (`parse_expression`, `parse_term`, `parse_factor`) | Tracks nested grammar rules and parenthesized sub-expressions. | Directly mirrors grammar rules with minimal heap allocations. |
| **`std::stack<std::string>`** | `infix_to_postfix()` | Temporarily holds operators and `(` until higher/equal precedence operators are output. | LIFO order ensures inner parentheses and higher-precedence operators are emitted first. |
| **`std::vector<std::string>`** | `infix_to_postfix()` | Output queue collecting tokens in postfix (RPN) order. | Preserves evaluation order with $O(1)$ amortized append. |
| **`std::stack<double>`** | `evaluate_postfix()` | Stores intermediate numeric values during postfix evaluation. | LIFO order pops the two most recent operands (`right`, then `left`). |

---

## 6. Recursive Descent Algorithm

Recursive Descent is a **top-down parsing** technique where each non-terminal in the context-free grammar is implemented as a C++ function.

### Context-Free Grammar
```text
expression -> term ((+ | -) term)*
term       -> factor ((* | /) factor)*
factor     -> (+ | -) factor | number | (expression)
number     -> integer or decimal number
```

### How Precedence and Associativity Work
- **Precedence:** `parse_expression` (`+`, `-`) calls `parse_term` (`*`, `/`), which calls `parse_factor` (unary `+`/`-`, numbers, parentheses). Because deeper functions finish first, `*` and `/` are always evaluated before `+` and `-`.
- **Left-Associativity:** Both `parse_expression` and `parse_term` use `while` loops rather than right-recursion. For `10 - 3 - 2`, `parse_expression` computes `10 - 3 = 7` first, then `7 - 2 = 5`.
- **Right-Associativity of Unary Operators:** `parse_factor` calls itself recursively on unary `+` or `-`, so `--5` is parsed as `-(-(5)) = 5`.

### Step-by-Step Example (`10 + 5 * 2`)
1. `tokenize("10 + 5 * 2")` $\rightarrow$ `["10", "+", "5", "*", "2"]`.
2. `parse_expression` calls `parse_term` $\rightarrow$ `parse_factor` $\rightarrow$ `parse_number` $\rightarrow$ `10.0`.
3. `parse_expression` sees `+`, advances `pos`, and calls `parse_term` for the right-hand side.
4. `parse_term` gets `5.0`, sees `*`, gets `2.0`, computes `5.0 * 2.0 = 10.0`, and returns `10.0`.
5. `parse_expression` computes `10.0 + 10.0 = 20.0` and confirms `pos == tokens.size()`.

---

## 7. Shunting-Yard Algorithm

Invented by Edsger Dijkstra, the Shunting-Yard algorithm converts an **infix** token list into a **postfix (Reverse Polish Notation)** vector using an explicit `std::stack<std::string>`, then evaluates the postfix vector with `std::stack<double>`.

### Precedence Table
| Operator | Meaning | Precedence | Associativity |
|---|---|---|---|
| `u+`, `u-` | Unary plus / minus | 3 | Right-to-left |
| `*`, `/` | Multiplication / Division | 2 | Left-to-right |
| `+`, `-` | Addition / Subtraction | 1 | Left-to-right |

### Step-by-Step Example (`10 + 5 * 2`)
| Token | Action | Output Queue | Operator Stack |
|---|---|---|---|
| `10` | Append number | `10` | `[]` |
| `+` | Push `+` (prec 1) | `10` | `['+']` |
| `5` | Append number | `10 5` | `['+']` |
| `*` | `prec('*')=2 > prec('+')=1`, push `*` | `10 5` | `['+', '*']` |
| `2` | Append number | `10 5 2` | `['+', '*']` |
| End | Pop remaining stack | `10 5 2 * +` | `[]` |

**Postfix Evaluation of `10 5 2 * +`:**
1. Push `10`, push `5`, push `2` $\rightarrow$ stack `[10, 5, 2]`.
2. See `*`: pop `2` (`right`) and `5` (`left`), push `5 * 2 = 10` $\rightarrow$ stack `[10, 10]`.
3. See `+`: pop `10` and `10`, push `10 + 10 = 20` $\rightarrow$ stack `[20]`.
4. Final result: `20`.

---

## 8. Pseudocode and Correctness

### Pseudocode: Recursive Descent
```text
FUNCTION evaluate_recursive_descent(expression):
    tokens = tokenize(expression)
    pos = 0
    result = parse_expression(tokens, pos)
    IF pos < tokens.size():
        THROW ParsingError("Unexpected trailing token")
    RETURN result

FUNCTION parse_expression(tokens, pos):
    left = parse_term(tokens, pos)
    WHILE pos < tokens.size() AND tokens[pos] IN {'+', '-'}:
        op = tokens[pos]; pos++
        right = parse_term(tokens, pos)
        left = (op == '+') ? (left + right) : (left - right)
    RETURN left

FUNCTION parse_term(tokens, pos):
    left = parse_factor(tokens, pos)
    WHILE pos < tokens.size() AND tokens[pos] IN {'*', '/'}:
        op = tokens[pos]; pos++
        right = parse_factor(tokens, pos)
        IF op == '/' AND right == 0: THROW ArithmeticEvalError
        left = (op == '*') ? (left * right) : (left / right)
    RETURN left
```

### Six Correctness Invariants

1. **Matched Parentheses Invariant:** Every `(` must have a corresponding `)`.  
   *Example:* `(2 + 3` fails because `parse_factor` reaches end-of-tokens without seeing `)`, and `infix_to_postfix` finds `(` left on `operator_stack`.
2. **Complete Consumption Invariant:** Recursive Descent must consume all tokens (`pos == tokens.size()`).  
   *Example:* `2 + 3 4` parses `2 + 3 = 5`, then throws `ParsingError` on the unconsumed `4`.
3. **Precedence and Associativity Invariant:** Higher-precedence operators bind tighter, and equal-precedence binary operators bind left-to-right.  
   *Example:* `20 / 5 * 2` evaluates as `(20 / 5) * 2 = 8`.
4. **Shunting-Yard Stack Ordering Invariant:** Inside any parenthesized scope on `operator_stack`, operator precedence strictly increases from bottom to top (except consecutive right-associative unary operators).
5. **Valid Operand Arity Invariant:** Every binary operator requires two valid operands, and every unary operator requires one.  
   *Example:* `2 + * 3` is rejected when `*` appears while `expect_operand == true`.
6. **Single Postfix Result Invariant:** After processing all postfix tokens, `operand_stack.size() == 1`.

---

## 9. Complexity Analysis

Let $n$ be the number of tokens and $d$ be the maximum nesting depth of parentheses (plus consecutive unary operators).

| Phase / Metric | Recursive Descent | Shunting-Yard + Postfix |
|---|---|---|
| **Tokenization Time** | $O(n)$ | $O(n)$ |
| **Parsing / Conversion Time** | $O(n)$ | $O(n)$ |
| **Evaluation Time** | $O(n)$ (integrated with parsing) | $O(n)$ (single pass over postfix) |
| **Total Time Complexity** | **$O(n)$** | **$O(n)$** |
| **Auxiliary Heap Space** | $O(n)$ tokens only | $O(n)$ tokens + $O(n)$ `output_queue` + $O(n)$ stacks |
| **Call-Stack Space** | $O(d)$ frames (worst-case $O(n)$) | $O(1)$ |

---

## 10. Testing and Validation

All tests were compiled with `g++ -std=c++17 -O2 -Wall -Wextra` and executed via `./tests`:

- **Total Test Cases:** 34
- **Passed:** 34
- **Failed:** 0

### Summary of Test Categories
- **Normal Cases (7):** Addition, subtraction, multiplication, division, mixed precedence (`10 + 5 * 2 = 20`), left associativity (`10 - 3 - 2 = 5`, `20 / 5 * 2 = 8`).
- **Boundary Cases (9):** Single number, zero, unary minus (`-5 * 2 = -10`, `5 + -2 = 3`, `--5 = 5`, `-(5 + 2) = -7`), unary plus (`+7 + 3 = 10`), decimals (`3.5 + 2.25 * 2 = 8`), nested parentheses (`((2 + 3) * (4 - 1)) / 3 = 5`).
- **Invalid Cases (15):** Empty/whitespace strings, invalid characters (`2 & 3`), multiple decimal points (`1.2.3 + 4`), standalone `.`, missing operands (`2 +`, `* 5`, `()`), missing operators (`2 3`, `2 (3 + 1)`), consecutive binary operators (`2 + * 3`), mismatched parentheses (`(2 + 3`, `2 + 3)`), division by zero (`5 / 0`, `10 / (4 - 2 * 2)`).
- **Stress Cases (3):** 21-term sum (`42`), alternating `+` and `*` (`151`), and depth-50 nested parentheses (`10`).

---

## 11. Benchmark Methodology

1. Valid expressions were generated deterministically using `std::mt19937` across four sizes: **Small (~10 tokens)**, **Medium (~100 tokens)**, **Large (~1,000 tokens)**, and **Stress (~5,000 tokens)**.
2. Both algorithms evaluated the **exact same expression** compiled with `-O2`.
3. **Execution Time:** Measured using `std::chrono::steady_clock` averaged over 50 runs (Small), 30 runs (Medium), 20 runs (Large), and 10 runs (Stress).
4. **Peak Heap Memory:** Measured in kilobytes (KB) using a custom `operator new` / `operator delete` allocation tracker.
5. **Visualizations:** Generated directly in C++ as `runtime_comparison.svg` and `memory_comparison.svg`.

---

## 12. Benchmark Results and Discussion

Actual measurements recorded in `benchmark_results.csv`:

| Size Label | Actual Tokens | Operations | Runs | RD Avg Time (ms) | SY Avg Time (ms) | RD Peak Mem (KB) | SY Peak Mem (KB) | Results Match |
|---|---:|---:|---:|---:|---:|---:|---:|---|
| Small | 11 | 5 | 50 | 0.0010 | 0.0017 | 0.56 | 4.93 | True |
| Medium | 101 | 41 | 30 | 0.0047 | 0.0082 | 4.50 | 11.49 | True |
| Large | 1001 | 412 | 20 | 0.0474 | 0.0782 | 36.00 | 63.99 | True |
| Stress | 5001 | 2090 | 10 | 0.2424 | 0.4100 | 288.00 | 483.99 | True |

### Discussion
- **Which performed better?** Recursive Descent was **~41–43% faster** and used **~40–60% less peak heap memory** than Shunting-Yard across all input sizes.
- **Why?** Recursive Descent evaluates expressions in a **single pass** using the CPU call stack without allocating `output_queue`, `operator_stack`, or `operand_stack` (`std::deque`-backed `std::stack` allocates 4 KB blocks by default, explaining SY's `4.93 KB` baseline even at 11 tokens).
- **Linear Scaling:** Scaling from Large (1,001 tokens) to Stress (5,001 tokens, $5\times$ larger) increased RD time by $5.11\times$ (`0.0474` $\rightarrow$ `0.2424` ms) and SY time by $5.24\times$ (`0.0782` $\rightarrow$ `0.4100` ms), confirming $O(n)$ complexity.

---

## 13. Algorithm Comparison

| Criterion | Recursive Descent | Shunting-Yard |
|---|---|---|
| **Approach** | Top-down grammar parsing | Bottom-up stack conversion + RPN evaluation |
| **Passes over Input** | Single pass (after tokenization) | Two passes (convert, then evaluate) |
| **Primary Data Structure** | Native C++ call stack | Explicit `std::stack` + `std::vector` |
| **Measured Speed (5,001 tokens)** | **0.2424 ms** (Faster) | 0.4100 ms |
| **Measured Peak Heap (5,001 tokens)** | **288.00 KB** (Lower) | 483.99 KB |
| **Extreme Nesting** | Bound by OS thread stack size | Heap-allocated (handles deeper nesting) |
| **Intermediate Form** | None (evaluates directly) | Produces Postfix (RPN) |

---

## 14. Limitations

1. **Stack Overflow Risk:** Extremely deep parenthesis nesting in Recursive Descent is bounded by the OS thread stack size.
2. **Operator Scope:** Only `+`, `-`, `*`, `/`, unary `+`/`-`, and `( )` are supported.
3. **Heap-Only Memory Tracker:** The custom `operator new` tracker measures heap allocations (`std::vector`, `std::string`, `std::stack`), not native CPU call-stack frames.

---

## 15. Conclusion

This C++17 project demonstrates how stacks and parsing solve arithmetic expression evaluation cleanly and efficiently. Both Recursive Descent and Shunting-Yard passed all **34 automated test cases** and produced identical results up to 5,001 tokens. Experimentally, **Recursive Descent** is faster (`0.2424 ms` vs. `0.4100 ms`) and uses less heap memory (`288.00 KB` vs. `483.99 KB`) due to single-pass evaluation, while **Shunting-Yard** is ideal when extreme nesting or an explicit postfix representation is required.
