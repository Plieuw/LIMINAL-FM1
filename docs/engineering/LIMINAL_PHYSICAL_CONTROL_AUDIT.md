# LIMINAL — Physical Control Audit & UI Reframe

> Shared folio source of truth: [LIMINAL — Voynich Folio Atlas](../architecture/LIMINAL_VOYNICH_FOLIO_ATLAS.md).

**Branch:** `ui/voynich-codex`  
**Status:** source-audited from the current branch; not a new hardware measurement  
**Purpose:** make the graphical experience answer to the real FM-1 instrument, with the Morphic Keyboard as the primary interaction surface.

## 1. Product priority: keyboard first

The first LIMINAL objective is the **Morphic Keyboard + SYNAPTIC Full Mesh Musical Playground**. The keyboard is not an accessory to a graphical synthesizer. It is the primary surface through which a player creates and shapes musical relationships.

The visual canvas must therefore be composed around the physical keys, their musical roles and their actual events. The screen is a companion instrument map, not a replacement control panel.

The core rule is:

> The player plays the keyboard; the world reveals what the keyboard is doing.

Do not draw virtual controls that imply touch interaction. Do not imply pressure, velocity or aftertouch from the FM-1 keys: the current hardware input exposes key down/up only, and the firmware uses a fixed key velocity of 100.

## 2. Physical inventory — current source facts

The current branch maps the FM-1 panel in `firmware/src/panel.c` and scans it in `firmware/hal/fm1_input.h`.

| Physical element | Available hardware / current source fact |
|---|---|
| Note keyboard | 27 note keys, F3–G5 at the base octave; octave shift −3 to +3 |
| Key response | Debounced key down/up; no per-key velocity or pressure value; firmware sends fixed velocity 100 |
| Key LEDs | One-colour matrix LEDs under every key; off, dim and lit levels are available |
| Buttons | 14 labelled buttons: FX, SCL, ENV, LFO, EDIT, GLO, HOME, SAVE, ARP, SEQ, PLAY, REC, OCT−, OCT+ |
| Rotary encoders | 7: SELECT, ALGORITHM, PRESETS, KNOB 1, KNOB 2, KNOB 3, KNOB 4 |
| Encoder input | Rotation/detents are exposed. The current input HAL does not expose encoder push/click events; do not design around encoder presses |
| Main performance encoders | KNOB 1–4, fixed performance roles: TIMBRE, MOTION, RHYTHM, SPACE |
| Master control | Separate analogue MASTER potentiometer, read through ADC and smoothed in the main loop |
| Display | 240 × 240 ST7789-class display |
| LED matrix | 11-column matrix, one colour, three steady levels plus bounded breath/mid-level behaviours; PLAY also has a separate green status LED |

The physical inventory is not a claim that every labelled control currently has a firmware function.

## 3. What the current firmware actually uses

### Keyboard and octave

- All 27 keys enter the shared event layer as physical key events.
- The active play model determines what a key means: KEYS, ORBIT, MYCELIUM, FLUX or TOTEM.
- Characters provide per-key DNA / zone assignments. This is how one key can participate in more than pitch.
- The keyboard has no velocity or pressure sensing in the current input path.
- OCT− and OCT+ shift the register. Holding both for five seconds remains the update-mode gesture and must not be repurposed.

### Encoders

| Encoder | Current performance role | Contextual role |
|---|---|---|
| SELECT | MATRIX / MORPH / ECOSYSTEM | Remains mode selection outside NETWORK |
| ALGORITHM | Tempo, 40–240 BPM | HOME held: Morphic Coupling strength |
| PRESETS | Direct character selection/loading | HOME held: play model; SYNAPTIC: peer selection |
| KNOB 1 | TIMBRE / MATERIE | NETWORK: BLE mode; SYNAPTIC: peer mode; DIAG: clear peaks |
| KNOB 2 | MOTION / LEVEN | NETWORK: scan; SYNAPTIC: send |
| KNOB 3 | RHYTHM / PULSE | NETWORK: device selection; SYNAPTIC: receive |
| KNOB 4 | SPACE / WERELD | NETWORK: link; SYNAPTIC: influence |

### LIMINAL performance names

The four main performance encoders are presented in the UI with the selected musical language while retaining their fixed technical mappings:

| Physical control | UI name | Technical parameter |
|---|---|---|
| KNOB 1 | MATERIE | TIMBRE |
| KNOB 2 | LEVEN | MOTION |
| KNOB 3 | PULSE | RHYTHM |
| KNOB 4 | WERELD | SPACE |

The folio labels include K1–K4 so the poetic names remain directly traceable to the physical panel. The key-register range is derived from the active octave offset; it must never display a fixed F3–G5 label when OCT has shifted the sounding register.

The four performance encoders retain their fixed meanings in the main performance context. Their contextual roles must be visibly labelled whenever a non-performance view is active.

### Buttons

| Button | Current source-backed behaviour |
|---|---|
| HOME | Modifier for existing HOME + encoder combinations |
| GLO | Cycles NETWORK → SYNAPTIC → DIAG → performance |
| SAVE | Saves the current settings/musical memory record |
| OCT− / OCT+ | Shift octave; both held for five seconds enters update mode |
| PLAY | Its LEDs report BLE peer / second-core status; the current UI input handler does not assign a press action |
| ARP / SEQ | Their LEDs are used for beat / collective status; the current UI input handler does not assign a press action |
| FX | Opens / closes the FX layer on the MORPHIC page (since v0.9.3, `ui.c`; `fx.c`) |
| REC | KIEM: records a bar of Morphic gestures, again clears it (since v0.9.2, `kiem.c`) |
| SCL, ENV, LFO, EDIT | Present in the physical panel map, but no action is assigned to their press events in the current UI input handler |

