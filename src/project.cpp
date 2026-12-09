/* project.cpp */

/* $Id: project.cpp,v 1.9 2013/02/11 08:37:17 kpettit1 Exp $ */

/*
 * Copyright 2007 Ken Pettit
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

#include <FL/Fl.H>
#include <FL/fl_draw.H>
#include <FL/Fl_Double_Window.H>
#include <FL/Fl_Box.H>
#include <FL/Fl_File_Chooser.H>
#include <FL/Fl_Text_Display.H>
#include <FL/Fl_Text_Buffer.H>
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <string>

#include "FLU/Flu_File_Chooser.h"

#include "VirtualT.h"
#include "ide.h"
#include "project.h"
#include "m100emu.h"

#ifdef _MSC_VER
extern "C"
#endif
extern char path[];
extern char	gProjectTypes[][6];

void cb_SelLocation(Fl_Widget* w, void*)
{
	Flu_File_Chooser		*fileWin;
	int					count;
	Fl_Round_Button*	pButton;
	VT_NewProject*		pNewProj;
	const char *		pNewLoc;
	char				newPath[512];

	// Get current location from the window
	pButton = (Fl_Round_Button*) w;
	pNewProj = (VT_NewProject*) pButton->user_data();

	// Create a File chooser
	fl_cursor(FL_CURSOR_WAIT);
	fileWin = new Flu_File_Chooser(pNewProj->getLocation(), "", 
		Flu_File_Chooser::DIRECTORY, "Choose Project Location");
	fl_cursor(FL_CURSOR_DEFAULT);
	fileWin->preview(0);
	fileWin->show();

	// Wait until selection is made or cancel
	while (fileWin->visible())
		Fl::wait();

	// Determine if selection made
	count = fileWin->count();
	if (count == 0)
	{
		delete fileWin;
		return;
	}

	// Get the path of the new location
	pNewLoc = fileWin->value();

	printf("Path = %s\n", path);
	printf("New  = %s\n", pNewLoc);
	// Check if path is in the current directory and replace with "./"
	if (strncmp(path, pNewLoc, strlen(path)) == 0)
	{
		strcpy(newPath, ".");
		strcat(newPath, &pNewLoc[strlen(path)]);
		if (newPath[1] == '\0')
			strcat(newPath, "/");
	}
	else
	{
		strcpy(newPath, pNewLoc);
	}
	pNewProj->setLocation(newPath);

	delete fileWin;
}

void cb_cancelNewProject(Fl_Widget* w, void*)
{
	VT_NewProject* pNewProject;

	pNewProject = (VT_NewProject*) w->user_data();
	pNewProject->hide();
}

void cb_okNewProject(Fl_Widget* w, void*)
{
	const char *	projName;
	VT_NewProject*	pNewProject;
	char			projPath[512];
	FILE*			fd;

	pNewProject = (VT_NewProject*) w->user_data();
	if (pNewProject == NULL)
		return;

	// Check if project name provided
	projName = pNewProject->getProjName();
	if (projName == NULL)
	{
		fl_alert("Must provide project name!");
		return;
	}
	if (strlen(projName) == 0)
	{
		fl_alert("Project name must be provided!");
		return;
	}
	
	// Check if project type provided
	if (pNewProject->getProjType() < 0)
	{
		fl_alert("Project type must be specified!");
		return;
	}

	// Check if project already exists
	sprintf(projPath, "%s/%s/%s.prj", pNewProject->getLocation(), projName, projName);
	fd = fopen(projPath, "r+");
	if (fd != NULL)
	{
		fclose(fd);
		sprintf(projPath, "Project %s already exists!", projName);
		fl_alert("%s", projPath);
		return;
	}

	// Mark project "okay" to create
	pNewProject->hide();
	pNewProject->m_makeProj = TRUE;
}

void browse_cb(Fl_Widget* w, void* pOpaque)
{
	int				sel;
	int				c;
	const char 		*item;
	char			newtxt[30];

	Fl_Browser*	pB = (Fl_Browser*) w;
	sel = pB->value();

	// Clear bold from all enries
	for (c = 1; ;c++)
	{
		item = pB->text(c);
		if (item == NULL)
			break;
		if (item[0] == '@')
			pB->text(c, &item[2]);
	}
	
	// Check if selection is zero (no selection)
	if (sel == 0)
		return;

	// Make selection bold
	strcpy(&newtxt[2], pB->text(sel));
	newtxt[0] = '@';
	newtxt[1] = 'b';
	pB->text(sel, newtxt);

	// Change the Output Type if the opaque is given
	if (pOpaque != NULL)
	{
		VT_ProjectSettings* pProj = (VT_ProjectSettings *) pOpaque;

		pProj->ProjTypeChanged();
	}
}

VT_NewProject::VT_NewProject()
{
	Fl_Box*				o;
	Fl_Button*			b;

	// Set flag indicating project parameters not valid yet.
	m_makeProj = FALSE;

	// Create new window
	m_pWnd = new Fl_Double_Window(100, 150, 380,320, "Create New Project");

	// Text for project name
	o = new Fl_Box(10, 10, 100, 20, "Project Name");
	o->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);

	// Create Project Name edit field
	m_pProjName = new Fl_Input(14,30,150,25,"");

	// Text for the project type
	o = new Fl_Box(10, 60, 100, 20, "Project Type");
	o->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);

	// Create a browser
	m_pProjType = new Fl_Select_Browser(14, 80, 150, 100);
	m_pProjType->add("@bAssembly .CO");
	m_pProjType->add("Assembly .obj");
	m_pProjType->add("Assembly ROM");
	m_pProjType->add("Library .lib");
	m_pProjType->add("BASIC");
	m_pProjType->callback(browse_cb);
	m_pProjType->value(1);

	// Creae location edit field & browse button
	o = new Fl_Box(10, 190, 150, 20, "Location");
	o->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);
	m_pLocation = new Fl_File_Input(14,210, 300,35,"");
	m_pLocation->value("./Projects/");
	b = new Fl_Button(324, 210, 35, 35, "...");
	b->callback(cb_SelLocation);
	b->user_data(this);

	// Text for target device
	o = new Fl_Box(180, 10, 100, 20, "Target Model");
	o->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);

	// Create radio buttons for each model
	m_pM100 = new Fl_Round_Button(200, 35, 100, 20, "Model 100");
	m_pM100->type(FL_RADIO_BUTTON);
	m_pM100->value(1);
	m_pM102 = new Fl_Round_Button(200, 60, 100, 20, "Model 102");
	m_pM102->type(FL_RADIO_BUTTON);
	m_pT200 = new Fl_Round_Button(200, 85, 100, 20, "Model 200");
	m_pT200->type(FL_RADIO_BUTTON);
	m_pPC8201 = new Fl_Round_Button(200, 110, 100, 20, "Model PC-8201");
	m_pPC8201->type(FL_RADIO_BUTTON);
    //JV
	m_pKC85 = new Fl_Round_Button(200, 135, 100, 20, "Model KC85");
	m_pKC85->type(FL_RADIO_BUTTON);
	// Create an Ok button
	m_pOk = new Fl_Button(60, 265, 90, 30, "OK");
	m_pOk->callback(cb_okNewProject);
	m_pOk->user_data(this);

	// Create a Cancel button
	m_pCancel = new Fl_Button(200, 265, 90, 30, "Cancel");
	m_pCancel->callback(cb_cancelNewProject);
	m_pCancel->user_data(this);

	m_pWnd->end();
}

VT_NewProject::~VT_NewProject()
{
	if (m_pWnd != NULL)
		delete m_pWnd;
}

void VT_NewProject::show(void)
{
	if (m_pWnd != NULL)
		m_pWnd->show();
}

void VT_NewProject::hide(void)
{
	if (m_pWnd != NULL)
		m_pWnd->hide();
}

const char * VT_NewProject::getProjName(void)
{
	if (m_pProjName == NULL)
		return NULL;

	return m_pProjName->value();
}

int VT_NewProject::getProjType(void)
{
	if (m_pProjType == NULL)
		return 0;

	return m_pProjType->value() - 1;
}

int VT_NewProject::visible(void)
{
	return m_pWnd->visible();
}

const char * VT_NewProject::getLocation(void)
{
	if (m_pLocation == NULL)
		return NULL;

	return m_pLocation->value();
}

void VT_NewProject::setLocation(char *pPath)
{
	if (m_pLocation == NULL)
		return;

	m_pLocation->value(pPath);
}

int VT_NewProject::getTargetModel()
{
	if (m_pM100->value() == 1)
		return MODEL_M100;
	else if (m_pM102->value() == 1)
		return MODEL_M102;
	else if (m_pT200->value() == 1)
		return MODEL_T200;
	else if (m_pPC8201->value() == 1)
		return MODEL_PC8201;
	else if (m_pKC85->value() == 1)
		return MODEL_KC85;

	return -1;
}

/*
==============================================================================
ProjectSettings dialog box functions defined below.  This dialog is uses to
set the assembler, linker, and other settings for the active project.
==============================================================================
*/
void cb_settings_cancel(Fl_Widget* w, void*)
{
	VT_ProjectSettings* pProj;

	pProj = (VT_ProjectSettings*) w->user_data();
	pProj->hide();
}

