# Expression template optimisation ideas

Possible optimisations for the real valued expression templates that came up while working on other parts of the
library, collected here so they can be evaluated later. Each entry says what was observed, how, and what has not been
checked yet. Nothing here is implemented for the real valued expressions.

## Pointer reloads in the SIMD assign loops

**Observation.** In the SIMD loops of `VctrBase::assignExpressionTemplate*`, the compiler reloads the data pointer of
every source container from memory in every iteration instead of keeping it in a register.

**Cause.** Expressions hold lvalue sources by reference (`SrcType = const Vector<float>&`) and the expression itself is
passed to the assign loop as `const Expression&`. The SIMD stores (`_mm256_storeu_ps` etc.) write through a `may_alias`
type, so the compiler must assume that every store may modify the expression object or the referenced containers, and
with them the data pointers it reads.

**Evidence.** `d = a * b + c` with four `vctr::Vector<float>` (GCC 15.2 and Clang 21, `-O3 -DNDEBUG`, x64 AVX loop):
each iteration performs 3 vector loads but 6 additional scalar loads to fetch the data pointers, two levels deep
(expression → container reference → data pointer). With `vctr::Span` sources the reloads are one level deep.

The same effect was measured for split-complex expressions (Haswell i5-4570S): copying the expression into a local
variable inside the assign loop removed the reloads and made `d = a * b` on in-cache split-complex vectors about 1.5×
faster. That only works if the expression holds its sources by value; nested sources held by reference are still
reloaded. The split-complex expressions in `include/vctr/Expressions/SplitComplex/` were rewritten with the approach
below, which brought `d = a * b` and `d += a * b` within 0–20% of hand-written intrinsics for in-cache sizes of 256 to
1024 elements (previously 2.5× resp. 3.3× slower); the remaining gap at small sizes is the per-call overhead.

**Idea.** Capture container sources by value as a lightweight view (data pointer and, for a dynamic extent, the size)
instead of a reference to the container, store chained expressions by value, and copy the expression into a local
variable at the start of each assign loop. This is the approach chosen for the split-complex expressions.

**To evaluate.**
- Benchmark real valued expressions of different depths, in-cache and memory bound sizes.
- Semantic change: an expression would capture the data pointer when it is built, so a container that reallocates
  between building and evaluating an expression would leave it dangling. Expressions are usually evaluated right away.
- Interaction with `getStorageInfo()` (alignment info), `isNotAliased()`, `evalNextVectorOpInExpressionChain()`,
  `reduce*RegisterWise()` and expressions that own a container.
- Whether `__restrict` on the destination pointer in the assign loops would be a smaller alternative.

## Fused multiply-add for composed expressions

**Observation.** `a * b + c` is evaluated as `AddVectors<MultiplyVectors<…>, …>` with a separate multiply and add.
Whether the two get contracted into an FMA depends on the compiler: GCC 15 contracts them, Clang 21 does not, MSVC
never does. Only the explicit `vctr::multiplyAccumulate (a, b, c)` guarantees an FMA, and the `operator+=` special case
in `VctrBase` only covers the IPP and Apple Accelerate path for container sources.

**Idea.** Let `AddVectors` / `SubtractVectors` detect a multiplication source and evaluate it with a fused SIMD
function, for example through an optional `getAVXAccumulated (i, acc)` member on multiplication expressions.

**To evaluate.** Results change slightly with FMA (no intermediate rounding), so SIMD and scalar results could differ
more than today. Check whether that is acceptable for all element types.
