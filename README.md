# wlclock

wlclock is a digital analog clock for Wayland desktops.

> [!NOTE]
> **Gemini 3.5 (Antigravity) Custom Digital Modification**
> This repository is a custom modification of the original [wlclock](https://git.sr.ht/~leon_plickat/wlclock).
> It replaces the analog clockface with a dynamic **TrueType digital clock** utilizing `stb_truetype.h`.
>
> **Key Features & Customizations:**
> * **TrueType Digital Rendering:** Scans `/usr/share/fonts` recursively to automatically load and render TrueType system fonts with pixel-level antialiasing and premultiplied ARGB32 alpha blending.
> * **Customizable Date/Time Format:** Adds `-f` / `--format` flag to set custom date/time formats (default: `$H:$M` or standard `strftime` patterns).
> * **Font Tuning:** Adds `-s` / `--font-size` (default: 18pt) and `-F` / `--font-path` arguments to control size and specify target font files.
> * **Dynamic Layout & Margins:** Automatically measures text boundaries at runtime and resizes the Wayland overlay window to fit the text tightly, including a default 3-pixel internal margin.
> * **Styling & Positioning Defaults:** Translucent black background (`#0000007F`), solid white foreground text (`#FFFFFF`), anchored in the bottom-right corner of the screen by default instead of center.
> * **Mouse Event Pass-through:** Clicks pass directly through the clock widget by default to underlying windows.

wlclock is inspired by xclock and the default configuration has been chosen to
mimic it. However unlike xclock, wlclock is not a regular window but a
desktop-widget.

A Wayland compositor must implement the Layer-Shell and XDG-Output for wlclock
to work.

## Building

wlclock depends on Wayland, Wayland protocols and Cairo.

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