void cb_settings_ok(Fl_Widget* w, void*)
{
	VT_ProjectSettings*	pProj;
	VT_Project*			pProject;

	// Get a pointer to the projectSettings object
	pProj = (VT_ProjectSettings*) w->user_data();
	if (pProj == NULL)
		return;
	pProject = pProj->m_pProject;

	// Test the validity of the IncludePath

	// Test the validity of the Defines

	// Test the validity of the LinkPath

	// Test the validity of the LinkLibs

	// Update the General Options
	pProject->m_ProjectType = pProj->getProjType();
	pProject->m_TargetModel = pProj->getTargetModel();
	pProject->m_AutoLoad = pProj->getAutoLoad();
	pProject->m_UpdateHIMEM = pProj->getUpdateHIMEM();
	pProject->m_CreateLoader = pProj->getCreateLoader();
	pProject->m_LoaderFilename = pProj->getLoaderFilename();

	// Update the Assembler Options
	pProject->AsmDebugInfo(pProj->getAsmDebugInfo());
	pProject->AsmListing(pProj->getAsmListing());
	pProject->BrowseInfo(pProj->getBrowseInfo());
	pProject->AutoExtern(pProj->getAutoExtern());
	pProject->m_IncludePath = pProj->getIncludeDirs();
	pProject->m_Defines = pProj->getDefines();

	// Update the Linker Options
	pProject->LinkDebugInfo(pProj->getLinkDebugInfo());
	pProject->MapFile(pProj->getMapFile());
	pProject->Flash(pProj->getFlash());
	pProject->m_LinkPath = pProj->getLinkPath();
	pProject->m_LinkLibs = pProj->getLinkObjs();
	pProject->m_LinkScript = pProj->getLinkScript();
	pProject->m_OutputName = pProj->getOutputName();
    pProject->CustomRomSize(pProj->getCustomRomSize(), pProj->getRomBytes());

	// Update the profiles
	pProj->SaveProfiles();
	for (int c = 0; c < VT_PRJ_PROFILES; c++)
		pProject->m_Profiles[c] = pProj->m_Profiles[c];

	// Hide the window to end the session
	pProj->m_pProject->m_Dirty = 1;
	pProj->hide();
}

void cb_AutoLoad(Fl_Widget* w, void*)
{
	VT_ProjectSettings*		pProj;

	pProj = (VT_ProjectSettings*) w->user_data();
	if (pProj == NULL)
		return;

	pProj->EnableUpdateHIMEM(pProj->getAutoLoad());
}

/*
==============================================================================
Project profiles: the models that have a profile, in the order shown.
==============================================================================
*/
static const struct { int model; const char* name; } gProfileModels[] = {
	{ MODEL_M100,	"Model 100" },
	{ MODEL_M102,	"Model 102" },
	{ MODEL_T200,	"Model 200" },
	{ MODEL_PC8201,	"PC-8201" },
	{ MODEL_KC85,	"KC85" },
};
#define PROFILE_MODEL_COUNT	(int) (sizeof(gProfileModels) / sizeof(gProfileModels[0]))

static int gLastSettingsPage = 0;

