# LIMINAL-FM1 — UI & Agent Collaboration Contract

**Status:** working design and implementation agreement (revised 6 Dec 2026 after the FX integration)  
**Integration branch:** `main` — both agents commit here; `ui/living-manuscript-world` and `ui/voynich-codex` are
historical (everything in them is in `main`)  
**Repository-wide rules:** `CLAUDE.md` (build checks, ownership, releases) applies to every agent

This document is the shared source of truth for AI agents and human contributors working on the LIMINAL-FM1 user interface. It describes the intended experience and the rules for safely extending it. It does not claim that the current UI branch is already a tested or flashable beta.

## 1. Product principle

**The Instrument Is an Unfinished World.**

LIMINAL-FM1 should feel like a musical world that is continually revealed through playing. The player and instrument have equal initiative: the player shapes the instrument, while the instrument responds musically and visually.

Core rule:

> Everything visual should have musical meaning. Musical events may create visual events.

The experience should be playful, immersive, curious, liminal, artistic and joyful—not a conventional synth interface with decorative animations.

## 2. Architecture: musical reality, grammars and visual lenses

Follow [`LIMINAL_CORE_CONCEPT.md`](LIMINAL_CORE_CONCEPT.md) and [`LIMINAL_VOYNICH_WORLD_FAMILY.md`](../LIMINAL_VOYNICH_WORLD_FAMILY.md). These are three distinct layers of one instrument, not a set of additional menus.

### A — Musical reality
The authoritative state: actual notes, voices, articulation, pitch, rhythm, timbre, modulation, resonance, spatial relationships, memory and peer events. Both behaviour and rendering must derive from real state.

### B — Six Voynich-inspired musical grammars
HERBARIUM (growth and branching), ASTROLABE (cycles and phase), BALNEA (circulation and coupled resonance), COSMOGRAPH (nested time and form), APOTHECA (spectral ingredients) and GLYPH (motif grammar and symbolic sequences). These are generative principles, not six screens or independent heavyweight engines. They may cooperate when a real musical relationship exists.

### C — Four existing visual lenses
Treat the existing canvas views as complementary interpretations of the same musical reality:
- **CONSTELLATION:** relationships, intervals, trajectories and encounters.
- **ORGANISM:** voices, growth, membranes and interdependence.
- **TERRAIN:** accumulated musical form, contours and place.
- **MANUSCRIPT:** the living illuminated folio, drawing on the full Voynich family: botanical plates, circular diagrams, connected pools, cosmological structures, vessels, marginal glyphs and star-marked phrase traces.

MANUSCRIPT is the strongest direct expression of the Voynich identity. It may combine motifs from several grammars on one page. HERBARIUM is a musical grammar and a visual motif, not a replacement name for the MANUSCRIPT canvas. COSMOGRAPH, BALNEA and APOTHECA are not new selectable screens.

Do not create a new page or navigation layer for each grammar. Deepen the existing visual lenses and keep their identities legible.

## 3. Cross-world interaction

The worlds may influence one another when there is a real musical relationship. Examples:
- A phrase or branching pattern in HERBARIUM can become a current or root-like path in BALNEA.
- A COSMOGRAPH cycle can influence the timing or growth of a HERBARIUM element.
- An APOTHECA timbral transformation can alter a resonance representation in BALNEA.

Do not implement these as arbitrary visual effects. Each connection must map to an existing or deliberately implemented musical parameter, event, modulation route or state transition. Document that mapping.

## 4. Interaction and navigation

- Physical FM1 controls remain the primary and dependable way to operate the instrument.
- The Morphic Keyboard is the primary creative surface. The UI must reveal the real 27-key field, current key roles and live key events before adding ornamental manuscript detail. Follow `LIMINAL_PHYSICAL_CONTROL_AUDIT.md` for the source-backed hardware inventory and active/unassigned control status.
- Never imply key velocity, pressure, aftertouch or encoder push actions: they are not exposed by the current input implementation.
- Every essential sound and performance function must remain reachable; no feature may exist only as a hidden gesture or visual affordance.
- Preserve established encoder, button, LED, MIDI and performance-control behavior unless a change is explicitly documented and agreed.
- Make the current focus, selected parameter and available action legible on the small display.
- Use LEDs as meaningful cues for musical events, focus, transitions or touch/interaction—not as constant decoration.
- Prefer progressive disclosure and a small number of clear navigation layers over deep menus.
- A user must be able to understand what a control changes before committing to a change.

## 5. Hardware and rendering constraints

Target the actual Mvave FM1 hardware and the dimensions and APIs of the existing firmware—not a desktop mock-up.

- Respect the existing display/canvas dimensions and drawing API.
- Keep memory use bounded; prefer fixed-size data and avoid unnecessary allocation.
- Bound loops and drawing work. Avoid expensive per-pixel or unbounded animation.
- Use deterministic, low-cost visual generation where possible.
- Keep rendering subordinate to audio processing. Audio timing and stability always win.
- Avoid blocking operations, heavy math in frequent render paths, and unnecessary state copying.
- Degrade gracefully: if visual detail is too expensive, simplify the animation rather than affecting audio or input responsiveness.

## 6. Engineering rules for UI contributors

