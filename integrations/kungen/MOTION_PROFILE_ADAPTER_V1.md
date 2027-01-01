# Kungen motion-profile adapter v1

Kungen contributes a structured movement vocabulary for authoring game animation profiles: stance, guard, advance/retreat, distance transitions, turning, entry/exit, attack preparation and recovery. The adapter transfers motion description, not school governance, ranking or instructor claims into the engine.

A profile is descriptive input for an animation-authoring tool. It cannot create a hitbox, apply damage or mutate the authoritative simulation. Frame timing is quantized to the target simulation tick and must be reviewed by the consuming game's animation/combat owners.

The schema deliberately separates action label, phase, locomotion intent, contact intent, duration and authored asset reference. Empty/ambiguous asset references are rejected.
