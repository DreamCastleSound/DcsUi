# DcsUi Architectural Rules

This repository is a data-oriented, declarative UI library built on top of JUCE.
Follow every rule below strictly when adding widgets, styles, or tools.

## Core Principles
1. **Data-Oriented Styling (`Style.h`):** All visual properties (colors, gradients, bevels, shadows, lighting, dimensions, label modes) must live in plain aggregate C++ structs (`LayerStyle`, `KnobStyle`, etc.). Never hardcode visual constants inside widget classes.
2. **Single Rendering Boundary (`LayerRenderer.h`):** All custom vector drawing must go through `LayerRenderer.h`. Do not scatter raw `juce::Graphics` drawing calls across component `paint()` methods.
3. **Flat Composition Over OOP:** Keep inheritance shallow (`juce::Component` or `DcsPanel` at most). Never create `juce::LookAndFeel` subclasses or deep widget class trees.
4. **No DSP or APVTS Coupling:** `DcsUi` must never depend on `DreamCastleDSP` or `juce::AudioProcessorValueTreeState`. Widgets bind to standard `juce::RangedAudioParameter` / `juce::Slider` / `juce::Button` interfaces or plain callbacks.
5. **Performance & Repaint Isolation:**
   - Static panels/cards may use `setBufferedToImage(true)`, but disable buffering while actively animating bounds (`DcsAccordion`).
   - High-FPS animated overlays (meters, modulation rings, live value readouts) must live in separate unbuffered child components so static knob/panel bodies do not repaint.
6. **Control Creator & Serialization Parity:** Any new control added to `include/DcsUi/` must include:
   - A corresponding `*Style` struct in `Style.h`
   - `toJson` / `fromJson` serialization support
   - A live preview/editor panel in `tools/ControlCreator/`

## Shadow System (`Style.h` & `LayerRenderer.h`)
Do NOT merge or remove the separate shadow fields in `LayerStyle`—they serve two distinct purposes:
1. **Layer Fill / Pass Selection (`ShadowMode` or shadow pass toggles):** Controls *how* and *where* shadows are rendered in the multi-pass stack (e.g., outer cast drop shadow vs. inner recessed inlay shadow vs. disabled).
2. **Shadow Geometry & Color Parameters (`shadowColor`, `shadowRadius`, `shadowOffset`, `inlayWidth`, `inlayBlur`, `inlayColor`):** Define the physical light angle, softness, spread, and tint applied during those passes.
- Always preserve both the pass-selection mode and the independent geometry/color fields so panels, knobs, and recessed wells can share the same `LayerRenderer` pipeline without duplicating layer structs.

## `Theme.h` Exception (`LookAndFeel`)
- `Theme.h` is the **only** permitted `juce::LookAndFeel` subclass in `DcsUi`. Its sole purpose is styling native JUCE popups (`PopupMenu`), `Viewport` scrollbars, and inline text-edit boxes (`Label::TextEditor`) to match `DcsUi` colors.
- Never add custom knob, button, or slider `drawRotarySlider` / `drawButtonBackground` methods to `Theme.h`—all custom controls must render through `LayerRenderer.h`.