static void cb_settings_page(Fl_Widget* w, void* pOpaque)
{
	Fl_Hold_Browser* pBrowser = (Fl_Hold_Browser*) w;
	if (pBrowser->value() > 0)
		((VT_ProjectSettings*) pOpaque)->ShowPage(pBrowser->value() - 1);
}

static void cb_settings_profile(Fl_Widget* w, void* pOpaque)
{
	((VT_ProjectSettings*) pOpaque)->ProfileChanged();
}

static void cb_settings_target(Fl_Widget* w, void* pOpaque)
{
	((VT_ProjectSettings*) pOpaque)->TargetChanged();
}

/* Profile text in the dialog is one NAME=VALUE per line; in the project it
   is stored like the Defines field, "NAME=VALUE;NAME=VALUE" */
static MString profile_to_lines(const MString& vars)
{
	MString lines = vars;
	lines.Replace(';', '\n');
	return lines;
}

static MString profile_from_lines(const char* pText)
{
	std::string	out, line;
	const char*	p = pText;

	while (1)
	{
		if (*p == '\n' || *p == '\r' || *p == '\0')
		{
			// Trim the line and drop blank ones
			size_t first = line.find_first_not_of(" \t");
			size_t last = line.find_last_not_of(" \t");
			if (first != std::string::npos)
			{
				if (!out.empty())
					out += ";";
				out += line.substr(first, last - first + 1);
			}
			line.clear();
			if (*p == '\0')
				break;
		}
		else
			line += *p;
		p++;
	}
	return MString(out.c_str());
}

