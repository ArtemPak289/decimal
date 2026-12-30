# 💰 s21_decimal

> A precise, high-accuracy decimal arithmetic library for C — implementing the .NET `System.Decimal` type from scratch, 96-bit integers and all.

[![Language](https://img.shields.io/badge/language-C11-blue.svg)](https://en.wikipedia.org/wiki/C11_(C_standard_revision))
[![Standard](https://img.shields.io/badge/standard-POSIX.1--2017-lightgrey.svg)](https://pubs.opengroup.org/onlinepubs/9699919799/)
[![Style](https://img.shields.io/badge/style-Google%20C%2B%2B-orange.svg)](https://google.github.io/styleguide/cppguide.html)
[![License](https://img.shields.io/badge/license-MIT-green.svg)](LICENSE)

---

## Radix · optional local demo

Run `python3 demo/server.py` from the repository root on Linux with Python 3.10+ and a C11 compiler (`cc`). Open [127.0.0.1:8212](http://127.0.0.1:8212/). The demo builds into a temporary directory, listens only on the loopback interface and uses no third-party Python packages. Press Ctrl+C to stop it.

Inspect a decimal input as three 32-bit coefficient words and one flag word. The page calls the C implementation of floor, truncation, rounding and negation. Input is parsed directly from digits to avoid converting through a binary float.

## 📖 About

`s21_decimal` is a pet project implementing a full **96-bit decimal floating-point arithmetic** library in pure C. It mirrors the `System.Decimal` type from C#/.NET — a type specifically designed to avoid the rounding errors of IEEE 754 floats that plague financial software.

The library stores numbers as a 96-bit integer with a scaling factor (power of 10 from 0 to 28), enabling exact representation of values like `0.1`, `1.005`, and numbers up to ±79,228,162,514,264,337,593,543,950,335.

No `__int128` used — all 96-bit arithmetic is done manually using a 3-element `int` array.

---

## ✨ Features

### Arithmetic

| Operation | Function |
|---|---|
| Addition | `s21_add(value_1, value_2, *result)` |
| Subtraction | `s21_sub(value_1, value_2, *result)` |
| Multiplication | `s21_mul(value_1, value_2, *result)` |
| Division | `s21_div(value_1, value_2, *result)` |

Error codes: `0` OK · `1` overflow · `2` underflow · `3` division by zero

### Comparison

| Operator | Function |
|---|---|
| `<` | `s21_is_less` |
| `<=` | `s21_is_less_or_equal` |
| `>` | `s21_is_greater` |
| `>=` | `s21_is_greater_or_equal` |
| `==` | `s21_is_equal` |
| `!=` | `s21_is_not_equal` |

Returns: `1` (TRUE) · `0` (FALSE)

### Type Conversion

| Direction | Function |
|---|---|
| `int` → `decimal` | `s21_from_int_to_decimal` |
| `float` → `decimal` | `s21_from_float_to_decimal` |
| `decimal` → `int` | `s21_from_decimal_to_int` |
| `decimal` → `float` | `s21_from_decimal_to_float` |

### Rounding & Other

| Function | Description |
|---|---|
| `s21_floor` | Round toward negative infinity |
| `s21_round` | Round to nearest integer (ties away from zero) |
| `s21_truncate` | Drop the fractional part |
| `s21_negate` | Flip the sign |

---

## 🏗️ Internal Representation

The decimal value is stored as a `struct` containing a 4-element `int` array:

```c
typedef struct {
    int bits[4];
} s21_decimal;
```

| `bits` index | Contents |
|---|---|
| `bits[0]` | Low 32 bits of the 96-bit integer |
| `bits[1]` | Middle 32 bits of the 96-bit integer |
| `bits[2]` | High 32 bits of the 96-bit integer |
| `bits[3]` | Sign (bit 31) + scale exponent (bits 16–23) |

This matches the exact binary layout of .NET's `System.Decimal`.

---

## 🏗️ Project Structure

```
src/
├── s21_decimal.h               # Public API header
├── s21_math_functions.c        # Arithmetic: add, sub, mul, div
├── s21_compare_functions.c     # Comparison operators (is_less, is_equal, …)
├── s21_convert_functions.c     # Type conversions (int ↔ decimal, float ↔ decimal)
├── s21_other_functions.c       # floor, round, truncate, negate
├── s21_utils.c / s21_utils.h   # Internal bit-manipulation helpers
├── tests/
│   ├── test.c / test.h         # Test suite entry point
│   ├── test_add.c              # Tests for s21_add
│   ├── test_sub.c              # Tests for s21_sub
│   ├── test_mul.c              # Tests for s21_mul
│   ├── test_div.c              # Tests for s21_div
│   ├── test_is_less.c          # … and so on per function
│   └── …
└── Makefile
```

---

## 🚀 Getting Started

### Prerequisites

- `gcc` (C11 support)
- `make`
- [`Check`](https://libcheck.github.io/check/) unit-testing library

On macOS:
```bash
brew install check
```

On Ubuntu/Debian:
```bash
sudo apt-get install check
```

### Build

```bash
cd src
make s21_decimal.a     # Build the static library
```

### Run Tests

```bash
make test
```

### Coverage Report

```bash
make gcov_report       # Generates an HTML report in gcov_report/
```

### Clean

```bash
make clean
```

---

## 🧪 Testing

The test suite (Check framework) covers **≥ 80%** of every function, testing:
- Normal cases
- Boundary values (min/max decimal range)
- Edge cases: zero, negative zero, overflow, underflow
- Banker's rounding behaviour
- Float conversion precision

---

## 🧠 Key Implementation Notes

- **96-bit arithmetic** is implemented manually using arrays of `uint32_t` words. No `__int128` type is used anywhere.
- **Rounding** uses ties away from zero in `s21_round`. This educational implementation is not a drop-in replacement for .NET Decimal. Out-of-range float conversions return error code 1 and zero the output.
- **Scale normalization**: Before arithmetic operations, operands are scaled to a common exponent using long division/multiplication on the 96-bit mantissa.
- **Float conversion**: When converting from `float`, up to 7 significant decimal digits are preserved (matching IEEE 754 single precision), and the result is rounded to the nearest representable decimal.

---

## 💡 Why Decimal?

IEEE 754 `float` and `double` cannot exactly represent most decimal fractions:

```c
double x = 0.1 + 0.2;
// x = 0.30000000000000004  ← NOT 0.3!
```

With `s21_decimal`:
```c
s21_decimal a, b, result;
s21_from_float_to_decimal(0.1f, &a);
s21_from_float_to_decimal(0.2f, &b);
s21_add(a, b, &result);
// result = exactly 0.3
```

This makes `s21_decimal` ideal for financial calculations, tax computations, and anywhere precision matters.

---

## 🤝 Contributing

Pull requests are welcome! See [CONTRIBUTING.md](CONTRIBUTING.md) for guidelines.

---

## 📜 License

This project is licensed under the MIT License — see the [LICENSE](LICENSE) file for details.
