# SAM delivery evidence adapter v1

SAM's role is guarded merge and provenance delivery, not engine runtime behavior.

The HopeYouRise consolidation produces a machine-readable provenance manifest and a local validator. The CI workflow validates that every participating repository has a path-backed contribution, that every listed artifact exists in the committed tree, that license/reuse states are explicit, and that native CMake/CTest gates pass.

A GitHub request accepted by an API is not a merge receipt. A merge is complete only after the remote PR state is reconciled and the required branch checks/reviews are satisfied. This project does not bypass GitHub branch protection or use direct force pushes to main.