VT_ProjectSettings::VT_ProjectSettings(VT_Project *pProj)
{
	Fl_Box*				o;
	Fl_Group*			g;
	int					c;

	// Set flag indicating project parameters not valid yet.
	m_makeProj = FALSE;
	m_pProject = pProj;
	for (c = 0; c < VT_PRJ_PROFILES; c++)
		m_Profiles[c] = pProj->m_Profiles[c];

	// Window layout: a list of sections on the left, the selected section's
	// page on the right and the buttons along the bottom.  The window can be
	// resized; the pages and their edit fields grow with it.
	const int W = 600, H = 440;
	const int PX = 150, PY = 10, PW = W - PX - 10, PH = H - 60;
	const int IW = PW - 30;					/* width of the edit fields */
#define X(x)	(PX + (x) - 10)
#define Y(y)	((y) - 5)

	m_pWnd = new Fl_Double_Window(100, 150, W, H, "Project Settings");

	m_pPages = new Fl_Hold_Browser(10, PY, PX - 20, PH);
	m_pPages->add("General");
	m_pPages->add("Assembler");
	m_pPages->add("Linker");
	m_pPages->add("Profiles");
	m_pPages->callback(cb_settings_page, this);
	m_pPages->when(FL_WHEN_CHANGED);

	// ===== General page =====
	g = m_pPage[0] = new Fl_Group(PX, PY, PW, PH, "General");
	g->box(FL_ENGRAVED_BOX);
	g->labelfont(FL_HELVETICA_BOLD);
	g->align(FL_ALIGN_TOP_LEFT | FL_ALIGN_INSIDE);

	// Text for the project type
	o = new Fl_Box(X(20), Y(50), 100, 20, "Project Type");
	o->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);

	// Create a browser
	m_pProjType = new Fl_Select_Browser(X(24), Y(75), 150, 100);
	m_pProjType->add("Assembly .CO");
	m_pProjType->add("Assembly .obj");
	m_pProjType->add("Assembly ROM");
	m_pProjType->add("Library .lib");
	m_pProjType->add("BASIC");
	m_pProjType->callback(browse_cb, this);
	m_pProjType->value(m_pProject->m_ProjectType+1);

	// Text for target device
	o = new Fl_Box(X(200), Y(50), 100, 20, "Target Model");
	o->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);

	// Create radio buttons for each model
	m_pM100 = new Fl_Round_Button(X(210), Y(75), 150, 20, "Model 100");
	m_pM100->type(FL_RADIO_BUTTON);
	if (m_pProject->m_TargetModel == MODEL_M100)
		m_pM100->value(1);
	m_pM102 = new Fl_Round_Button(X(210), Y(100), 150, 20, "Model 102");
	m_pM102->type(FL_RADIO_BUTTON);
	if (m_pProject->m_TargetModel == MODEL_M102)
		m_pM102->value(1);
	m_pT200 = new Fl_Round_Button(X(210), Y(125), 150, 20, "Model 200");
	m_pT200->type(FL_RADIO_BUTTON);
	if (m_pProject->m_TargetModel == MODEL_T200)
		m_pT200->value(1);
	m_pPC8201 = new Fl_Round_Button(X(210), Y(150), 150, 20, "Model PC-8201");
	m_pPC8201->type(FL_RADIO_BUTTON);
	if (m_pProject->m_TargetModel == MODEL_PC8201)
		m_pPC8201->value(1);
	m_pKC85 = new Fl_Round_Button(X(210), Y(175), 150, 20, "Model KC85");
	m_pKC85->type(FL_RADIO_BUTTON);
	if (m_pProject->m_TargetModel == MODEL_KC85)
		m_pKC85->value(1);
	m_pM100->callback(cb_settings_target, this);
	m_pM102->callback(cb_settings_target, this);
	m_pT200->callback(cb_settings_target, this);
	m_pPC8201->callback(cb_settings_target, this);
	m_pKC85->callback(cb_settings_target, this);

	// Create checkbox for AutoLoad
	m_pAutoLoad  = new Fl_Check_Button(X(24), Y(205), 250, 20, "Load to Emulation after assembly");
	m_pAutoLoad->value(m_pProject->m_AutoLoad);
	m_pAutoLoad->callback(cb_AutoLoad);
	m_pAutoLoad->user_data(this);

	m_pUpdateHIMEM = new Fl_Check_Button(X(44), Y(230), 250, 20, "Update HIMEM automatically");
	m_pUpdateHIMEM->value(m_pProject->m_UpdateHIMEM);
	if (m_pProject->m_AutoLoad == 0)
		EnableUpdateHIMEM(FALSE);

	// Create checkbox for Create BASIC loader
	m_pCreateLoader = new Fl_Check_Button(X(24), Y(260), 250, 20, "Create BASIC loader");
	m_pCreateLoader->value(m_pProject->m_CreateLoader);

	// Create edit field for loader filename
	o = new Fl_Box(X(44), Y(280), 200, 20, "BASIC Loader Filename");
	o->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);
	m_pLoaderFilename = new Fl_Input(X(44), Y(300), IW - 24, 20, "");
	m_pLoaderFilename->value((const char *) m_pProject->m_LoaderFilename);

	// Below everything: grows with the window, so the fields widen
	o = new Fl_Box(X(130), Y(330), PW - 130, PY + PH - Y(330) - 5);
	g->resizable(o);
	g->end();

	// ===== Assembler page =====
	g = m_pPage[1] = new Fl_Group(PX, PY, PW, PH, "Assembler");
	g->box(FL_ENGRAVED_BOX);
	g->labelfont(FL_HELVETICA_BOLD);
	g->align(FL_ALIGN_TOP_LEFT | FL_ALIGN_INSIDE);

	// Create checkboxes
	m_pAsmDebugInfo = new Fl_Check_Button(X(20), Y(50), 165, 20, "Generate Debug Info");
	m_pAsmDebugInfo->value(m_pProject->AsmDebugInfo());
	m_pList = new Fl_Check_Button(X(20), Y(75), 170, 20, "Generate List Files");
	m_pList->value(m_pProject->AsmListing());
	m_pBrowseInfo = new Fl_Check_Button(X(210), Y(50), 165, 20, "Generate Browse Info");
	m_pBrowseInfo->value(m_pProject->BrowseInfo());
	m_pAutoExtern = new Fl_Check_Button(X(210), Y(75), 165, 20, "Automatic Externs");
	m_pAutoExtern->value(m_pProject->AutoExtern());

	// Create edit field for Include Directories
	o = new Fl_Box(X(20), Y(110), 100, 20, "Additional Include Directories");
	o->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);
	m_pIncludeDirs = new Fl_Input(X(20), Y(130), IW, 20, "");
	m_pIncludeDirs->value((const char *) m_pProject->m_IncludePath);

	// Create edit field for Additional Defines
	o = new Fl_Box(X(20), Y(170), 100, 20, "Additional Assembler Defines");
	o->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);
	m_pDefines = new Fl_Input(X(20), Y(190), IW, 20, "");
	m_pDefines->value((const char *) m_pProject->m_Defines);

	o = new Fl_Box(X(20), Y(215), IW, 40,
		"The target's profile variables are added to these defines.");
	o->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE | FL_ALIGN_TOP | FL_ALIGN_WRAP);
	o->labelsize(12);

	o = new Fl_Box(X(130), Y(330), PW - 130, PY + PH - Y(330) - 5);
	g->resizable(o);
	g->end();

	// ===== Linker page =====
	g = m_pPage[2] = new Fl_Group(PX, PY, PW, PH, "Linker");
	g->box(FL_ENGRAVED_BOX);
	g->labelfont(FL_HELVETICA_BOLD);
	g->align(FL_ALIGN_TOP_LEFT | FL_ALIGN_INSIDE);

	// Create checkboxes
	m_pLinkDebugInfo = new Fl_Check_Button(X(20), Y(50), 165, 20, "Generate Debug Info");
	m_pLinkDebugInfo->value(m_pProject->LinkDebugInfo());
	m_pMapFile = new Fl_Check_Button(X(20), Y(75), 170, 20, "Generate Map File");
	m_pMapFile->value(m_pProject->MapFile());
	m_pFlash = new Fl_Check_Button(X(210), Y(50), 165, 20, "FLASH (0xFF fill)");
	m_pFlash->value(m_pProject->Flash());

	// Add edit fields for Code and Data segment addresses
	o = new Fl_Box(X(20), Y(100), 100, 20, "Linker Script");
	o->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);
	m_pLinkScript = new Fl_Input(X(20), Y(120), IW, 20, "");
	m_pLinkScript->value((const char *) m_pProject->m_LinkScript);

	// Create Edit field for Output Name
	o = new Fl_Box(X(20), Y(145), 100, 20, "Output Name");
	o->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);
	m_pOutputName = new Fl_Input(X(20), Y(165), IW, 20, "");
	if (m_pProject->m_OutputName.IsEmpty())
		m_pProject->m_OutputName = m_pProject->m_Name;
	m_pOutputName->value(m_pProject->m_OutputName);

	// Create Edit field for Link libs
	o = new Fl_Box(X(20), Y(190), 100, 20, "Additional Link Objects");
	o->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);
	m_pLinkObjs = new Fl_Input(X(20), Y(210), IW, 20, "");
	m_pLinkObjs->value(m_pProject->m_LinkLibs);

	// Create Edit field for Link Dirs
	o = new Fl_Box(X(20), Y(235), 100, 20, "Additional Object Directories");
	o->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);
	m_pObjPath = new Fl_Input(X(20), Y(255), IW, 20, "");
	m_pObjPath->value(m_pProject->m_LinkPath);

	// Create Edit field for the custom ROM size
	m_pCustomRomSize = new Fl_Check_Button(X(20), Y(285), 200, 20, "Custom OptROM Size");
	m_pCustomRomSize->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);
	m_pCustomRomSize->value(m_pProject->CustomRomSize());
	m_pRomBytes = new Fl_Input(X(20), Y(305), IW, 20, "");
	m_pRomBytes->value(m_pProject->m_RomBytes);

	o = new Fl_Box(X(130), Y(335), PW - 130, PY + PH - Y(335) - 5);
	g->resizable(o);
	g->end();

	// ===== Profiles page =====
	g = m_pPage[3] = new Fl_Group(PX, PY, PW, PH, "Profiles");
	g->box(FL_ENGRAVED_BOX);
	g->labelfont(FL_HELVETICA_BOLD);
	g->align(FL_ALIGN_TOP_LEFT | FL_ALIGN_INSIDE);

	m_pProfile = new Fl_Choice(X(100), Y(45), 160, 25, "Profile for:");
	for (c = 0; c < PROFILE_MODEL_COUNT; c++)
		m_pProfile->add(gProfileModels[c].name);
	m_pProfile->callback(cb_settings_profile, this);

	o = new Fl_Box(X(20), Y(75), IW, 75,
		"Variables for this target model, one NAME=VALUE per line.  When the "
		"project is built for this model, each becomes an assembler and linker "
		"define, and $(NAME) can be used in the path, file and name fields.  "
		"$(MODEL), $(PROJECT) and environment variables work there too.");
	o->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE | FL_ALIGN_TOP | FL_ALIGN_WRAP);
	o->labelsize(12);

	m_pProfileVars = new Fl_Multiline_Input(X(20), Y(155), IW, PY + PH - Y(155) - 15);
	m_pProfileVars->textfont(FL_COURIER);
	g->resizable(m_pProfileVars);
	g->end();

	// Show the target model's profile to begin with
	m_ProfileModel = -1;
	for (c = 0; c < PROFILE_MODEL_COUNT; c++)
		if (gProfileModels[c].model == m_pProject->m_TargetModel)
			m_pProfile->value(c);
	if (m_pProfile->value() < 0)
		m_pProfile->value(0);
	ProfileChanged();

	// ===== Buttons along the bottom, kept at the right =====
	g = new Fl_Group(0, H - 45, W, 45);
	o = new Fl_Box(0, H - 45, W - 160, 45);
	g->resizable(o);
	{
		Fl_Button* b = new Fl_Button(W - 150, H - 40, 65, 30, "Cancel");
		b->callback((Fl_Callback*)cb_settings_cancel);
		b->user_data(this);
	}
	{
		Fl_Return_Button* b = new Fl_Return_Button(W - 75, H - 40, 65, 30, "OK");
		b->callback((Fl_Callback*)cb_settings_ok);
		b->user_data(this);
	}
	g->end();
