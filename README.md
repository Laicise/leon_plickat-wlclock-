# wlclock digital

A digital clock for Wayland layer-shell desktops, based on
[leon_plickat/wlclock](https://git.sr.ht/~leon_plickat/wlclock).

The analog face has been replaced by a dynamically sized TrueType clock. Text
is measured at run time and rendered through `stb_truetype.h`; the layer-shell
window and its background resize to fit the current date and time.

Features:

- `strftime`-compatible `-f` / `--format`, using either `%` or `$` before a
  conversion specifier. The default is `$H:$M`.
- UTF-8 output for localized date/time formats.
- Fontconfig-based family selection with `-N` / `--font-name`, plus explicit
  file selection with `-F` / `--font-path`.
- Second-level refresh when the format includes seconds, otherwise the clock
  redraws only at the next minute boundary.
- Pixel-aware font sizing with `-s` / `--font-size`.
- Configurable text, background, and border colours with transparent
  backgrounds.
- Independent outer layer margins and inner text padding.
- Mouse input pass-through through `--no-input`, inert layer surfaces, and
  optional exclusive-zone behaviour inherited from wlclock.

## Usage

```text
wlclock \
  --output HDMI-A-1 \
  --position top-right \
  --format '%H:%M:%S' \
  --font-name 'Maple Mono NF CN' \
  --font-size 32 \
  --margin 24 \
  --padding 6 \
  --background-colour '#171E1ACC' \
  --border-colour '#8FBF88' \
  --clock-colour '#8FBF88' \
  --border-size 2 \
  --corner-radius 12 \
  --layer background \
  --no-input \
  --exclusive-zone false
```

On NixOS, Fontconfig normally resolves the family without any filesystem
layout assumptions. `--font-path` remains available for deterministic
deployments.

The selected font must contain every glyph used by the format string. Text is
currently rendered from one TrueType face rather than a multi-font fallback
chain.

The former analog options `--size`, `--hand-width`, `--marking-width`, and
`--snap` are accepted for command-line compatibility but have no effect in the
digital renderer.

Like upstream wlclock, this program is a compositor-owned desktop widget rather
than a regular application window.

A Wayland compositor must implement the Layer-Shell and XDG-Output for wlclock
to work.

## Building

wlclock depends on Wayland, Wayland protocols, Cairo and Fontconfig.

To build this program you will need a C compiler, the meson & ninja build system
and `scdoc` to generate the manpage.

    git clone https://git.sr.ht/~leon_plickat/wlclock
    cd wlclock
    meson build
    ninja -C build
    sudo ninja -C build install


## Contributing

**Contributions are welcome!** Read `CONTRIBUTING.md` to find out how you can
contribute. Do not be afraid, it is really not that complicated.


## Licensing

wlclock is licensed under the GPLv3.

The contents of the `protocol` directory are licensed differently. Please see
the header of the files for more information.


## Authors

Leon Plickat <leonhenrik.plickat@stud.uni-goettingen.de>

