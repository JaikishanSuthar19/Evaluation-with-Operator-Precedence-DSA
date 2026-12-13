# Presentation — DSA-2 Case Study 194 (C++17)

---

## Slide 1: Problem Statement and Project Overview

- **Title:** Expression Evaluation with Operator Precedence (Case Study 194)
- **Topic:** Stacks and Parsing (**C++17**, Standard Library Only)
- **Problem:** Evaluate infix arithmetic expressions (e.g., `10 + 5 * 2` $\rightarrow$ `20`) while respecting:
  - **Operator Precedence:** Unary `+/-` (3) > `*`, `/` (2) > `+`, `-` (1)
  - **Associativity:** Left-to-right for binary operators (`10 - 3 - 2 = 5`), right-to-left for unary (`--5 = 5`)
  - **Parentheses:** Nested grouping overrides normal precedence (`-(5 + 2) = -7`)
  - **Error Handling:** Categorized C++ exceptions (`TokenizationError`, `ParsingError`, `ArithmeticEvalError`)

---

## Slide 2: Algorithms, Data Structures, and Working

- **Shared Step — Tokenization (`tokenize`):** Converts input `std::string` into `std::vector<std::string>` in $O(n)$ time.
- **Algorithm 1: Recursive Descent Parsing (Primary)**
  - Uses the **C++ call stack** and grammar hierarchy: `expression` (`+`/`-`) $\rightarrow$ `term` (`*`/`/`) $\rightarrow$ `factor` (unary, `()`, `number`).
  - Evaluates in a **single pass**; `while` loops enforce left-associativity.
- **Algorithm 2: Shunting-Yard + Postfix Evaluation (Alternative)**
  - Uses `std::stack<std::string>` + `std::vector<std::string>` to convert infix $\rightarrow$ postfix (`10 5 2 * +`).
  - Uses `std::stack<double>` to evaluate the postfix expression.

---

## Slide 3: Testing, Benchmark Results, and Graphs

- **Automated Testing (`tests.cpp`):**
  - **34 test cases** (Normal, Boundary, Invalid, Stress) $\rightarrow$ **34 PASSED, 0 FAILED**.
- **Actual C++17 Benchmark Results (`benchmark_results.csv`):**

| Size | Tokens | RD Time (ms) | SY Time (ms) | RD Heap (KB) | SY Heap (KB) |
|---|---:|---:|---:|---:|---:|
| Small | 11 | 0.0010 | 0.0017 | 0.56 | 4.93 |
| Medium | 101 | 0.0047 | 0.0082 | 4.50 | 11.49 |
| Large | 1001 | 0.0474 | 0.0782 | 36.00 | 63.99 |
| Stress | 5001 | 0.2424 | 0.4100 | 288.00 | 483.99 |

- **Graphs Generated:** `runtime_comparison.svg` and `memory_comparison.svg` confirm linear $O(n)$ scaling.

---

## Slide 4: Comparison, Conclusion, and Recommendation

- **Theoretical Complexity:** Both algorithms run in **$O(n)$ time** and **$O(n)$ space**.
- **Measured Winner:** **Recursive Descent** is ~41–43% faster and uses ~40–60% less heap memory because it evaluates in a single pass without `std::stack` (`std::deque`) allocations.
- **Trade-off:** Recursive Descent is bounded by the OS call-stack size on extreme nesting, whereas Shunting-Yard uses heap-allocated stacks.
- **Recommendation:** Use **Recursive Descent** for fast, single-pass calculators; use **Shunting-Yard** when deep nesting or reusable postfix (RPN) output is required.

---

# Viva Questions and Answers (20 Questions)

### 1. What is a stack, and why is it used in expression evaluation?
A stack is a **LIFO (Last-In, First-Out)** data structure (`std::stack` in C++). It temporarily holds operators, parentheses, or operands so inner parentheses and higher-precedence operations are resolved first.

### 2. What is the difference between infix and postfix expressions?
In **infix** notation, the operator sits between operands (`10 + 5 * 2`). In **postfix** (Reverse Polish Notation), the operator follows its operands (`10 5 2 * +`), removing the need for parentheses.

