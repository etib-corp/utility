# Utility Architecture

Utility is a shared foundation layer. Its namespaces are grouped by concern so
the rest of the workspace can reuse them without pulling in higher-level code.

## Module Layout

```mermaid
graph TD
    Math[utility::math]
    Graphic[utility::graphic]
    Event[utility::event]
    SystemIO[utility::system_io]
    Sound[utility::sound]
    Logging[utility::logging]

    Graphic --> Math
    Graphic --> SystemIO
    Event --> Math
    Sound --> SystemIO
```

- `utility::math` contains vectors, matrices, quaternions, and scalar helpers.
- `utility::graphic` contains rendering-friendly types such as colors, poses,
  textures, vertices, and text helpers.
- `utility::event` contains platform and input event models.
- `utility::system_io` contains desktop and Android asset loading helpers.
- `utility::sound` contains audio buffers, sources, and decoders.
- `utility::logging` contains logger interfaces and implementations.

## Input Model

`utility::event::PointerEvent` is the platform-neutral path for touch and pen
input. Mouse events (`MouseMotionEvent`, `MouseButtonEvent`,
`MouseWheelEvent`) remain the desktop contract; a platform may emit both
families for the same physical device.

- **Coordinates.** Pointer positions are surface pixels with the origin at the
  top-left. Utility does not normalize for display density; the consumer
  converts to density-independent units using a density scale obtained from
  its host.
- **Identity.** A `PointerEvent::PointerId` is stable for the duration of a
  touch, so multi-touch consumers can track fingers independently. The id is
  released after `PointerEvent::Phase::Up` or `PointerEvent::Phase::Cancel`.
- **Focus loss.** A platform must emit exactly one
  `PointerEvent::Phase::Cancel` for each pointer that is currently pressed
  (last phase `Down` or `Move`) when the surface loses focus, and no further
  events for that id until a new `Down`.
- **Buttons.** `PointerEvent` carries no button identity. Mouse events remain
  the button contract; a `PointerEvent` with `PointerEvent::Kind::Mouse` is
  positional input only.

Consumers that only handle mouse events are unaffected. Touch and pen
consumers should handle `PointerEvent` and ignore any synthesized mouse
events for the same input. When a platform emits both families, handle one
path per physical input to avoid double processing.

## Text Input Model

`utility::Engine` is the only path from the UI to the host, so it also carries
the soft-keyboard requests:

- `Engine::requestTextInput(const utility::event::TextInputRequest &)` asks
  the host to show its on-screen keyboard for the focused field. The request
  carries the current UTF-8 text, the selection as byte offsets into that text,
  and a preferred layout (`TextInputRequest::InputType::Text`, `Number` or
  `Multiline`). Hosts clamp selections that do not fit the text.
- `Engine::cancelTextInput()` asks the host to hide the keyboard. Call it when
  the field loses focus or when the scene that owns it is torn down.
- `Engine::isTextInputAvailable()` reports whether the host can show an
  on-screen keyboard at all.

All three are virtual with a default no-op and a `false` result, so engines
without soft-keyboard support remain valid. A field must not assume that a
keyboard is shown, and a request is only a snapshot: the field keeps owning
its text and selection state.

Text does not flow back through these methods. Committed text is delivered as
`utility::event::TextInputEvent` and incremental IME/dead-key state as
`utility::event::TextEditingEvent`, whichever keyboard produced it. A field
therefore stays editable on hosts where `isTextInputAvailable()` is `false`,
and a host that mirrors on-screen input through those events must not let the
field re-request the keyboard on every keystroke.

## Layer Ownership

Utility sits at the bottom of the dependency stack. Higher layers (engine, UI,
application) depend on Utility; Utility must never depend on them.

```mermaid
graph TD
    App[Application]
    UI[UI / Rendering]
    Engine[Engine]
    Util[Utility]

    App --> UI
    UI --> Engine
    Engine --> Util
```

Because every layer shares the same data model, care must be taken to keep
module boundaries clean:

- `utility::math` has no dependencies on other utility modules.
- `utility::graphic` may depend on `utility::math` and `utility::system_io`.
- `utility::system_io` should not depend on graphic or logging types.
- `utility::event` depends only on `utility::math`.

## Dependency Flow

Dependencies are fetched with CMake `FetchContent` and pinned to immutable
tags or commit hashes for reproducible builds. See
[TECHNICAL_CHOICES.md](TECHNICAL_CHOICES.md) for the full list.

## Build and Package

- The project builds a static/shared `utility` target and exports
  `utility::utility` for downstream `find_package` consumers.
- Tests are optional (`BUILD_TESTING=ON`) and use GoogleTest.
- Documentation is optional (`BUILD_DOCS=ON`) and built with Doxygen.

See [MODULES.md](MODULES.md) for per-module invariants, coordinate and
thread-safety conventions.
