# Contributing to s21_decimal

Thank you for your interest in contributing! Here's how to get started.

## Getting Started

1. **Fork** the repository and clone your fork locally.
2. Create a feature branch:
   ```bash
   git checkout -b feature/your-feature-name
   ```
3. Make your changes.
4. Run the tests:
   ```bash
   cd src && make test
   ```
5. Open a **Pull Request** with a clear description of what you changed and why.

## Code Style

This project follows the [Google C++ Style Guide](https://google.github.io/styleguide/cppguide.html) adapted for C.

- Use `snake_case` for all function and variable names.
- Use the `s21_` prefix for all public API functions.
- Keep each function focused on a single concern.
- Add comments explaining the "why" for complex bit-manipulation steps.

## Testing Requirements

- All new functions or branches must be covered by unit tests (Check framework).
- Target ≥ 80% line coverage per function (verify with `make gcov_report`).
- Always test boundary values: `s21_DECIMAL_MAX`, `s21_DECIMAL_MIN`, zero, negative zero, and numbers near overflow/underflow.
- Verify rounding behaviour (especially banker's rounding) matches .NET `System.Decimal`.

## Reporting Issues

If you find a bug:
1. Check that it hasn't already been reported in [Issues](../../issues).
2. Open a new issue with:
   - Input values (as hex `bits[4]` arrays if relevant)
   - Expected vs actual result
   - Your OS and compiler version

## License

By contributing, you agree that your contributions will be licensed under the MIT License.
