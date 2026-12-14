# Experimental FM-1 LIVE and conservative audio

Base e4c7f388d94a34e469c119f61b7d48e4e8e87f85; local Anti-Gravity binary and sketch unavailable. Preserves boot/OTA changes. Hardware PCM ceiling 1/8 full scale (-18 dBFS) is mitigation only; not root-cause diagnosis or speaker guarantee. No flash/release until CI and low-volume physical checks pass.

LIVE after ABOUT: 2x2 groups, P1–P4 relative faders for assigned channels; OCT-/+ or note keys 13–16 select slot; note keys 1–8 toggle membership; keys 9–12 toggle group mute. Groups can overlap and edit real channel levels. Membership is session-only. RAND: note keys 1–8 select channel, P2 sets amount, key 9 applies; existing button mappings retained. No change to save format. Unit tests added but not yet validated. Verify DMA/codec, underruns, all channels at max and actual device behavior. No release deployment.