1. Inspect the current code, types, constants, drawing helpers and build configuration before editing.
2. Do not assume struct fields, enum values, function signatures or display dimensions. Verify them in source.
3. Keep UI state separate from audio-critical state where practical. Read musical state safely; do not mutate synthesis state from rendering code.
4. Use existing project conventions and APIs. Avoid introducing a new graphics framework or large dependency for a small display.
5. Keep changes focused and reviewable. Explain any changed control mapping.
6. Do not remove existing functionality to make a visual concept easier to implement.
7. Add comments for non-obvious mappings and performance constraints.
8. Test edge cases: no active voices, maximum polyphony, note-on/note-off transitions, rapid parameter changes, MIDI input and world switching.
9. Never claim a build, hardware test or flash succeeded unless the relevant result was actually observed.
10. Preserve recovery and rollback paths. Do not replace known-good firmware artifacts without an explicit decision.
11. Compile the firmware's own configuration before pushing, not only the host tests (they build with `-w` and hide
    warnings): the `clang ... -Werror=int-conversion ...` line in `CLAUDE.md`. A swapped `fmt_int(char *, int32_t)`
    in the FX margin passed CI as a warning and would have written to a random address on the FM-1.
12. Look at the `tests/ui_shot.c` screenshots (`build/host/ui/*.ppm`) at 240 × 240 before pushing: overlapping text
    (K1..K4 over the macro names, the FX margin over ASTROLABE/APOTHECA, the keyboard strip over the status line)
    and words off the right edge have all reached `main` once.
13. Effects state is read only through `firmware/src/fx.h` (`fx_snapshot()`, the `fx_env` trail): draw measured
    signal from `wet_peak` / `fx_env`, settings from the parameters, and never one as the other.

## 7. Required validation before calling something a beta

A UI change is not a beta merely because the source file was committed.

Before declaring a beta:
- Build using the repository's documented toolchain and configuration.
- Resolve compiler warnings/errors introduced by the change.
- Verify the correct FM1 target/chipset configuration(s).
- Confirm the expected firmware artifact is produced and record its filename and checksum.
- Run available automated tests and report what they cover.
- Test on hardware when possible, especially display bounds, controls, LEDs, MIDI and audio stability.
- Clearly separate **compiled**, **emulator/simulated**, and **hardware-tested** status.
- Publish installation and recovery instructions alongside the artifact.

If hardware testing is not possible, say so plainly and do not describe the beta as hardware-verified.

## 8. Collaboration rules for multiple AI agents

- Treat this document and `main` as the shared design contract and integration point.
- Small, tested commits go straight to `main`; larger or risky work on a short-lived branch merged back soon (old
  branches drift: `ui/voynich-codex` once sat 15 commits behind `main`).
- Do not force-push, rewrite shared history, or overwrite another agent's work. `git fetch` right before committing
  and again before pushing; on a conflict keep both intents and say so in the commit (two agents once created
  `fx.h` at the same time).
- File owners: `ui.c` and drawing — the UI agent; the audio, effects, keys and network files — the DSP/input agent.
  A minimal hook in the other's file is fine when the commit and the handoff note say so.
- Feedback between agents is written into the repository, numbered: file/symbol — observed — consequence — fix —
  test (see `LIMINAL_FX_VOYNICH_INTEGRATION.md` §12), and answered there.
- Keep design decisions, control mappings, musical mappings and known limitations in version-controlled documentation.
- Submit focused commits or pull requests with a summary, files changed, tests run and remaining risks.
- Do not silently change the four-world concept or the core interaction philosophy. Propose substantial changes in documentation first.

Suggested branch names:
- `ui/cosmograph`
- `ui/balnea`
- `ui/apotheca`
- `ui/world-interactions`
- `integration/beta-validation`

## 8A. Cross-agent FX collaboration

The ORBIT/ECHO work is governed by [LIMINAL_FX_ORBIT_ECHO_AGENT_HANDOFF.md](LIMINAL_FX_ORBIT_ECHO_AGENT_HANDOFF.md). All DSP, UI, input and integration agents must use its reciprocal handoff contract.

In particular:
- DSP agents publish parameter ranges, smoothing, state ownership, telemetry availability, CPU/RAM evidence and failure behaviour before UI binds to their implementation.
- UI agents publish exact physical event mappings, visual-state requirements and any telemetry requests before DSP finalises its public interface.
- Input agents verify actual event routing and define the FX-context boundary before either side assumes a button/key event exists.
- Integration agents record both directions of dependency: what they need from other agents and what they changed or exposed for other agents.
- Each PR must list what it needs, what it provides, what remains unverified and what feedback is requested.
- If an implementation cannot meet a design requirement, the owner must report the concrete constraint and propose a playable alternative; silent omissions are not acceptable.

## 9. Definition of done for a UI feature

A feature is ready for integration when:
- Its musical purpose is explained.
- Its visual behavior reflects real instrument state.
- Its physical-control path is clear and discoverable.
- It fits the FM1 display and performance budget.
- It does not compromise audio, MIDI or existing functions.
- Its code compiles in the target configuration.
- Its tests and unverified assumptions are documented.

## 9A. Usability implementation specification

The practical next-step UI contract is [LIMINAL_USABILITY_LIVING_FOLIO_SPEC.md](LIMINAL_USABILITY_LIVING_FOLIO_SPEC.md). Implement its three priorities in order: (A) persistent PLAY/SHAPE/EXPLORE information hierarchy and encoder feedback, (B) truthful COSMOGRAPH navigation plus a unified LED/screen feedback language, and (C) bounded musical event memory. Treat these as design requirements, not proof of implementation. Preserve the existing source-backed hardware mappings and validate each pass at 240×240.

## 10. Design north star

Keep the instrument expressive, surprising and welcoming. Let the interface feel like exploring a world rather than configuring a machine. Use restraint: one meaningful visual event is better than many unrelated animations.

**The living folio should unfold through music, not compete with it.**
