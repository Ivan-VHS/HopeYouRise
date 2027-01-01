# Builder-UPT reproducible build profile v1

Builder-UPT contributes the build-planning and artifact-receipt role. The engine's native build is a deterministic CMake graph with explicit test targets. A release profile records compiler identity, CMake version, target platform, configuration, sanitizer mode, exact commands, expected outputs and SHA-256 hashes.

Build planning is not build execution. Commands must be reviewed and explicitly approved by the local operator. Artifact receipts must be generated after the build and rechecked against the produced files; an expected file name alone is not release evidence.
