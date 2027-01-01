# Pytyliki native boundary

Pytyliki contributes a C11-native validation leaf for HYR-facing scene/pipeline/asset-stream descriptors and a separate fixed-capacity 2D physics module.

The ABI is deliberately validation-only: it rechecks dimensions, generations, array overlap, package ranges and streaming order. It owns no DAK world, file handle, device, GPU command queue or OS privilege. The 2D physics module is optional; HYR's scalar C17 path remains the portable baseline.

The imported source retains the upstream MIT license at provenance/licenses/PYTYLIKI-MIT.txt.
