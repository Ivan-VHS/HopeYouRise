# HopeYouRise portfolio bundle

This bundle contains the complete HopeYouRise engine repository (C17 runtime plus the Zig 0.17.1 native conformance module) and one task-specific, role-fit contribution from each connected companion repository. The full source repositories remain independent projects and are not copied wholesale into this archive.

## Included

- HopeYouRise source, tests, architecture and release documentation.
- Zig conformance source and tests, pinned compiler version, and dedicated CI workflow.
- The Reaper portfolio work order and one contribution artifact from each of the other 11 companion repositories.
- Each companion repository's local portfolio task record and, when present, its LICENSE file.
- A build receipt and SHA-256 file inventory.

## Language policy

The native HopeYouRise build path uses C17 and Zig 0.17.1. Python source files, bytecode, notebooks, Python package metadata, virtual environments and Python-only caches are excluded from this archive. This does not delete or modify Python tools in the independent source repositories.

## Rebuild

From the repository root, run:

```sh
scripts/build_portfolio_bundle.sh
```

The script clones only the public source repositories needed to retrieve the listed artifacts, using sparse checkout. It writes a ZIP and its SHA-256 sidecar into `dist/`. GitHub Actions runs the same script and publishes the ZIP as a workflow artifact.

## Verification boundary

The bundle is assembled from the repository's current checked-out commit and the current default branches of the companion repositories. The receipt records the source commit for each fetched companion. A generated archive is not considered release-verified until the C17 workflow, Zig conformance workflow and Reaper portfolio gate pass.
