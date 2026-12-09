# Inferno Flat

A living, flat-design flame as your mouse cursor. Every cursor shape burns: flat yellow-to-crimson gradients, flame tongues that swoop off the glyph like a comet's tail, flowing inner flames and rising embers. It never stops moving, not even when the mouse is still, and it reacts to everything you do.

![Inferno Flat demo: idle, movement, hover, click, hold, release, text, drag, loading](docs/demo.gif)

A **live Hyprland cursor plugin** (every frame drawn as you use it, reacting to motion, hover, clicks, holds and drags) plus an **animated Xcursor theme** (`InfernoFlat`) for every other app and desktop. Both cover all 24 standard cursor shapes under 120 cursor names.

## Every cursor

![all 24 Inferno Flat cursor shapes, animated](docs/gallery.gif)

## What it does

| State | What happens |
|---|---|
| Idle (always) | Flat flame layers flow through the body, the tongues flicker and sway, a heat band runs along the glyph, the heat breathes and embers rise off the tips. Resize heads and crosshair spikes breathe. |
| Movement | It stretches along the motion and lags elastically behind the hotspot; the tongues swing round to trail behind and grow. Fast motion sheds embers. |
| Hover (links) | It melts into the flaming hand with pulsing spark marks and a glow; the fire burns twice as fast and hotter. |
| Click | Squash, a flame-crowned ring and a spray of sparks: golden for left, crimson for right, both for middle. |
| Hold | It heats towards white, trembles and glows, its tongues grow and sparks streak inwards. |
| Release | An elastic overshoot, and the stored heat flares out as streaking sparks and a ring. |
| Drag | Stronger stretch and trailing, more embers; the grabbing hand burns at the wrist. |
| Loading | A turning ring of flame commas, hot head to magenta tail, with a swell running round it; or a mini ring beside the arrow. |
| Shape change | The old shape melts into the new one. |
| Desktop events | Workspace switch: the tongues are blown sideways. Window open: a ring; close: sparks. Urgent window: white-hot pulse; submap: magenta glow. |

## Install

### Hyprland: the live cursor (recommended)

One command, no clone needed:

```bash
bash <(curl -fsSL https://raw.githubusercontent.com/YusifKhalilov/inferno-flat-cursor/main/install.sh)
```

or from a clone:

```bash
git clone https://github.com/YusifKhalilov/inferno-flat-cursor
cd inferno-flat-cursor
make install
```

This builds the plugin for **your** Hyprland, renders the animated Xcursor theme
and switches you over, live, without logging out. Everything goes to your home
directory, nothing needs root:

| What | Where |
|---|---|
| Hyprland plugin (the live cursor) | `~/.local/share/inferno/inferno.so` |
| Animated Xcursor theme `InfernoFlat` | `~/.local/share/icons/InfernoFlat` |
| Plugin settings | `~/.config/hypr/inferno.lua` |
| One line in your config | `require("hypr.inferno")` in `~/.config/hypr/hyprland.lua` |

Requirements: Hyprland with a Lua config (`~/.config/hypr/hyprland.lua`, as on
Omarchy; tested with Hyprland 0.56.2 on Arch), the Hyprland headers and a C++23
compiler. On Arch / Omarchy:

```bash
sudo pacman -S --needed base-devel pkgconf python zlib git hyprland
```

`./install.sh --no-activate` installs without switching your cursor.

> **After a Hyprland update** run the install command again: a Hyprland plugin is
> built for one exact Hyprland version. Until you do, Hyprland refuses to load the
> stale build and you get the animated `InfernoFlat` Xcursor theme instead (still alive,
> just not reactive).

### Any desktop: the animated Xcursor theme only

The Xcursor theme loops every cursor shape seamlessly (3 s, 20 fps, sizes 24 / 32 / 48)
and works on GNOME, KDE, Sway, X11 and the rest. Prebuilt, no compiler:

```bash
mkdir -p ~/.local/share/icons
curl -fsSL https://github.com/YusifKhalilov/inferno-flat-cursor/releases/latest/download/InfernoFlat.tar.gz | tar -xz -C ~/.local/share/icons
gsettings set org.gnome.desktop.interface cursor-theme InfernoFlat   # GNOME / GTK; on KDE pick it in System Settings
```