#undef X
#undef Y

	m_pWnd->end();
	m_pWnd->resizable(m_pPage[0]);
	m_pWnd->size_range(480, 400);

	ShowPage(gLastSettingsPage);
}

VT_ProjectSettings::~VT_ProjectSettings()
{
	delete m_pWnd;
}

/* Show one section's page and select it in the list */
void VT_ProjectSettings::ShowPage(int page)
{
	if (page < 0 || page > 3)
		page = 0;
	for (int c = 0; c < 4; c++)
	{
		if (c == page)
			m_pPage[c]->show();
		else
			m_pPage[c]->hide();
	}
	m_pPages->value(page + 1);
	gLastSettingsPage = page;
}

/* A different profile was picked: keep the edits to the one shown */
void VT_ProjectSettings::ProfileChanged(void)
{
	SaveProfiles();
	int idx = m_pProfile->value();
	if (idx < 0 || idx >= PROFILE_MODEL_COUNT)
		return;
	m_ProfileModel = gProfileModels[idx].model;
	m_pProfileVars->value((const char *) profile_to_lines(m_Profiles[m_ProfileModel]));
}

/* Store the profile being edited back into the dialog's copy */
void VT_ProjectSettings::SaveProfiles(void)
{
	if (m_ProfileModel >= 0 && m_ProfileModel < VT_PRJ_PROFILES)
		m_Profiles[m_ProfileModel] = profile_from_lines(m_pProfileVars->value());
}

/* The target model changed: show its profile */
void VT_ProjectSettings::TargetChanged(void)
{
	int model = getTargetModel();
	for (int c = 0; c < PROFILE_MODEL_COUNT; c++)
	{
		if (gProfileModels[c].model == model)
		{
			m_pProfile->value(c);
			ProfileChanged();
			break;
		}
	}
}

void VT_ProjectSettings::ProjTypeChanged(void)
{
	// Get the new project type
	int			projType = getProjType();
	MString		newExt;

	switch (projType)
	{
		case VT_PROJ_TYPE_CO:	newExt = ".co";  break;
		case VT_PROJ_TYPE_OBJ:	newExt = ".obj"; break;
		case VT_PROJ_TYPE_ROM:	newExt = ".hex"; break;
		case VT_PROJ_TYPE_LIB:	newExt = ".lib"; break;
		case VT_PROJ_TYPE_BA:	newExt = ".bas"; break;
		default:				newExt = "";     break;
	}

	// Get current name from dialog box
	const char * pCurrentName = m_pOutputName->value();
	int len = strlen(pCurrentName);
	char * pNewName = new char[len+1];
	strcpy(pNewName, pCurrentName);

	// Search for an extension marker and remove the old extension if it exists
	char * pOldExt = strrchr(pNewName, '.');
	if (pOldExt != NULL)
		*pOldExt = '\0';
	m_pProject->m_OutputName = pNewName + newExt;
	m_pOutputName->value(m_pProject->m_OutputName);
	delete[] pNewName;
}

void VT_ProjectSettings::show(void)
{
	if (m_pWnd != NULL)
		m_pWnd->show();
}

int VT_ProjectSettings::visible(void)
{
	return m_pWnd->visible();
}

void VT_ProjectSettings::hide(void)
{
	if (m_pWnd != NULL)
		m_pWnd->hide();
}

int VT_ProjectSettings::getProjType(void)
{
	if (m_pProjType == NULL)
		return 0;

	return m_pProjType->value() - 1;
}

int VT_ProjectSettings::getTargetModel()
{
	if (m_pM100->value() == 1)
		return MODEL_M100;
	else if (m_pM102->value() == 1)
		return MODEL_M102;
	else if (m_pT200->value() == 1)
		return MODEL_T200;
	else if (m_pPC8201->value() == 1)
		return MODEL_PC8201;
	else if (m_pKC85->value() == 1)
		return MODEL_KC85;

	return -1;
}

int VT_ProjectSettings::getAutoLoad()
{
	if (m_pAutoLoad == NULL)
		return 0;

	return m_pAutoLoad->value();
}

int VT_ProjectSettings::getUpdateHIMEM()
{
	if (m_pUpdateHIMEM == NULL)
		return 0;

	return m_pUpdateHIMEM->value();
}

int VT_ProjectSettings::getCreateLoader()
{
	if (m_pCreateLoader == NULL)
		return 0;

	return m_pCreateLoader->value();
}

