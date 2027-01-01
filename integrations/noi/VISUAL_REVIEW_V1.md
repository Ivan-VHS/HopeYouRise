# Noi visual-review adapter v1

Noi contributes an offline media-inspection and visual-review role. The engine/game build can publish image or video evidence with a manifest that identifies the tested build, scene, camera, resolution, frame/tick, device scale, expected reference and review status.

The manifest is data-only. It does not load arbitrary media plug-ins, execute scripts or mutate game assets. Missing evidence is recorded as missing, not treated as a visual pass.