or from a clone: `make install-theme` (sets it as your cursor theme too, and
`make uninstall` undoes it).

## Uninstall

```bash
~/.local/share/inferno/uninstall.sh
```

(or `make uninstall` in the clone). It unloads the plugin, removes every file the
installer added and its line in `hyprland.lua` (keeping a backup), switches back on
the cursor plugin it replaced, and restores your previous cursor theme. Apps that were
already running keep their cursor until they are restarted.

The prebuilt theme alone: `rm -rf ~/.local/share/icons/InfernoFlat`.

## Configuration

Edit `~/.config/hypr/inferno.lua` (Hyprland reloads it on save):

| Option | Default | |
|---|---|---|
| `enabled` | `true` | the flame is the cursor |
| `size` | `0` | cursor size in logical px, 0 = follow `XCURSOR_SIZE` / `HYPRCURSOR_SIZE` |
| `glyph_scale` | `1.25` | glyph size relative to the cursor size |
| `fx` | `1.0` | strength of the live effects (0 .. 2, 0 = none) |
| `flicker` | `1.0` | flame flicker, sway and breathing at rest (0 .. 2) |
| `motion` | `1.0` | how strongly motion stretches the flame and swings its tongues (0 = never) |
| `fps` | `0` | highest frame rate (0 = the monitor's); at rest it runs at 60 |
| `click_effects` | `true` | squash, flame rings and sparks; hold heat; release flare |
| `particles` | `true` | live sparks (bursts, shedding, gathering) |
| `event_effects` | `true` | windows opening / closing, workspaces, urgency, submaps |
| `ambient` | `true` | embers rising off the flame tips at rest |
| `tongues` | `true` | flame tongues streaming off the glyphs |

## Commands

```bash
hyprctl inferno status                 # is it the cursor? frames keep climbing even when the pointer is still
hyprctl inferno dump /tmp/frame.pam    # the frame on screen right now
hyprctl inferno burst [left|right|middle]
hyprctl inferno press; sleep 1; hyprctl inferno release    # hold, then release
hyprctl inferno gust 1 | ignite | open | close | urgent    # desktop-event effects
```

## Good to know

* The reactive effects (motion, hover, clicks, hold, release, drag) come from the
  Hyprland plugin, which draws every frame as you use it. Cursors that apps draw
  themselves (XWayland apps, some toolkits) use the `InfernoFlat` Xcursor theme, which is
  animated too, but as a fixed loop per shape.
* Only one cursor plugin can own the cursor. The installer switches off the other
  plugins of this family (Goo Material, Inferno Flat and their siblings) and the uninstaller switches them back on.
* The hotspot never moves: all deformation is anchored at the clicking point.
* Hyprland with the classic `hyprland.conf` (no `hyprland.lua`): the installer sets
  up only the animated Xcursor theme; the live plugin is set up through the Lua config.

## How it works

* `engine/`: every shape is a 2D signed distance field: a crisp glyph smooth-unioned with flame tongues, each sample carrying a heat value mapped through one flat palette (white-hot, yellow, orange, red, crimson, deep magenta), with flat flame layers, rim shading, ember sparks, an outline and a shadow on top. Analytic anti-aliasing at the exact cursor size and scale; every idle motion is periodic over 3 s.
* `plugin/`: the Hyprland plugin. It hooks Hyprland's cursor manager to learn which
  shape is wanted, simulates and renders on a worker thread one frame behind, and hands
  finished frames to Hyprland (60 fps at rest, up to the monitor's rate while it moves).
* `tools/preview.cpp`: `build/infpreview sheet SCENARIO out.png` contact sheets, `bench`,
  `export` (the Xcursor frames), and `demo` / `gallery` (the GIFs above, `make gifs`).
* `theme/build-xcursor.py`: packs the exported frames into the Xcursor theme;
  `make dist` makes the release tarball.

Nothing is pre-drawn: every pixel of the GIFs, the theme and the live cursor comes
from the same code.

## License

MIT, see [LICENSE](LICENSE).

See also: [Goo Material](https://github.com/YusifKhalilov/goo-material-cursor), another living cursor built the same way.