### 3. Why can't we evaluate `10 + 5 * 2` simply from left to right?
Left-to-right evaluation would give `(10 + 5) * 2 = 30`, violating operator precedence. Multiplication has higher precedence than addition, so `5 * 2` must run first to produce `20`.

### 4. What is tokenization, and what C++ container did you use?
Tokenization (`tokenize()`) splits the input `std::string` into meaningful tokens (numbers, operators, parentheses) while skipping whitespace. It returns a `std::vector<std::string>`.

### 5. What is operator precedence?
Precedence decides which operator executes first when different operators appear together. In this project: Unary `+`/`-` (3) > `*`, `/` (2) > `+`, `-` (1).

### 6. What is associativity? Give an example.
Associativity decides the order for operators of **equal** precedence. Binary operators are **left-associative** (`10 - 3 - 2 = 5`, `20 / 5 * 2 = 8`), while unary operators are **right-associative** (`--5 = 5`).

### 7. How does Recursive Descent Parsing work?
It is a top-down parser where each grammar rule (`expression`, `term`, `factor`, `number`) is a C++ function calling other functions via the call stack.

### 8. How does your grammar enforce `*` and `/` before `+` and `-`?
`parse_expression` (`+`, `-`) calls `parse_term` (`*`, `/`). Because `parse_term` finishes and returns before `parse_expression` adds or subtracts, `*` and `/` always execute first.

### 9. How does Recursive Descent ensure left-associativity?
By using `while` loops inside `parse_expression` and `parse_term` instead of right-recursion, operators at the same precedence level are combined left-to-right.

### 10. What is the Shunting-Yard Algorithm?
Invented by Edsger Dijkstra, it converts infix tokens into postfix using an `operator_stack` (`std::stack<std::string>`) and an `output_queue` (`std::vector<std::string>`).

### 11. How are parentheses handled in Shunting-Yard?
`(` is pushed onto `operator_stack`. When `)` is encountered, operators are popped into `output_queue` until `(` is popped and discarded.

### 12. How did you handle unary minus (`-5`, `5 + -2`, `--5`) in both algorithms?
In Recursive Descent, `parse_factor` checks for leading `+`/`-` and calls `parse_factor` recursively. In Shunting-Yard, an `expect_operand` flag tags unary `-` as `u-` with precedence 3 and right-associativity.

### 13. How do you evaluate a postfix expression in C++?
Scan the postfix `std::vector<std::string>` using `std::stack<double>`: push numbers; for binary operators, pop `right` then `left` and push `left op right`; for `u-`, negate the top value.

### 14. Why is `right` popped before `left` during postfix evaluation?
Because a stack is LIFO. In `10 3 -`, `10` is pushed first and `3` second, so `top()`/`pop()` retrieves `3` (`right`) first and `10` (`left`) second, giving `10 - 3 = 7`.

### 15. How do you separate and handle errors in C++?
We define custom exceptions inheriting from `std::runtime_error`: `TokenizationError`, `ParsingError`, and `ArithmeticEvalError`, caught cleanly in `main.cpp`.

### 16. How does Recursive Descent catch trailing invalid tokens like `2 + 3 4`?
`evaluate_recursive_descent()` checks `if (pos < tokens.size())` after `parse_expression()` returns, throwing `ParsingError` if any tokens remain unconsumed.

### 17. What is the time complexity of both algorithms?
Both are **$O(n)$**, where $n$ is the number of tokens, because each token is processed a constant number of times.

### 18. What is the space complexity of both algorithms?
Both use **$O(n)$** space for the token vector. Recursive Descent also uses $O(d)$ call-stack frames ($d$ = nesting depth), while Shunting-Yard uses $O(n)$ heap space for its output vector and stacks.

### 19. Which algorithm performed better in your C++ benchmarks, and why?
**Recursive Descent** was faster (`0.2424 ms` vs. `0.4100 ms` at 5,001 tokens) and used less heap memory (`288.00 KB` vs. `483.99 KB`) because it evaluates in a single pass and avoids `std::stack` (`std::deque`) allocations.

### 20. When would you choose Shunting-Yard over Recursive Descent?
When expressions may have extreme parenthesis nesting (risking call-stack overflow in Recursive Descent) or when you want to cache/reuse the postfix representation.
