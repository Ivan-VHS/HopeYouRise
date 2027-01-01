# Kaskad numerical conformance adapter v1

Kaskad contributes an independent numerical-oracle role. HYR consumes its ideas as test vectors and boundary checks, not as a replacement for the engine's canonical arithmetic.

## Conformance targets

- Q16.16 add/subtract/multiply/divide overflow boundaries.
- Signed rounding and negative-value behavior.
- Vector dot/cross and matrix transform ordering.
- AABB touching-vs-overlap edge policy.
- Stable pair ordering and replay digest repeatability.

A Kaskad result is an oracle fixture for the exact tested finite input domain. It is not a proof of an unrestricted mathematical theorem, and a hash match is not cryptographic authenticity.

The fixture file uses decimal integers and explicit expected values so it can be consumed without floating point. Extend it only with reproducible inputs, algorithm version and source note.
