/* vtwayland.cpp */

/*
 * Tells whether VirtualT's windows are on a Wayland display.
 *
 * FLTK 1.4 on Linux can run on Wayland or X11 and picks Wayland when the
 * desktop offers it.  Wayland doesn't let a program place its windows or
 * learn where they are (x() and y() stay 0), so the window animations and
 * the saving of window positions are skipped there.
 *
 * Kept in its own file: <FL/platform.H> brings in the X11 headers, whose
 * macros (None, Status, ...) clash with names in the other sources.
 */

#include <FL/Fl.H>
#include <FL/Fl_Window.H>
#include <FL/platform.H>

#include "display.h"

int vt_on_wayland(void)
{
#if defined(FLTK_USE_WAYLAND)
	static int	onWayland = -1;

	if (onWayland == -1)
	{
		fl_open_display();
		onWayland = fl_wl_display() != NULL;
	}
	return onWayland;
#else
	return 0;
#endif
}
