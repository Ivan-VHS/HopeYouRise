# HopeYouRise — complete portfolio source bundle

The archive root contains HopeYouRise. This folder contains full source snapshots of all 12 companion projects, each in an independent directory:

- Pytyliki
- Reaper
- OPlague
- VentuSample
- Duck (upstream repository slug: DAK)
- Kaskad
- SAM
- Kungen
- Potreby
- DIND
- Noi
- Builder-UPT

Each source snapshot preserves the project's complete current working tree, including native languages, code, tests, documentation, assets, project manifests, licences, legal notices and recursive submodule/LFS content when present. Git history and generated build/cache folders are excluded. No project source language is removed.

Exact pinned commits and upstream URLs are recorded in provenance/PORTFOLIO_SOURCE_COMMITS.json and provenance/PORTFOLIO_BUNDLE_INPUTS_V1.tsv. The archive build checks all 13 rows and local task manifests against Reaper's canonical portfolio work order.

See docs/PORTFOLIO_ARCHIVE.md for the complete build and verification contract. Continue development and access full Git history through the original GitHub repositories in provenance/source-repositories.v1.json.
