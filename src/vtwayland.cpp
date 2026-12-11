/* vtwayland.cpp */

/*
 * Copyright 2026 Mike Hyde
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY THE AUTHOR AND CONTRIBUTORS ``AS IS'' AND
 * ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
 * ARE DISCLAIMED.  IN NO EVENT SHALL THE AUTHOR OR CONTRIBUTORS BE LIABLE
 * FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
 * DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS
 * OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION)
 * HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT
 * LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY
 * OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF
 * SUCH DAMAGE.
 */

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
