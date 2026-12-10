/* tdock.cpp */

/* $Id: tdock.cpp,v 1.9 2015/02/12 01:15:57 kpettit1 Exp $ */

/*
 * Copyright 2015 Ken Pettit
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

#include <sys/types.h>
#include <stdio.h>
#include <string.h>
#ifdef _WIN32
#include <windows.h>
#include <direct.h>
#else
#include <sys/stat.h>
#include <unistd.h>
#endif

#include <FL/Fl.H>
#include <FL/Fl_Preferences.H>
#include <FL/Fl_Button.H>
#include <FL/Fl_Return_Button.H>
#include <FL/Fl_Menu_Bar.H>
#include <FL/Fl_Box.H>
#include <FL/Fl_Input.H>

#include "FLU/Flu_File_Chooser.h"

#include "VirtualT.h"
#include "m100emu.h"
#include "tdock.h"
#include "tdockvid.h"

// ===============================================
// Extern "C" linkage items
// ===============================================
extern "C"
{
extern volatile UINT64			cycles;
extern volatile DWORD			rst7cycles;

#ifdef WIN32
int strcasecmp(const char* s1, const char* s2);
#endif
}

extern Fl_Preferences virtualt_prefs;
static VTTDockVid*      gpDisp = NULL;
static Fl_Window*       gpExtWin = NULL;
static Fl_Menu_Bar*     gpExtMenu = NULL;
static int              gTDockMult = 2;     /* TDock's own pixel size, 1-4 */
static int              gTDockMode = TDOCK_MODE_480X200;

static void cb_tdock_size(Fl_Widget* w, void* pSize);
static void cb_tdock_mode(Fl_Widget* w, void* pMode);
static void cb_tdock_close(Fl_Widget* w, void*);

static Fl_Menu_Item menuitems[] = {
  { "&View", 0, 0, 0, FL_SUBMENU },
     { "Size &1x", 0, cb_tdock_size, (void *) 1, FL_MENU_RADIO },
     { "Size &2x", 0, cb_tdock_size, (void *) 2, FL_MENU_RADIO },
     { "Size &3x", 0, cb_tdock_size, (void *) 3, FL_MENU_RADIO },
     { "Size &4x", 0, cb_tdock_size, (void *) 4, FL_MENU_RADIO | FL_MENU_DIVIDER },
     { "&480x200", 0, cb_tdock_mode, (void *) TDOCK_MODE_480X200, FL_MENU_RADIO },
     { "&640x350", 0, cb_tdock_mode, (void *) TDOCK_MODE_640X350, FL_MENU_RADIO },
     { 0 },
  { 0 }
};

/*
============================================================================
Sizes the TDock window and display for gTDockMult
============================================================================
*/
static void tdock_size_window(void)
{
    int     w = VTTDockVid::WindowW(gTDockMult, gTDockMode);
    int     h = VTTDockVid::WindowH(gTDockMult, gTDockMode);
    int     c;

    for (c = 0; c < 4; c++)
    {
        if (c + 1 == gTDockMult)
            menuitems[1 + c].set();
        else
            menuitems[1 + c].clear();
    }
    for (c = 0; c < 2; c++)
    {
        if (c == gTDockMode)
            menuitems[5 + c].set();
        else
            menuitems[5 + c].clear();
    }

    tdock_update_main_menu(gTDockMult, gTDockMode);
    if (gpExtWin == NULL)
        return;

    gpExtWin->size(w, h + MENU_HEIGHT);
    gpExtMenu->resize(0, 0, w, MENU_HEIGHT - 2);
    gpDisp->resize(0, MENU_HEIGHT, w, h);
    gpDisp->SetMode(gTDockMode);
    gpDisp->SetMultFact(gTDockMult);
    gpExtWin->redraw();
}

/*
============================================================================
View menu: TDock window size.  This is the TDock's own setting, apart from
the LCD's display size.
============================================================================
*/
static void cb_tdock_size(Fl_Widget* w, void* pSize)
{
    tdock_set_mult((int) (fl_intptr_t) pSize);
}