MString VT_ProjectSettings::getLoaderFilename()
{
	if (m_pLoaderFilename == NULL)
		return "";

	return m_pLoaderFilename->value();
}

MString VT_ProjectSettings::getDefines(void)
{
	if (m_pDefines == NULL)
		return "";

	return m_pDefines->value();
}

MString VT_ProjectSettings::getIncludeDirs(void)
{
	if (m_pIncludeDirs == NULL)
		return "";

	return m_pIncludeDirs->value();
}

int VT_ProjectSettings::getAsmDebugInfo(void)
{
	if (m_pAsmDebugInfo == NULL)
		return 0;

	return m_pAsmDebugInfo->value();
}

int VT_ProjectSettings::getAsmListing(void)
{
	if (m_pList == NULL)
		return 0;

	return m_pList->value();
}

int VT_ProjectSettings::getBrowseInfo(void)
{
	if (m_pBrowseInfo == NULL)
		return 0;

	return m_pBrowseInfo->value();
}

int VT_ProjectSettings::getAutoExtern(void)
{
	if (m_pAutoExtern == NULL)
		return 0;

	return m_pAutoExtern->value();
}

int VT_ProjectSettings::getLinkDebugInfo(void)
{
	if (m_pLinkDebugInfo == NULL)
		return 0;

	return m_pLinkDebugInfo->value();
}

int VT_ProjectSettings::getMapFile(void)
{
	if (m_pMapFile == NULL)
		return 0;

	return m_pMapFile->value();
}

int VT_ProjectSettings::getFlash(void)
{
	if (m_pFlash == NULL)
		return 0;

	return m_pFlash->value();
}

int VT_ProjectSettings::getCustomRomSize(void)
{
	if (m_pCustomRomSize == NULL)
		return 0;

	return m_pCustomRomSize->value();
}

MString VT_ProjectSettings::getLinkPath(void)
{
	if (m_pObjPath == NULL)
		return "";

	return m_pObjPath->value();
}

MString VT_ProjectSettings::getRomBytes(void)
{
	if (m_pRomBytes == NULL)
		return "";

	return m_pRomBytes->value();
}

MString VT_ProjectSettings::getLinkObjs(void)
{
	if (m_pLinkObjs == NULL)
		return "";

	return m_pLinkObjs->value();
}

MString VT_ProjectSettings::getOutputName(void)
{
	if (m_pOutputName == NULL)
		return "";

	return m_pOutputName->value();
}

MString VT_ProjectSettings::getLinkScript(void)
{
	if (m_pLinkScript == NULL)
		return "";

	return m_pLinkScript->value();
}

void VT_ProjectSettings::EnableUpdateHIMEM(int enable)
{
	// Insure the pointer is not NULL
	if (m_pUpdateHIMEM == NULL)
		return;

	if (enable)
		m_pUpdateHIMEM->activate();
	else
		m_pUpdateHIMEM->deactivate();
}

/*
========================================================================
VT_Project implementation routines.
========================================================================
*/
void VT_Project::AsmDebugInfo(int enable)
{
	if (enable)
		AddAsmOption((char *) "-g");
	else
		RemoveAsmOption((char *) "-g");
}

int VT_Project::AsmDebugInfo(void) const
{
	return m_AsmOptions.Find((char *) "-g", 0) != -1;
}

void VT_Project::AsmListing(int enable)
{
	if (enable)
		AddAsmOption((char *) "-t");
	else
		RemoveAsmOption((char *) "-t");
}

int VT_Project::AsmListing(void) const
{
	return m_AsmOptions.Find((char *) "-t", 0) != -1;
}

void VT_Project::BrowseInfo(int enable)
{
	if (enable)
		AddAsmOption((char *) "-b");
	else
		RemoveAsmOption((char *) "-b");
}

int VT_Project::BrowseInfo(void) const
{
	return m_AsmOptions.Find((char *) "-b", 0) != -1;
}

void VT_Project::AutoExtern(int enable)
{
	if (enable)
		AddAsmOption((char *) "-e");
	else
		RemoveAsmOption((char *) "-e");
}

int VT_Project::AutoExtern(void) const
{
	return m_AsmOptions.Find((char *) "-e", 0) != -1;
}

void VT_Project::AddAsmOption(char* pOpt)
{
	int		index;

	// Determine if option already exists in m_AsmOptions
	index = m_AsmOptions.Find(pOpt, 0);
	if (index != -1)
		return;

	// Append option to end of the m_AsmOptions string
	m_AsmOptions = m_AsmOptions + (char *) " " + pOpt;
}

void VT_Project::RemoveAsmOption(char* pOpt)
{
	int		index;
	MString	temp;

	// Determin if option already exists in m_AsmOptions
	index = m_AsmOptions.Find(pOpt, 0);
	if (index == -1)
		return;

	// Need to remove option from the m_AsmOptons string
	temp = m_AsmOptions.Left(index);
	temp.Trim();
	if (m_AsmOptions.GetLength() > index + 2)
		temp += m_AsmOptions.Right(m_AsmOptions.GetLength() - (index + 2));

	// Assign new m_AsmOptions
	m_AsmOptions = temp;
}

void VT_Project::AddLinkOption(const char* pOpt)
{
	int		index;

	// Determine if option already exists in m_AsmOptions
	index = m_LinkOptions.Find(pOpt, 0);
	if (index != -1)
		return;

	// Append option to end of the m_AsmOptions string
	m_LinkOptions = m_LinkOptions + (char *) " " + pOpt;
}

void VT_Project::RemoveLinkOption(char* pOpt, int param)
{
	int		index, len = 2, size;
	MString	temp;

	// Determin if option already exists in m_AsmOptions
	index = m_LinkOptions.Find(pOpt, 0);
	if (index == -1)
		return;

    // Test if we need to trim an option parameter also
    size = m_LinkOptions.GetLength();
    if (param)
    {
        while (size > index + len && m_LinkOptions[index+len] == ' ')
            len++;
        while (size > index + len && m_LinkOptions[index+len] != ' ')
            len++;
    }

	// Need to remove option from the m_AsmOptons string
	temp = m_LinkOptions.Left(index);
	temp.Trim();
	if (size > index + len)
		temp += m_LinkOptions.Right(m_LinkOptions.GetLength() - (index + len));

	// Assign new m_AsmOptions
	m_LinkOptions = temp;
}

