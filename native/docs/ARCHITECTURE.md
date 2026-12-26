# Proposed native architecture

This document is an implementation boundary, not a claim that the features below already exist.

## Components

1. **VST3 host adapter** — JUCE `AudioProcessor`, bus layout, MIDI event handling, host automation, sample-rate/block-size changes, save/restore, and latency/tail reporting. This layer is the only entry point called by the host.
2. **Parameter/state model** — stable parameter IDs, validated ranges, normalized host automation, versioned preset/state serialization, and explicit migration rules. UI and DSP must use the same parameters; a visible control is not added until it changes a real processor parameter.
3. **DSP graph** — typed processors with preallocated state and an explicit user-selected order. Build/reconfigure the graph away from the audio callback and publish changes using a real-time-safe handoff. Do not lock, allocate, perform file/network I/O, or log from `processBlock`.
4. **Editor** — JUCE UI matching the supplied SONIVEX reference: dark hardware-like panels, orange luminous accents, the supplied mascot identity, waveform/pitch displays, and responsive scaling for practical plugin sizes. The screenshot is a layout/style reference; a clean, high-resolution robot source asset has not been found in the repository. Do not substitute a generated or generic character.
5. **Preset library** — versioned, data-driven parameter snapshots with unique values, user favorites, custom save/duplicate/edit, tags, and style-reference disclaimers. Artist names describe production inspiration only; no voice cloning, unauthorized recordings, or claim of official affiliation.
6. **Command operator** — Portuguese-BR intent recognition against a fixed capability registry. Each intent maps to an implemented operation and concrete parameter updates. Responses are operational only (recognized command, module, action, result). Unknown or unavailable commands return “função não disponível”; no generative free-chat or invented execution. Preview changes first, apply atomically, and undo by restoring a captured parameter/state snapshot.
7. **Melody/MIDI subsystem** — deterministic key/scale and rhythm model, seeded variation generation, editable note events, MIDI export, and an audio preview renderer. WAV rendering runs off the audio thread. A piano sample library must have an explicit redistribution license or use a documented synthesis approach.
8. **License adapter** — an isolated HTTPS client using the existing licensing panel's documented contract only. No license database, activation scheme, test-expiry rules, admin role, endpoint, or fallback is invented in this plugin. The current repository contains no licensing-panel source or contract, so this adapter is intentionally not implemented.

## Real-time audio rules

- `processBlock` must be bounded by the host block size and use preallocated buffers/state.
- No mutexes, heap allocation, blocking waits, filesystem calls, HTTP, UI calls, or unbounded loops on the audio thread.
- Smooth automated parameter changes at audio rate or block rate as appropriate; guard denormals and handle NaN/Inf safely.
- All processors must declare latency and tail. A reported latency must match measured behavior; keep host compensation correct.
- Control/UI-to-DSP communication uses atomics or a documented lock-free handoff. Destruction of large DSP graphs must not occur on the audio thread.
- Real-time tests must cover 44.1/48/88.2/96 kHz, variable block sizes, mono/stereo, silence, denormals, automation, transport changes, and repeated enable/bypass.

## Feature integration order

1. Host shell + parameter/state round-trip + audio tests.
2. Gain/mix and low-latency foundational processors; then EQ, gate, de-esser, compressor, saturation, and limiter.
3. Time/modulation effects with correct tail reporting and bypass behavior.
4. Pitch detection and correction only after latency, tracking, and vocal test criteria are established; formant and pitch-shift components need separate quality/latency evaluation.
5. Preset data model and tested parameter maps.
6. Melody note model, playback/preview, MIDI export, and independently rendered WAV.
7. Robot command parser that invokes only capabilities already shipped and testable.
8. Licensing adapter after owner supplies the real panel contract, then revocation and session-security tests.
9. Final visual skin/robot asset integration after a usable high-resolution source asset and its rights are verified.

No stage should expose a control or operator command until that operation is implemented, persisted, and covered by tests.
