Copied 2026-11-12 from C:\VRLab\games\RiftApartVR\Alternate_Eye_Depth_Rebuild_Guide.md (Rift Apart VR, MIT, (c) 2026 scubasteve2365), read only there. Enshrouded's own notes on following it: RE_NOTES.md "Alternate eye, Rift Apart guide".

# Alternate eye with a depth rebuild: how Rift Apart VR does it

From the Rift Apart VR mod (Ratchet & Clank: Rift Apart, Insomniac engine, D3D12, DLSS through Streamline), written 2026-11-12 for other mod agents. The setting is "Clank's Space & Frame Warp, Depth Based", the default for players since 1.2. Source: `C:\VRLab\games\RiftApartVR\mod\src\rebuild.inc` and `mvfix.cpp` (MIT). Full history with every number: `C:\VRLab\games\RiftApartVR\RE_NOTES.md`, from "Build 76" to "DLSS motion vectors in alternate eye".

Your game will differ in where depth lives, how its views are set up and what it renders per view. The method and the order we found things in should carry over.

## What it does

Each game tick draws one eye only, alternating left and right. The eye that was not drawn is rebuilt for the same tick, at its own camera, from depth and colour, so both eyes still show the same moment from the right place. The headset gets two full eyes every frame.

Measured on RigB (RTX 4090, eye 4048x4328): native stereo 10.9 ms per tick, Depth Based 7.7 ms. The rebuild itself costs about 0.7 ms of GPU per frame. Plain alternate eye (no rebuild, the other eye just reprojected by the runtime) saved more GPU, but Ratchet and enemies doubled while moving, so Steve dropped it.

## Build it in this order