/*
============================================================================
View menu: 480x200, or 640x350 with each character in an 8x14 cell
============================================================================
*/
static void cb_tdock_mode(Fl_Widget* w, void* pMode)
{
    tdock_set_mode((int) (fl_intptr_t) pMode);
}

/*
============================================================================
Settings, also used by the main window's Emulation > Display > TDock VGA menu
============================================================================
*/
static void tdock_load_prefs(void)
{
    static int  loaded = 0;

    if (loaded)
        return;
    loaded = 1;
    virtualt_prefs.get("TDock_MultFact", gTDockMult, 2);
    if (gTDockMult < 1 || gTDockMult > 4)
        gTDockMult = 2;
    virtualt_prefs.get("TDock_Mode", gTDockMode, TDOCK_MODE_480X200);
    if (gTDockMode != TDOCK_MODE_640X350)
        gTDockMode = TDOCK_MODE_480X200;
}

int tdock_get_mult(void)
{
    tdock_load_prefs();
    return gTDockMult;
}

int tdock_get_mode(void)
{
    tdock_load_prefs();
    return gTDockMode;
}

void tdock_set_mult(int mult)
{
    tdock_load_prefs();
    if (mult < 1 || mult > 4)
        return;
    gTDockMult = mult;
    virtualt_prefs.set("TDock_MultFact", gTDockMult);
    tdock_size_window();
}

void tdock_set_mode(int mode)
{
    tdock_load_prefs();
    if (mode != TDOCK_MODE_480X200 && mode != TDOCK_MODE_640X350)
        return;
    gTDockMode = mode;
    virtualt_prefs.set("TDock_Mode", gTDockMode);
    tdock_size_window();
}

/*
============================================================================
Shows the TDock window, creating it if no output has come yet
============================================================================
*/
void tdock_show(void)
{
    if (gpDisp == NULL)
        tdock_init();
    else
        gpExtWin->show();
}

/*
============================================================================
Closing the window turns the "monitor" off: it shows again with the next
output to the TDock.
============================================================================
*/
static void cb_tdock_close(Fl_Widget* w, void*)
{
    gpExtWin->hide();
}

/*
============================================================================
TDock C init routine
============================================================================
*/
void tdock_init (void)
{
    tdock_load_prefs();

	gpExtWin = new Fl_Window(VTTDockVid::WindowW(gTDockMult, gTDockMode),
        VTTDockVid::WindowH(gTDockMult, gTDockMode) + MENU_HEIGHT, "VirtualT's TDock VGA Emulation");
    gpExtWin->callback(cb_tdock_close);

    /* Create a Menu bar in the window */
	gpExtMenu = new Fl_Menu_Bar(0, 0, gpExtWin->w(), MENU_HEIGHT-2);
	gpExtMenu->menu(menuitems);

    /* Crate a TDock Video window */
    gpDisp = new VTTDockVid(0, MENU_HEIGHT, gpExtWin->w(), gpExtWin->h() - MENU_HEIGHT);

    gpExtWin->end();
    tdock_size_window();
    gpExtWin->show();
}

/*
============================================================================
TDock C write hook
============================================================================
*/
void tdock_write(unsigned char device, unsigned char data)
{
    if (gpDisp == NULL)
        tdock_init();
    else if (!gpExtWin->shown())
        gpExtWin->show();

    if (device == 1 && gpDisp)
        gpDisp->WriteData(data);
    else
        printf("TDock write: Device=%d, val=%02X\n", device, data);
}

/*
============================================================================
TDock C read hook
============================================================================
*/
unsigned char tdock_read(void)
{
    return 0xFF;
}

/*
===========================================================================
VTTpddServer class function implementaion follows.  This is the constructor
===========================================================================
*/
VTTDock::VTTDock(void)
{
}

/*
===========================================================================
Class destructor
===========================================================================
*/
VTTDock::~VTTDock(void)
{
}

/*
===========================================================================
Writes data to the TDock
===========================================================================
*/
void VTTDock::Write(unsigned char data)
{
}

/*
===========================================================================
Reads data from the TDock
===========================================================================
*/
unsigned char VTTDock::Read(void)
{
    return 0xFF;
}

