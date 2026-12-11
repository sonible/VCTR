# Test matchers hold their references by reference

Some Catch2 matchers in `test/include/vctr_test_utils/Matchers/` store the reference value or reference vectors they
were constructed with as references. If a matcher is built from a temporary and stored in a variable, it reads freed
memory when it is matched later. Nothing is fixed yet.

## Affected matchers

| Matcher | Member | File |
| --- | --- | --- |
| `vctr::AllElementsEqualTo` | `const ElementType& reference` | `AllElementsEqualTo.h` |
| `vctr::EqualsTransformedBy` (all overloads) | `const ReferenceVec& reference`, `referenceA`/`referenceB`, `referenceVec` | `EqualsTransformedBy.h` |
| `vctr::EqualsMappedBy` | `std::tuple<const ReferenceVecs&...> references` | `EqualsTransformedBy.h` |

`vctr::Equals` is not affected, it stores `ReferenceVec reference` by value.

## When it goes wrong

Used inline, which is how all current tests use them, the matchers are fine: Catch2 builds and evaluates the match
expression, including `describe()` on failure, within one full expression, so the temporaries are still alive.

Storing the matcher first is a use after scope:

```cpp
vctr::Vector<float> v (4, 1.0f);
auto m = vctr::AllElementsEqualTo (1.0f);   // the temporary 1.0f dies at the end of this line
REQUIRE_THAT (v, m);                        // reads it

vctr::Vector<float> w { 2.0f, 4.0f };
auto n = vctr::EqualsMappedBy ([] (float x) { return 2.0f * x; }, vctr::Vector { 1.0f, 2.0f }); // temporary vector
REQUIRE_THAT (w, n);                        // reads the destroyed vector
```

**Evidence.** Both cases above, compiled with Apple Clang (`-std=c++20 -O0 -fsanitize=address`) against Catch2 3.7.0,
report `AddressSanitizer: stack-use-after-scope`; the `AllElementsEqualTo` test case also fails its assertion. The same
matchers used inline inside `REQUIRE_THAT` / `CHECK_THAT` (including a failing check, which calls `describe()`) run
without ASan errors. Not checked: GCC, MSVC, optimised builds, where the outcome of the read is arbitrary.

Storing a matcher is a plausible pattern, e.g. to reuse one matcher for several channels or to combine matchers with
`&&` / `||` across several lines. pago-modules now points users to these matchers as the replacement for its legacy
vector matchers, so they will be used more widely.

## Possible fix

- `AllElementsEqualTo`: store `const ElementType reference` by value. It is a scalar, so a copy costs nothing.
- `EqualsTransformedBy` and `EqualsMappedBy`: store the reference vectors by value as well, like `Equals` does. To keep
  lvalue references to large vectors cheap, the deduced type could be a `vctr::Span` for lvalues and an owning
  `vctr::Vector` for rvalues, or the factory functions could take the vectors by forwarding reference and decay rvalues
  into owned copies.
- Add a test in `test/TestCases/` that stores each matcher in a variable before matching, and run it under ASan.