1. **Native stereo first, and keep it.** Both eyes from the same tick must work before any of this. It is the default path in the standards, and it is also your test bench: in native you have the real second eye to score the rebuild against (see Testing).
2. **Plain alternate eye.** Find how to skip one eye per tick without breaking the engine. In Rift Apart a flag bit on the eye's view skips it, and the skipped eye gets no camera submit, so its motion vectors keep running from its own last tick. Prove one eye per tick with GPU timers (the second eye's DLSS ends a whole tick after the first). Send the skipped eye to OpenXR with its last image and the pose it was drawn with.
3. **Find depth, motion vectors and the projection.** We took them from DLSS's own inputs, not from guessing render targets:
   - Streamline `slEvaluateFeature` carries `ResourceTag` structs after the viewport. Type 0 depth, 1 motion vectors, 3 input colour, 4 output. Rift Apart: depth R32G8X24_TYPELESS at scene size, motion R16G16_FLOAT, viewport 1 left, 2 right.
   - `slSetConstants` gives camera matrices, `clipToPrevClip`, the motion vector scale and near and far. Rift Apart is infinite reverse Z, so linear depth = near / d (near 0.1).
   - Copy each eye's depth and motion vectors at that eye's DLSS call, on the game's own command list.
   - Consequence: no DLSS, no rebuild. Without DLSS the mod falls back to plain alternate eye. If your game has no DLSS, find depth another way (the game's depth target before post).
4. **Compute both eyes' cameras every tick**, including the one not drawn, so the rebuild targets this tick's pose and the layer submits it.
5. **First rebuild: from the drawn eye.** A compute pass: clear a depth map, forward-splat each depth texel of the drawn eye into the missing eye's view with an atomic max (nearest surface wins), close cracks with a 3x3 search, then for each output pixel fetch the colour from the drawn eye where its depth agrees (we used 7 percent). Measured against the real eye: about 28 to 32 dB against 15 to 19 dB for the unwarped image. This is what 1.0 shipped. Steve saw flicker on lights, glows and shiny things.
6. **The big fix: rebuild each eye from its own last image first** (1.02). The drawn eye sees lights and reflections from a different place, so its colours on shiny or glowing things are wrong for the other eye, and they jump every tick. Each eye's own image, only one tick old, has its own highlights. So:
   - When an eye is drawn, keep its colour, depth, motion vectors and camera (`RbHold`).
   - Rebuild the other eye from its own held image, moved to its camera for this tick.
   - Use the drawn eye only where it sees something clearly nearer, or where the own image has nothing.
   - Last resort: the held image turned to the new view, with no depth.
   - Result in Steve's dark neon city: brightest 2 percent of pixels, mean error 14.7 down to 2.5. Light errors fell about 80 percent standing and turning.
7. **Move the held image for things that move by themselves.** The own image is a tick old, so traffic and characters sit where they were. Take the game's motion vectors, remove the camera part (where the held camera alone would send that pixel), and move each held texel by what is left, scaled to how many ticks ahead you are. Check the sign by flipping it: the wrong sign scored worse (4.80 against 4.19 percent).
8. **Moving things from the drawn eye** (1.04). Where both images see the same surface and the texel moves more than 0.003 x its distance per tick, take it from the drawn eye: current pose and animation. Still things, lights included, stay with the own image. Running, around Ratchet: 3.56 down to 0.27 percent of pixels off.
9. **Gaps and edges** (1.03, 1.05). Fill holes from the background side (radius 8 texels), not from whatever is nearest, or foreground smears into gaps. Depth is at scene size and the output is about twice that, so each output pixel tries the four texels around it and keeps the one whose depth the source image agrees with best. That stops two-pixel stair steps on outlines.
10. **Fix DLSS's motion vectors in alternate eye** (1.06). Each eye's DLSS history is now two ticks old. The camera part of the game's vectors follows that eye's own previous camera, two ticks, correctly. But things that move by themselves carry one tick of movement, because the game stores one previous position per tick, not per view. So DLSS is told moving things moved half as far as they did, and it trails them. Fix: a compute pass right before each eye's DLSS call splits the vectors with `clipToPrevClip` and depth, doubles the object part, and DLSS gets our texture in place of the game's. Ratchet's ears and Clank stopped smearing. Cost about 0.02 ms. Check the matrix convention by turning over still scenery: the right one leaves object movement on under 1 percent of pixels, the wrong one on about 85 percent.

## Testing: how we tuned it without a headset

This is what made it good. Steve's headset time was for comfort and feel; every tuning number came from RigB.

- **Score against the real eye.** Run native stereo, rebuild the right eye from the left (and from its own held previous tick) in a lab mode, and compare it with the real right eye of the same frame. Scores: share of pixels off by more than 24 and 64 levels, the brightest 2 percent (where flicker shows), pixels on outlines, a box around the player. Tool: `tools\rb_order.py`.
- **Paired tests.** Resolve the same frame twice, current settings and candidate settings, both scored against the real eye. Identical settings must score exactly 0; check that first. This removes scene noise. Shot-to-shot scores lied to us more than once (a "worse" result in 4 rounds became "better" in 6). Tool: `tools\rb_pair.py`.
- **Source view.** A lab mode tints each rebuilt pixel by where it came from: own image, drawn eye for moving, drawn eye because nearer, nothing valid, background fill, last resort. It shows at a glance where a method fails. Tool: `tools\rb_sources.py`.
- **GPU-side counters.** Count bad pixels in the shader and read them back frames later, instead of screenshots. Our screenshot readback at Present made fake "bad frames" (1 in 8 while moving); without it the real rate was 0.2 percent.
- **Test where it fails.** Daylight looked fine. Steve's dark neon city with many lamps is where the flicker was. Use his saves (fetch them from RigA) and test standing, turning, running and jumping separately.
- **Turn off motion blur and film grain** for any comparison: blur made one-tick-old images look far off. Also chromatic aberration and vignette.
- **Only then the headset.** Send Steve one change at a time, with what to look at and where.

## Traps we hit

- Depth formats like R32G8X24_TYPELESS take no linear filter: read by nearest texel. Copy depth with the depth flag set.
- Resource states: we once made a barrier from a state to itself, which removed the device (0x887A0001). Track each resource's real state at the point you copy it.
- Compute `numthreads` product must be 1024 or less. Root constants are capped at 64 dwords: we moved constants to an upload ring with a root CBV. MSVC has a 16 KB limit on one string literal, so a long HLSL source in the C++ file needs splitting.
- A DLSS scene size forced far from the game's own DLSS mode silently stops DLSS running in the eyes, with no error. Leave the game's own DLSS menu in charge.
- SteamVR's per-app Throttling on Auto held RigA at half rate and made every mode look the same. Set Limit at the headset's rate before measuring anything.
- The camera often repeats between ticks; an "off by one camera" theory cost us time. Log the camera with each held image and check.

## What is still not perfect

- Animated effects (smoke, sparks, blinking signs, holograms) show their previous frame in the rebuilt eye, so they can look slightly out of step between the eyes.
- A glow with no depth right in front of the camera (a rift crack while running) shifts by a tick.
- On rare frames the own image is unusable and it falls back to the drawn eye, so a light can jump once.

## Reference mods

OFXR-BRIDGE's OSR (GPL-3.0) was read for ideas only, not copied. It could not simply be switched on for this D3D12 game: its alternate eye path needs D3D11 interop and a token stamped into DLSS output. Luke Ross's AER is the plain alternate eye idea this grew out of.
