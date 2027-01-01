# HopeYouRise portfolio archive

This repository is the canonical packaging root for a unified source archive of the Ivan-VHS portfolio around the HopeYouRise engine. The ZIP preserves the HopeYouRise repository at its root and places the 12 other current GitHub repositories under HopeYouRise/portfolio/<project>/.

## Included source set

The source list is maintained in provenance/source-repositories.v1.json. It contains Pytyliki, Reaper, OPlague, VentuSample, Duck (upstream GitHub slug: DAK), Kaskad, SAM, Kungen, Potreby, DIND, Noi and Builder-UPT. The current HopeYouRise checkout is the 13th portfolio repository and is stored at the archive root.

Each repository is cloned from its current GitHub default branch. The generated build manifest records the exact branch and commit SHA for each source. Git metadata is not copied into the ZIP; this is a reproducible source snapshot, not a mirror of all historical branches, tags, commits, pull requests or deleted repositories. Git submodules are initialized recursively and Git LFS content is pulled when the runner provides Git LFS.

## Chat knowledge

CHAT_DEVELOPMENT_CATALOG.md records the project directions, naming rules, architecture notes, engineering standards and creative workstreams visible in the available conversation context. It is not a raw export of every historical conversation or attachment. Items are explicitly distinguished from implemented source.

## Portfolio integrity gate

Before packaging, the builder checks:

- the source registry contains 12 unique external repositories and safe archive paths;
- Reaper's portfolio-work-order.json lists the full 13-repository portfolio exactly once;
- every work-order contribution has a meaningful description, a supported status and at least one deliverable;
- every declared work-order deliverable exists in the matching repository snapshot;
- each of the 12 source repositories has a matching .portfolio/task.json record for the work-order task and its own deliverables exist;
- no LFS pointer is silently packaged in place of its declared file contents.

A failed validation stops the archive build. The ZIP contains the original project trees without flattening names, replacing license files or changing source files. Build/cache directories and Git metadata are excluded; tracked project assets and nested archives are retained.

## Build locally

Requirements: Python 3.10+, Git with submodule support, and Git LFS for repositories that use LFS.

\`\`\`bash
python scripts/build_portfolio_archive.py --validate-only
python scripts/build_portfolio_archive.py --output dist/HopeYouRise-Portfolio.zip
python -m zipfile -t dist/HopeYouRise-Portfolio.zip
\`\`\`

The builder writes a ZIP, a SHA-256 sidecar and an in-archive file-level integrity manifest.

## Build on GitHub

The workflow .github/workflows/build-portfolio-archive.yml runs on pushes to main or the archive branch and can also be started manually from GitHub Actions. It uploads the finished ZIP and its SHA-256 file as the HopeYouRise-Portfolio artifact. Download the artifact from the workflow run's Artifacts section.

## Licensing and source boundaries

The HopeYouRise root license applies to files owned by this repository only. Every nested source repository keeps its own LICENSE, third-party notices and source-level attribution. This archive does not grant additional rights or relicense third-party materials. Review each nested project's license before redistributing that project's files separately.

## Verification scope

A successfully created ZIP proves archive integrity and source-manifest consistency. It does not prove that every nested project builds on the current runner, that external devices/providers are available, or that future roadmap items are implemented. The HopeYouRise C17 CI remains a separate build/test gate; the archive workflow records packaging evidence only.