void VT_Project::LinkDebugInfo(int enable)
{
	if (enable)
		AddLinkOption((char *) "-g");
	else
		RemoveLinkOption((char *) "-g");
}

int VT_Project::LinkDebugInfo(void) const
{
	return m_LinkOptions.Find((char *) "-g", 0) != -1;
}

void VT_Project::MapFile(int enable)
{
	if (enable)
		AddLinkOption((char *) "-m");
	else
		RemoveLinkOption((char *) "-m");
}

int VT_Project::MapFile(void) const
{
	return m_LinkOptions.Find((char *) "-m", 0) != -1;
}

void VT_Project::Flash(int enable)
{
	if (enable)
		AddLinkOption((char *) "-f");
	else
		RemoveLinkOption((char *) "-f");
}

int VT_Project::Flash(void) const
{
	return m_LinkOptions.Find((char *) "-f", 0) != -1;
}

void VT_Project::CustomRomSize(int enable, MString bytes)
{
	MString str;

	if (enable)
	{
		str = "-b ";
		str += bytes;
		AddLinkOption((const char *) str);
	}
	else
		RemoveLinkOption((char *) "-b", 1);
}

int VT_Project::CustomRomSize(void)
{
    int index;

	if ((index = m_LinkOptions.Find((char *) "-b", 0)) == -1)
        return 0;

    m_RomBytes = "";
    index += 2;
    while (index < m_LinkOptions.GetLength() && m_LinkOptions[index] == ' ')
        index++;

    while (index < m_LinkOptions.GetLength() && m_LinkOptions[index] != ' ')
        m_RomBytes += m_LinkOptions[index++];
    
    return 1;
}

/*
========================================================================
Saves the project to the project file.
========================================================================
*/
/*
========================================================================
Profiles: the variables of the target model's profile.
========================================================================
*/
MString VT_Project::ProfileVars(void) const
{
	if (m_TargetModel < 0 || m_TargetModel >= VT_PRJ_PROFILES)
		return MString("");
	return m_Profiles[m_TargetModel];
}

/*
========================================================================
Replace each $(NAME) in str: first from the target's profile, then
$(MODEL) and $(PROJECT), then the environment.  Unknown names become
empty.
========================================================================
*/
MString VT_Project::Expand(const MString& str) const
{
	std::string		in = (const char *) str, out, vars = (const char *) ProfileVars();
	size_t			pos = 0, start, end;

	while ((start = in.find("$(", pos)) != std::string::npos &&
		(end = in.find(')', start + 2)) != std::string::npos)
	{
		std::string	name = in.substr(start + 2, end - start - 2);
		std::string	value;
		int			found = FALSE;

		out += in.substr(pos, start - pos);

		// Look for NAME=VALUE in the profile
		size_t p = 0;
		while (p <= vars.size())
		{
			size_t semi = vars.find(';', p);
			if (semi == std::string::npos)
				semi = vars.size();
			std::string def = vars.substr(p, semi - p);
			size_t eq = def.find('=');
			std::string defName = def.substr(0, eq);
			if (defName == name)
			{
				value = (eq == std::string::npos) ? "" : def.substr(eq + 1);
				found = TRUE;
				break;
			}
			p = semi + 1;
		}

		if (!found && name == "MODEL")
		{
			char model[16] = "";
			get_model_string(model, m_TargetModel);
			value = model;
			found = TRUE;
		}
		if (!found && name == "PROJECT")
		{
			value = (const char *) m_Name;
			found = TRUE;
		}
		if (!found && !name.empty())
		{
			const char* pEnv = getenv(name.c_str());
			if (pEnv != NULL)
				value = pEnv;
		}

		out += value;
		pos = end + 1;
	}
	out += in.substr(pos);
	return MString(out.c_str());
}

/*
========================================================================
The defines for a build: the project's defines followed by the
target profile's variables.
========================================================================
*/
MString VT_Project::BuildDefines(void) const
{
	MString		defines = Expand(m_Defines);
	MString		vars = ProfileVars();

	if (!vars.IsEmpty())
	{
		if (!defines.IsEmpty())
			defines = defines + (char *) ";";
		defines = defines + vars;
	}
	return defines;
}

void VT_Project::SaveProject(void)
{
	FILE*			fd;
	char			fullPath[512];
	char			model[10];
	int				count, c;
	VT_IdeGroup*	pGroup;

	// Create the path
	sprintf(fullPath, "%s/%s.prj", (const char *) m_RootPath,
		(const char *) m_Name);

	// Try to open the file for write mode
	if ((fd = fopen(fullPath, "w+")) == NULL)
	{
		// Error opening file!!
		fl_alert("Error opening project file for write mode!");
		return;
	}

	// Write header information
	fprintf(fd, "NAME=%s\n", (const char *) m_Name);
	fprintf(fd, "INCLPATH=%s\n", (const char *) m_IncludePath);
	fprintf(fd, "DEFINES=%s\n", (const char *) m_Defines);
	fprintf(fd, "LINKPATH=%s\n", (const char *) m_LinkPath);
	fprintf(fd, "LINKLIBS=%s\n", (const char *) m_LinkLibs);
	fprintf(fd, "LINKSCRIPT=%s\n", (const char *) m_LinkScript);
	fprintf(fd, "ASMOPT=%s\n", (const char *) m_AsmOptions);
	fprintf(fd, "LINKOPT=%s\n", (const char *) m_LinkOptions);
	fprintf(fd, "OUTPUTNAME=%s\n", (const char *) m_OutputName);
	fprintf(fd, "TYPE=%s\n", gProjectTypes[m_ProjectType]);
	get_model_string(model, m_TargetModel);
	fprintf(fd, "TARGET=%s\n", model);
	fprintf(fd, "AUTOLOAD=%d\n", m_AutoLoad);
	fprintf(fd, "UPDATEHIMEM=%d\n", m_UpdateHIMEM);
	fprintf(fd, "CREATELOADER=%d\n", m_CreateLoader);
	fprintf(fd, "LOADERFILENAME=%s\n", (const char *) m_LoaderFilename);

	// Write the profiles that have variables, "PROFILE=model:NAME=VALUE;..."
	for (c = 0; c < VT_PRJ_PROFILES; c++)
	{
		if (m_Profiles[c].IsEmpty())
			continue;
		model[0] = '\0';
		get_model_string(model, c);
		if (model[0] != '\0')
			fprintf(fd, "PROFILE=%s:%s\n", model, (const char *) m_Profiles[c]);
	}
	fprintf(fd, "\n");

	// Write group information to the file
	count = m_Groups.GetSize();
	for (c = 0; c < count; c++)
	{
		pGroup = (VT_IdeGroup*) m_Groups[c];
		WriteGroupToFile(pGroup, fd);
	}

	m_Dirty = 0;
	fclose(fd);
}

