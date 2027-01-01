# HopeYouRise Rift Warden engine bridge

HopeYouRise remains the reusable runtime owner. This integration defines only the Reaper-side snapshot and tick-receipt boundary used by Rift Warden. The player anchor and boss coordinates are checked in Q16.16; entity handles must be distinct and generation-bound; fixed stepping must be exactly 60 Hz; engine tick receipts must be consecutive and sequence-monotonic.

The bridge does not implement or copy the engine, renderer, physics solver, input provider or audio backend. It does not prove a native runtime call occurred.