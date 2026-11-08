# Accessibility

What R-Engine and R-Type do for players with a disability:

| Players | What we do |
|---|---|
| Colorblind | A [colorblind filter](#colorblind-filter) in the engine, for every game |
| Deaf and hard of hearing | [No information is given by sound only](#deaf-and-hard-of-hearing-players) |

## Colorblind filter

R-Engine has a **colorblind filter** in the graphics module. It changes the colors of the
whole frame, so every game made with the engine gets it without writing any drawing code.

About 8 % of men and 0.5 % of women are colorblind. Most of them confuse red and green
(protanopia, deuteranopia); a few confuse blue and yellow (tritanopia).

### For players

In R-Type, press <kbd>F10</kbd> to go to the next mode. It works in the room and in game.

| Mode | For people who do not see | Most common? |
|---|---|---|
| None | (filter off) | |
| Protanopia | red | |
| Deuteranopia | green | yes |
| Tritanopia | blue | |

The client prints the active mode in the console, for example
`Colorblind filter: deuteranopia`.

### For game developers

The modes are in `rengine::ColorBlindMode` (`ColorBlindMode.hpp`):
`None`, `PROTANOPIA`, `DEUTERANOPIA`, `TRITANOPIA`.

Pick the mode when the window is created:

```cpp
engine.addModule<rengine::GraphicsManager>(rengine::WindowConfig{
    .title = "My game",
    .colorblind = rengine::ColorBlindMode::DEUTERANOPIA,
});
```

Or change it at any time:

```cpp
auto &graphics = engine.getModule<rengine::GraphicsManager>();

graphics.setColorblindMode(rengine::ColorBlindMode::PROTANOPIA);        // correction
graphics.setColorblindMode(rengine::ColorBlindMode::PROTANOPIA, true);  // simulation
graphics.getColorblindMode();
```

There are two ways to use a mode:

- **Correction** (default): for players. The colors a colorblind person cannot tell apart
  are moved to colors they can see.
- **Simulation** (`simulate = true`): for developers. The frame shows what a colorblind
  person sees, so you can check that your game is still readable.

!!! note
    The filter is not available from Lua scripts yet.

### How it works

Without the filter, `GraphicsManager::endFrame()` draws the sprites straight into the
window. With a mode on, it draws them into an off-screen image first, then draws that image
into the window through a shader:

```mermaid
flowchart LR
    S[sprites] --> O[off-screen image<br/>sf::RenderTexture]
    O --> SH[shader<br/>changes the colors]
    SH --> W[window]
```

All of it is in `ColorBlindFilter` (`R-engine/modules/graphics/src/settings/`).
`GraphicsManager` owns one and calls it:

| Step | Where | What |
|---|---|---|
| `setMode` | constructor (from `WindowConfig`) and `setColorblindMode` | stores the mode and sends it to the shader |
| `init` | end of `startup()`, after the window view is set | creates the off-screen image (same size and view as the window) and compiles the shader |
| `target` | `endFrame()` | where the sprites are drawn when the filter is on |
| `present` | end of `endFrame()` | draws the off-screen image into the window through the shader |

For each pixel, the shader:

1. **simulates** the color vision deficiency: color × a 3×3 matrix
   (Machado 2009 matrices, full severity);
2. in **simulation** mode, outputs that color;
3. in **correction** mode, takes what is lost (original − simulated) and adds it to the
   green and blue channels, which colorblind people still see (the "daltonize" algorithm).

Things to know:

- **Filter off, no cost.** With `None`, the frame is drawn exactly as before, without the
  off-screen image.
- **Never crashes.** If the computer has no shader support, or the image or the shader
  cannot be created, a message is printed on `stderr` and the game runs without the filter.
- **Matrices are written row by row**, but `sf::Glsl::Mat3` reads them column by column.
  That is why the shader computes `rgb * simulation` (vector on the left), not the other way.
- **Pixel art stays sharp**: the off-screen image has smoothing turned off.
- **Approximation**: the matrices are made for linear colors and are applied to sRGB colors.
  This is what most games do and is good enough.
- **Window resize**: the off-screen image keeps its first size and is stretched, like the
  rest of the frame.

### Testing

1. **The off-screen path**: temporarily replace one matrix with the identity
   (`1 0 0 / 0 1 0 / 0 0 1`). In correction mode, the frame must look exactly like with no
   filter (same position, size and sharpness).
2. **The shader**: temporarily use `0 0 1 / 0 1 0 / 1 0 0` in simulation mode. Red and blue
   must be swapped.
3. **The real result**: install [Color Oracle](https://colororacle.org/), which simulates
   colorblindness on the whole screen. Turn it on, then press <kbd>F10</kbd> to the same
   mode: colors that looked the same must become easy to tell apart.

### Adding another filter

A new screen filter (high contrast, for example) can follow the same pattern: a class in
`settings/` that owns its off-screen image and shader, with `target()` and `present()`,
called from `GraphicsManager::endFrame()`. Add its `.cpp` to `SOURCES` of
`rengine_add_module(graphics ...)` in `R-engine/CMakeLists.txt`.

## Deaf and hard of hearing players

A player who cannot hear must not miss anything. The rule is simple: **every piece of
information given by a sound must also be shown on screen.**

### What R-Type plays

We checked every sound of the game:

| Sound | Where | When | What the player sees at the same time |
|---|---|---|---|
| Shot | `GameClient::spawn` (`PlayerMissile`) | a player missile appears | the missile itself |
| Music | the `music` behavior of each client scene | always, in the room and in game | nothing to see: it is only ambiance and carries no information |

So today R-Type gives **no information by sound only**: a deaf player gets the same
information as the others, and there is nothing to add.

### Rule for new sounds

Before adding a sound that tells the player something, check that the same thing is
visible on screen. Examples:

| New sound | Needs a visual cue? |
|---|---|
| An explosion when an enemy dies | No: the enemy disappears |
| An alarm when the boss is coming, before it is on screen | **Yes**: a warning on screen |
| A sound when the player is hit | **Yes**, if nothing else shows it (flash, life bar...) |
| An enemy heard before it enters the screen | **Yes**: an indicator on the edge of the screen |

If a sound needs a visual cue, add it at the same place in the code where the sound is
played, and add a line to the table above.
