# Reaper integration

Reaper owns language-level scene meaning, mathematical contracts, camera/projection logic, render-intent validation, pipeline and asset metadata, deterministic gameplay policy and tooling.

The copied modules under stdlib/, applications/ and games/ are a pinned source snapshot. They define and validate policy; they do not compile GPU shaders, read files, decompress assets, execute DMA, open a window or submit a GPU queue.

Run the matching Reaper tests in a checkout with the pinned Reaper runtime:

~~~sh
python -m unittest integrations.reaper.tests.test_hope_you_rise -v
python -m unittest integrations.reaper.tests.test_hope_you_rise_pipeline -v
~~~

Paths in this repository are source-preserving imports; test invocation may need Reaper's own module root because the reference interpreter and compiler runtime remain owned by Reaper.


## Native provider ABI v1

A separate native adapter now exports `rpr_hope_you_rise_provider_v1` from the `hyr_reaper_provider` shared library. The public provider SDK snapshot is pinned at `include/reaper/ecosystem_provider.h` (upstream Reaper revision `764e55abb147e83352ce6a65842901ffb89008c1`). The adapter calls the real C17 HYR runtime; it does not duplicate engine behavior in Reaper source snapshots.

See `docs/integrations/REAPER_NATIVE_PROVIDER_V1.md` for the command protocol, ownership, build and test steps. The module is implemented and tested in this repository branch, but still needs the Reaper module loader and pair-level runtime verification before it can be marked registered.
