# Tintinnabuli Arp: contributor instructions

Read [docs/REQUIREMENTS.md](docs/REQUIREMENTS.md) before proposing or implementing a change. It is the canonical source for intent, scope and open decisions.

- Preserve the musical intent: Pärt's tintinnabuli rules played in real time, a tool for composing, not a generator of finished pieces.
- The core (`core/`) has no JUCE and no allocation in `Arp::process`. Every rule change gets a test in `test/`.
- Parameter IDs in `core/include/tinti/params.h` are persisted by hosts: never rename or reuse one; only append choices.
- Keep changes small. Get Davide's agreement before non-obvious architecture, dependency, licence or scope decisions.
- Record evidence per target (Linux CI, macOS build, Ableton on the Mac): what ran, where, and what was not verified.
- No publishing, changing repo visibility or releases without Davide's direction.