/*
========================================================================
Write a VT_Group to the file along with all childreen.  Called 
recursively.
========================================================================
*/
void VT_Project::WriteGroupToFile(VT_IdeGroup* pGroup, FILE* fd)
{
	int				x, objs;
	VT_IdeSource*	pObj;
	MString			temp;

	fprintf(fd, "GROUP=%s\n", (const char *) pGroup->m_Name);
	fprintf(fd, "FILESPEC=%s\n", (const char *) pGroup->m_Filespec);

	// Write objects
	objs = pGroup->m_Objects.GetSize();
	for (x = 0; x < objs; x++)
	{
		pObj = (VT_IdeSource*) pGroup->m_Objects[x];
		if (strcmp(pObj->GetClass()->m_ClassName, "VT_IdeGroup") == 0)
			WriteGroupToFile((VT_IdeGroup *) pObj, fd);
		else
		{
			pObj->m_Name.Replace('\\', '/');
			temp = MakePathRelative(pObj->m_Name, m_RootPath);
			fprintf(fd, "SOURCE=%s\n", (const char *) temp);
		}
	}

	// End the group
	fprintf(fd, "ENDGROUP\n\n");
}

/*
===============================================================================
This routine returns a string which is the relative form of the given path
realtive to the relTo path.  The routine detects both relativeness in bot
directions and uses '..' as necessary in the returned string.
===============================================================================
*/
MString VT_Project::MakePathRelative(const MString& path, const MString& relTo)
{
	int				c;
	int				lenPath, lenRel;	// Length of each string
	int				lastRelBranch;		// Index of last '/' in relTo
	int				lastMatch;
	MString			temp;
	int				slashIndex = 0;

	// Determine if path is already relative
	if ((path.Left(2) == "./") || (path.Left(3) == "../"))
		return path;
	if (path.Find((char *) "/", 0) == -1)
		return path;
	if (path[1] == ':')
		slashIndex = 2;
	if (path[slashIndex] != '/')
		return path;

	// Find the location of the last '/' in each string
	lastRelBranch = relTo.ReverseFind('/');
	lenPath = path.GetLength();
	lenRel = relTo.GetLength();

	// Start at beginning of string and compare each path segment
	// to find the first location where they don't match
	c = lastMatch = 0;
	while ((c != lenPath) && (c != lenRel))
	{
		// Test 
#ifdef WIN32
		if (tolower(path[c]) != tolower(relTo[c]))
			break;
#else
		if (path[c] != relTo[c])
			break;
#endif
		if (path[c] == '/')
			lastMatch = c;
		c++;
	}
	// Determine if the last branch is identical.  This must be done because
	// the loop could have exited simply becuase we came to the end of one of
	// the 2 strings:
	if (((c == lenPath) && (relTo[c] == '/')) || ((path[c] == '/') && (c == lenRel)))
		lastMatch = c;

	// Okay, now we know where the path's are different, scan through the
	// relTo path to determine how many '../' entries we need, if any
	c = lastMatch;
	while (c != lenRel)
	{
		if (c == lastRelBranch)
		{
			temp += (char *) "../";				// Add another 'prev dir' indicator
			break;						// At last branch...exit
		}
		// Check for a directory specifier
		if (relTo[c] == '/')
		{
			temp += (char *) "../";
		}
		c++;
	}

	// Now append the remainder of the path from the lastMatch point
	c = lastMatch;
	if (path[c] == '/')
		c++;
	while (c < lenPath)
	{
		temp += path[c++];
	}

	return temp;
}

/*
========================================================================
Tests if the specified filename is in the project under any group or
subgroup.
========================================================================
*/
int VT_Project::TestIfFileInProject(MString& filename)
{
	int				c, count;
	VT_IdeGroup*	pGroup;

	// Loop for all the parent group entries
	count = m_Groups.GetSize();
	for (c = 0; c < count; c++)
	{
		pGroup = (VT_IdeGroup *) m_Groups[c];
		if (TestIfFileInGroup(pGroup, filename))
			return TRUE;
	}

	return FALSE;
//	return m_LinkOptions.Find((char *) "-i", 0) != -1;
}

/*
========================================================================
Tests if the specified filename is in the group specified or in any
subgroups.
========================================================================
*/
int VT_Project::TestIfFileInGroup(VT_IdeGroup* pGroup, MString& filename)
{
	int				c, count;
	VT_IdeGroup*	pSubGroup;
	VT_IdeSource*	pSource;
	MString			file;

	// Convert filename to lowercase if WIN32
	file = MakePathRelative(filename, m_RootPath);
#ifdef WIN32
	file.MakeLower();
	file.Replace('\\', '/');
#endif
	// Loop for all the parent group entries
	count = pGroup->m_Objects.GetSize();
	for (c = 0; c < count; c++)
	{
		if (strcmp(pGroup->m_Objects[c]->GetClass()->m_ClassName, "VT_IdeGroup") == 0)
		{
			// Item is a sub  group.  Search the subgroup
			pSubGroup = (VT_IdeGroup *) pGroup->m_Objects[c];
			if (TestIfFileInGroup(pSubGroup, filename))
				return TRUE;
		}
		else
		{
			// Item is a source.  Test for match
			pSource = (VT_IdeSource *) pGroup->m_Objects[c];
			MString temp = pSource->m_Name;

#ifdef WIN32
			temp.MakeLower();
#endif
			if (temp == file)
				return TRUE;
		}
	}

	return FALSE;
}
