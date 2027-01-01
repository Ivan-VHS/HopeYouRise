# HopeYouRise full-source portfolio archive

The canonical archive is one portable source tree rooted at HopeYouRise/. It contains the complete current working tree of HopeYouRise and full current source snapshots of all 12 companion repositories under portfolio/<project>/.

## Included projects

The archive contains 13 distinct source trees:

- HopeYouRise — C17 runtime, Zig conformance layer, C# / Avalonia Studio, Reaper integration snapshots, native tests, architecture and product documentation.
- Pytyliki, Reaper, OPlague, VentuSample, Duck (upstream repository slug DAK), Kaskad, SAM, Kungen, Potreby, DIND, Noi and Builder-UPT — their complete current main-branch working trees.

Project trees stay separated by directory. Nothing is flattened into one source namespace. Python, C, C++, C#, Reaper, Rust, Zig, JavaScript, media and game-asset content are retained in their owning project. Only Git object databases and generated build/cache directories are excluded.

## Source provenance

provenance/source-repositories.v1.json maps upstream repositories to archive directories and ownership roles. provenance/PORTFOLIO_BUNDLE_INPUTS_V1.tsv pins the exact main branch commit for each companion source. The generated provenance/PORTFOLIO_SOURCE_COMMITS.json records the root and companion commits.

The packager requires each pinned SHA to match the fetched main tip. If a companion repository advances after the SHA was recorded, packaging fails closed. Refresh the pinned TSV and rebuild rather than mixing revisions. SHA-1 and SHA-256 repositories are initialized using their matching Git object format.

Git history, alternate branches, tags, PR metadata and deleted/unavailable repositories are not embedded. Each snapshot is the complete working tree at its recorded commit, including initialized recursive submodules and available Git LFS objects.

## 13-repository integrity gate

Before creating the ZIP, scripts/build_portfolio_bundle.py validates:

1. The source registry and pinned input list cover exactly 12 companion repositories.
2. Reaper's portfolio-work-order.json lists exactly the 13 portfolio repositories, with one unique row per repository.
3. Every row has a substantive contribution, evidence, a supported status and at least one deliverable.
4. Every local .portfolio/task.json matches the canonical task ID, repository, status and exact deliverable set.
5. Every declared deliverable exists in the exact pinned source snapshot.
6. Every source tree has no broken or escaping symlinks and no unresolved Git LFS pointer is silently included.
7. The ZIP passes its internal CRC test and the external SHA-256 sidecar matches the final archive bytes.

Any failed invariant aborts packaging. The ZIP contains root and companion project licence/notice files unchanged. The root HopeYouRise licence is not applied to companion source code.

## Build locally

Requirements: Python 3.10+, Git with SHA-256 object-format support, Git submodule support, Git LFS and enough free disk space for the 13 source trees and the ZIP.

~~~sh
python3 scripts/build_portfolio_bundle.py --validate-only
python3 scripts/build_portfolio_bundle.py --output dist/HopeYouRise-Portfolio.zip
python3 -m zipfile -t dist/HopeYouRise-Portfolio.zip
sha256sum -c dist/HopeYouRise-Portfolio.zip.sha256
~~~

The shell entry point is scripts/build_portfolio_bundle.sh.

## Build on GitHub

The Build HopeYouRise full-source portfolio workflow runs after relevant main-branch changes or through workflow_dispatch. It builds and tests the C17 runtime, Zig conformance and .NET editor, then uploads the ZIP and SHA-256 sidecar as the HopeYouRise-Full-Portfolio artifact.

## Licensing

The HopeYouRise root license applies only to HopeYouRise-owned files. Every companion snapshot retains its own LICENSE, LICENSE.rpr, COPYING and third-party notices. The archive does not grant additional rights or relicense companion materials under the HopeYouRise license.

## Verification boundary

A successful build proves the identity of all 13 source snapshots, agreement between the 13-row work order and local task manifests, file-level integrity and ZIP checksum integrity. It does not prove that every companion repository builds under one toolchain, that host devices/providers are available, or that roadmap work is complete. Native HopeYouRise, Zig and .NET test outcomes remain separate and are shown in the same GitHub Actions run.
