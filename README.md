# SONIVEX — Ultimate Vocal Suite

Native Windows/FL Studio VST3 development in C++ with JUCE. This repository is the SONIVEX project—not the Virtual Studio project.

## Current status

**Incremental native development build; not a finished product.** The source now contains host-automatable EQ, noise gate, compressor, saturation, feedback delay, reverb and soft clipping, saved DAW state, peak meters, and a local command operator with preview/apply/undo for supported controls. These changes have not yet been compiled in this environment, and the operator is a deterministic local parser—not an AI service.

AutoTune pitch correction, the artist/preset library, vocal/ad-lib generation, harmonies, melody generation/export, the requested exact visual reproduction and mascot, and the external licensing-panel connection remain unimplemented. No Windows VST3, installer, FL Studio validation, or production-ready result is claimed.

See [native/README.md](native/README.md) and [native/docs/STATUS-AND-VALIDATION.md](native/docs/STATUS-AND-VALIDATION.md) for the exact implemented scope, blockers, and pending tests.