**Important:** do not silently invent functions for the currently unassigned buttons. They are valuable physical affordances, but their future roles require an explicit firmware interaction design and hardware validation. Until then, the UI must not draw them as active controls or imply that they operate a feature. The FX button's role from [The Living Effects](../architecture/LIMINAL_LIVING_EFFECTS.md) is implemented (host-tested).

### MASTER potentiometer

MASTER is an analogue output-level control, separate from the seven encoders. It is sampled and smoothed by the main loop, with a square-law response. It must remain a reliable master-volume control, not become a hidden macro or a visual-only parameter.

## 4. Keyboard-first graphical direction

The current MANUSCRIPT page should be reframed as a **living keyboard folio**. Voynich visual language remains, but its composition must reveal the real physical instrument.

### A. The 27-key field is the visual anchor

- Represent the 27-key span as a compact, unmistakable key-field / folio index, not as a miniature piano dashboard.
- Keep the physical ordering and octave/register relationship truthful.
- Show currently held keys directly from the actual key state.
- Let each active key leave a short-lived ink, botanical or glyph trace that follows its real note event and release.
- When a character changes key DNA, show the resulting key-zone roles clearly but quietly.
- In KEYS, the field reads as a chromatic line; in ORBIT it can reveal the fifth-based mapping; in MYCELIUM it can show branching; in FLUX it can show the active glide path; in TOTEM it can show persistent objects.
- Never imply velocity by changing key brightness or size. Brightness may show pressed / held / object / focus state only.

### B. The keyboard must remain the source of musical causality

The MANUSCRIPT's plants, pools, rings, vessels and glyphs should grow from actual key events, voice state, envelopes, pitch, timbre, rhythm and space. A visual branch should correspond to a real MYCELIUM branch or documented musical relationship—not decorative randomness.

### C. Physical control feedback, not virtual knobs

- Keep the four encoder roles named in a stable, legible strip: MATERIE, LEVEN, PULSE, WERELD, with the technical names TIMBRE, MOTION, RHYTHM, SPACE available as secondary labels.
- When an encoder moves, briefly identify the physical control and show its current value/change in the relevant visual grammar.
- Do not draw clickable knobs, sliders, virtual keybeds or fake hardware.
- SELECT, PRESETS and ALGORITHM should be identified by their physical names and current role when changed.
- HOME combinations should show a concise contextual hint while HOME is held, not open a new menu maze.
- MASTER should not be duplicated as an on-screen control.

### D. LEDs are the physical continuation of the canvas

- A pressed key LED confirms physical key state.
- A TOTEM key LED indicates a persistent object, not a held finger.
- OCT LEDs indicate register displacement.
- HOME / GLO LEDs indicate the current interaction context.
- ARP / SEQ beat indications remain tied to real beat / collective state.
- PLAY status indications remain distinct for BLE and core state.
- New LED patterns must not obscure these meanings or pretend that unassigned buttons are active.

### E. The four visual lenses remain intact

CONSTELLATION, ORGANISM, TERRAIN and MANUSCRIPT continue to show the same musical reality. The keyboard-first field is a shared interaction reference, not a fifth world or a new navigation layer. MANUSCRIPT is the richest codex expression, but the physical key state and current control context must remain understandable in every lens.

## 5. Display hierarchy

At a glance, the player should be able to answer:

1. **What keys / musical objects are active?**
2. **What is the current play model and character?**
3. **What do the four performance encoders currently shape?**
4. **What did my last physical gesture change?**
5. **Am I in performance, NETWORK, SYNAPTIC or DIAG context?**

The codex can be mysterious in its ornament, but not in its control feedback. Keep essential information stable; let the surrounding composition become denser only when musical activity justifies it.

## 6. Implementation boundaries

- Preserve all current physical mappings and the HOME + OCT−/OCT+ update gesture.
- Do not add hardware assumptions, encoder push actions, velocity, aftertouch or touch-screen interaction.
- Do not implement speculative FX / scale / envelope / LFO / edit / arp / seq / record button behaviour as part of a graphics-only change.
- The audio path remains untouched by UI rendering.
- Keep the display work bounded and subordinate to input and audio.
- Read keyboard and voice state from existing authoritative structures; do not create a parallel visual-only note engine.
- Any future activation of currently unassigned panel buttons must be specified separately, tested in the firmware event path and documented for players.

## 7. Source references

- `firmware/src/panel.c` — physical labels and encoder/button mapping.
- `firmware/hal/fm1_input.h` — 27-key / 14-button / 7-encoder matrix, debounce, detents and LED capabilities.
- `firmware/src/keys.c` — physical keyboard events and fixed key velocity.
- `firmware/src/models.c` — KEYS, ORBIT, MYCELIUM, FLUX and TOTEM.
- `firmware/src/main.c` — analogue MASTER potentiometer polling.
- `firmware/src/ui.c` — current active button/encoder handling and LED meanings.
- `LIMINAL_WORKDOCUMENT_v2.0.md` — original Morphic Keyboard + SYNAPTIC objective.
- `docs/LIMINAL_PHYSICAL_INTERFACE_CRAYON.md` — creative roles and physical interaction principles.
