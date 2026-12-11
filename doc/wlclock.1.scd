wlclock(1) ["Version 1.1.1" ["Version 1.1.1"]]

# NAME
wlclock - A digital clock for Wayland


# DESCRIPTION
wlclock displays a dynamically sized digital clock on Wayland desktops.

Like upstream wlclock, this program is a compositor-owned desktop widget rather
than a regular application window.

A Wayland compositor must implement the Layer-Shell and XDG-Output for wlclock
to work.

# OPTIONS
*-h*, *--help*
	Display help message and exit.

*-V*, *--version*
	Display version and exit.

*-v*, *--verbose*
	Increase verbosity of logging.

*-f*, *--format* <format string>
	Format string for the digital clock. Supports strftime-style formatting
	where '$' or '%' can be used as the format specifier. The default format
	is "$H:$M". Formats containing seconds refresh at second boundaries;
	other formats refresh once per minute.

*-s*, *--font-size* <size>
	The font size in pixels used to draw the digital clock. The default is 18.

*-F*, *--font-path* <path>
	The path to a specific TrueType font file. This takes precedence over
	font-name.

*-N*, *--font-name* <family>
	Fontconfig family used when font-path is not set. The default is
	"sans-serif". This works with NixOS font registration without assuming
	that fonts live in "/usr/share/fonts".

*--background-colour* <colour>
	The background colour of the clock. The default is "#0000007F".

*--border-colour* <colour>
	The border colour of the clock. The default is "#000000".

*--border-size* <size>, *--border-size* <top> <right> <bottom> <left>
	Set the border size. Requires either one argument, to set all border sizes,
	or four arguments, to set the border sizes individually. The default border
	size is 1.

*--clock-colour* <colour>
	The colour of clock text. The default is "#FFFFFF".

*--corner-radius* <radius>, *--corner-radius* <top-left> <top-right> <bottom-right> <bottom-left>
	The radius of the corners. Expects either one argument, to set the radius
	of all corners, or four arguments, to set the individual corner radii. If
	set to sufficiently high values, wlclock will be completely round. Set to 0
	to disable corner roundness. The default radius is 0.

*--exclusive-zone* <option>
	Exclusive zone of the surface. Can be "true", "false" or "stationary". If
	"true", the compositor is informed that it should not obstruct the surface
	of wlclock with other surfaces. If "false", the compositor is informed that
	it can place other surfaces over or under the surface of wlclock. If
	"stationary", the compositor is informed that the surface of wlclock should
	not be moved to accommodate other layer shell surfaces and that it can
	freely place other surfaces over or under the surface of wlclock. The
	default is "stationary". The exact implementation is compositor dependant;
	A compositor may choose to ignore the requested exclusive zone of surfaces.

*--hand-width* <size>
	Ignored by the digital renderer. Retained for command-line compatibility.

*--layer* <layer>
	Layer of the layer surface. Can be "overlay", "top", "bottom" or
	"background". Typically, "bottom" and "background" will be underneath
	regular windows, while "top" and "overlay" will be above them, however
	the exact placement on the z axis depends on the implementation of the
	compositor. The default layer is "overlay".

*--margin* <size>, *--margin* <top> <right> <bottom> <left>
	Set the outer layer-shell margin. Requires either one argument, to set all
	margins, or four arguments, to set the margins individually. The default
	margin is 3.

*--padding* <size>, *--padding* <top> <right> <bottom> <left>
	Set the inner padding around clock text. Requires either one argument, to
	set all sides, or four arguments, to set each side individually. The default
	padding is 3.

*--marking-width* <size>
	Ignored by the digital renderer. Retained for command-line compatibility.

*--namespace* <namespace>
	The namespace of the layers surface. Some compositors may treat layer
	surfaces differently based on their namespace. The default is "wlclock".

*--no-input*
	If this flag is used, wlclock will ask the compositor to not send it
	input events; This will make mouse events pass through wlclock to windows
	beneath it.

*--output* <output name>
	Name of the output on which wlclock should be displayed. Output names
	are compositor dependant. If set to "all" or "\*", wlclock will be displayed
	on all outputs, which is the default behaviour.

*--position* <position>
	Set the position of the clock. Can be "center", "top", "right", "bottom",
	"left", "top-right", "top-left", "bottom-right" and "bottom-left". Defaults
	to "bottom-right".

*--size* <size>
	Ignored by the digital renderer. Retained for command-line compatibility.

*--snap*
	Ignored by the digital renderer. Retained for command-line compatibility.

# COLOURS
wlclock can parse hex code colours and read RGB values directly.

The supported formats are "#RRGGBB", "#RRGGBBAA", "0xRRGGBB" and "0xRRGGBBAA"
for hex code colours and "rgb(rrr,ggg,bbb)" and "rgba(rrr,ggg,bbb,aaa)" for RGB
colours.


# AUTHORS
Leon Henrik Plickat <leonhenrik.plickat@stud.uni-goettingen.de>

