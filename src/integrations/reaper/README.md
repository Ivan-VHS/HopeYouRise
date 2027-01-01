# Reaper integration

Reaper owns language-level scene meaning, mathematical contracts, camera/projection logic, render-intent validation, pipeline and asset metadata, deterministic gameplay policy and tooling.

The copied modules under stdlib/, applications/ and games/ are a pinned source snapshot. They define and validate policy; they do not compile GPU shaders, read files, decompress assets, execute DMA, open a window or submit a GPU queue.

Run the matching Reaper tests in a checkout with the pinned Reaper runtime:

~~~sh
python -m unittest integrations.reaper.tests.test_hope_you_rise -v
python -m unittest integrations.reaper.tests.test_hope_you_rise_pipeline -v
~~~

Paths in this repository are source-preserving imports; test invocation may need Reaper's own module root because the reference interpreter and compiler runtime remain owned by Reaper.


## Unified Reaper provider ABI v1

The `hyr/provider_v1.rpr` module describes the versioned Reaper provider operations for world creation, deterministic stepping, snapshots, replay reconstruction, CPU rendering, input, assets, combat and scene serialization. The machine-readable contract is `hyr/provider.v1.json`; the C17 host entry point is `reaper_repository_call_v1`. This is a contract-only registration until a trusted native callback is linked and passes the Reaper ABI, effect-grant, resource-bound and runtime conformance gates. Reaper does not copy or replace the HopeYouRise engine implementation.
