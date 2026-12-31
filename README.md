# Slow Slip • FM-1

Play a fault from three distances at once. A slip in one grain plucks a note. A busy region answers in the bass. The stress across all 120 grains voices a chord. Record four beats of pressure and move the keyboard across the field. The same gesture finds a different path each time.

**[Play Slow Slip in your browser](https://zmichels.github.io/fm1-slow-slip/)** · No FM-1 required. Lower your volume and press **Play** or **Space**. Start **Relay** and hold **R**. Drag knob 1 up to rotate the transect under your finger. Tap **SEL** to see the paths. Browser saves stay in this browser profile.

[Download dev 2](https://github.com/zmichels/fm1-slow-slip/releases/download/dev-2/Slow-Slip-dev2-FM1.zip) · [Install and recover](INSTALL.md) · [Build and credits](COMPONENTS.md)

![Orbit playing the Skip and 3+3+2 patterns on the simulated FM-1](screen.png)
![The same field with stress transfer paths shown in gold](verification/paths.png)

## Start with Orbit

1. Turn MASTER down. Choose **Orbit** with PRESETS and press **PLAY**. Bring the volume up slowly.
2. Hold a key near one end. The white line is the **transect**. Its blue end marks the first key. Orbit mirrors your touch along that line. As it turns, the two pressure points cross different grains.
3. Tap **SEL** on HOME. Gold lines trace stress passing between neighbors. Bright cells are close to slipping. Flashes mark a slip.
4. Tap **REC** and play for four beats. Lift your fingers and listen. Your pressure repeats while the field keeps evolving. Turn HOME K1 to rotate the line or K2 to slide it. Tap REC again to clear.
5. Press **EDIT** and turn K4 through Grain, Domain and Whole. Return to **ALL** for the full mix. A solo also silences new hat hits.

## Find a pulse

From **HOME**, tap **SEQ three times**. Set K1 to **Skip** and K2 to **3+3+2**. The gold row marks hat ticks. The blue row shows where the chord pulses and nearby plucks gather. K3 sets the depth. K4 lets an accent shift by one place on some bars. Tap **SEL** to compare with the patterns bypassed.

| Page | K1 | K2 | K3 | K4 |
| --- | --- | --- | --- | --- |
| HOME | Angle | Shift | Width | Touch |
| ENV | Load | Creep | Link | Heal |
| EDIT | Grain | Domain | Whole | Solo |
| SEQ | BPM | Grid | Swing | Pull |
| SEQ twice | Hat level | Rate | Ghost | Air |
| SEQ three times | Hats | Comp | Depth | Vary |
| ARP | Root | Scale | Span | Gravity |
| LFO | Sweep | Mirror | Pulse | Hits |
| FX | Warmth | Decay | Echo | Space |
| GLO | Seed | Mass | Bass window | Chord window |

**ALGORITHM** changes the sound of all three layers through Slip, Knock, Bloom, Grind, Glass and Chip. On **GLO** it steers stress transfer instead. **SELECT** scrolls pages. **SEL** toggles hats on Hats, bypasses patterns on Groove and shows paths elsewhere.

**PRESETS** starts a fresh field. Try Relay for a stationary line, Creep for space, Rift for bursts or Still to supply all the pressure yourself. A chord can sound even in Still. Changing the seed also clears the gesture loop.

**SAVE** stores one USER recipe that loads on startup. The live field, loop, sound choice, hats and Groove settings stay out of the save. If **SAVE BLOCKED** appears, the storage area contains unrecognized data. Leave it alone. External MIDI notes and clock are ignored. USB carries stereo audio to a computer.

**Unofficial development firmware for the M-VAVE FM-1.** Installation replaces the current instrument and can erase saved work. Back up first. [Tested on one FM-1](INSTALL.md#tested-on-one-fm-1) · [MPL 2.0](LICENSE) · [Checksums](SHA256SUMS)
