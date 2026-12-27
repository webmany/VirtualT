/* instance.cpp */

/*
 * Lets several copies of VirtualT run at the same time.
 *
 * VirtualT keeps the RAM, REX flash, etc. in files that it loads at the start
 * and writes back at exit, and its settings in one preferences file.  Two
 * copies using the same files would overwrite each other's work.  So each
 * running copy claims a number with a lock file kept beside the preferences:
 *
 *   Copy 1 uses the usual preferences and emulation folder.
 *   Copy N uses "virtualt-N.prefs" and the folder "instanceN" inside the usual
 *   emulation folder.  Both are made, as duplicates of copy 1's, the first
 *   time that number is used, and are kept from then on.
 *
 * The system drops the lock when the program ends, even if it crashes.
 */

#include <FL/Fl.H>
#include <FL/Fl_Preferences.H>
#include <FL/fl_ask.H>
#include <FL/fl_utf8.h>
#include <FL/filename.H>
#include <new>
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <sys/types.h>
#include <sys/stat.h>
#ifdef WIN32
#include <windows.h>
#include <direct.h>
#else
#include <unistd.h>
#include <fcntl.h>
#include <sys/file.h>
#endif

#include "VirtualT.h"
#include "m100emu.h"
#include "setup.h"
#include "instance.h"

extern Fl_Preferences	virtualt_prefs;

extern "C" {
extern char		path[512];
int				gInstance = 1;
int				gInstanceRequested = 0;
char			gBasePath[512];
}

enum { LOCK_OK, LOCK_BUSY, LOCK_ERROR };

/*
=============================================================================
instance_error:	Reports a problem that stops VirtualT from starting.
=============================================================================
*/
static void instance_error(const char* msg)
{
	fprintf(stderr, "virtualt: %s\n", msg);
#ifdef WIN32
	/* A Windows GUI program has no stderr to see */
	if (!gNoGUI)
		fl_alert("%s", msg);
#endif
}

/*
=============================================================================
prefs_name:	Gives the application name for a copy's preferences.
=============================================================================
*/
static void prefs_name(char* name, int size, int instance)
{
	if (instance == 1)
		snprintf(name, size, "virtualt");
	else
		snprintf(name, size, "virtualt-%d", instance);
}

/*
=============================================================================
lock_instance:	Tries to claim a copy number.  The lock is never released: it
				lasts until the process ends.
=============================================================================
*/
static int lock_instance(const char* prefs_dir, int instance)
{
	char	name[32];
	char	file[FL_PATH_MAX + 64];

	prefs_name(name, sizeof(name), instance);
	snprintf(file, sizeof(file), "%s%s.lock", prefs_dir, name);

#ifdef WIN32
	wchar_t	wfile[FL_PATH_MAX + 64];
	if (!MultiByteToWideChar(CP_UTF8, 0, file, -1, wfile, FL_PATH_MAX + 64))
		return LOCK_ERROR;

	/* Share mode 0: nobody else can open it while we have it open */
	HANDLE h = CreateFileW(wfile, GENERIC_WRITE, 0, NULL, OPEN_ALWAYS,
		FILE_ATTRIBUTE_NORMAL, NULL);
	if (h != INVALID_HANDLE_VALUE)
		return LOCK_OK;
	return GetLastError() == ERROR_SHARING_VIOLATION ? LOCK_BUSY : LOCK_ERROR;
#else
	/* Close on exec, or a program we start could keep the lock after us */
	int fd = open(file, O_RDWR | O_CREAT | O_CLOEXEC, 0644);
	if (fd < 0)
		return LOCK_ERROR;
	if (flock(fd, LOCK_EX | LOCK_NB) == 0)
		return LOCK_OK;

	int busy = (errno == EWOULDBLOCK);
	close(fd);
	return busy ? LOCK_BUSY : LOCK_ERROR;
#endif
}

/*
=============================================================================
copy_stream:	Copies one open file to another and closes both.
=============================================================================
*/
static int copy_stream(FILE* in, FILE* out)
{
	char	buf[16384];
	size_t	len;
	int		ok = TRUE;

	while ((len = fread(buf, 1, sizeof(buf), in)) > 0)
	{
		if (fwrite(buf, 1, len, out) != len)
		{
			ok = FALSE;
			break;
		}
	}
	if (ferror(in))
		ok = FALSE;
	fclose(in);
	if (fclose(out) != 0)
		ok = FALSE;
	return ok;
}

/*
=============================================================================
copy_file:	Copies a file.  A source that doesn't exist is not an error.
=============================================================================
*/
static int copy_file(const char* from, const char* to)
{
	FILE*	in;
	FILE*	out;

	if ((in = fopen(from, "rb")) == NULL)
		return TRUE;
	if ((out = fopen(to, "wb")) == NULL)
	{
		fclose(in);
		return FALSE;
	}
	return copy_stream(in, out);
}

static int make_dir(const char* dir)
{
#ifdef WIN32
	return (_mkdir(dir) == 0) || (errno == EEXIST);
#else
	return (mkdir(dir, 0755) == 0) || (errno == EEXIST);
#endif
}

/*
=============================================================================
model_file:	Makes the name of a file in a model's folder, for the copy whose
			emulation folder is given.
=============================================================================
*/
static void model_file(char* out, const char* folder, int model, const char* name)
{
	char	save[512];

	strcpy(save, path);
	strcpy(path, folder);
	if (name == NULL)
		get_rom_path(out, model);
	else
	{
		get_emulation_path(out, model);
		strcat(out, name);
	}
	strcpy(path, save);
}

/*
=============================================================================
make_folder:	Makes the emulation folder for a new copy, with duplicates of
				the first copy's ROMs and memory files.
=============================================================================
*/
static int make_folder(const char* folder)
{
	static const char* names[] = { NULL /* ROM */, "RAM.bin", "QUAD.bin",
		"remem.bin", "rampac.bin", "rex_flash.bin", "rex2_ram.bin" };
	char	from[600], to[600];
	int		model;
	size_t	c;

	if (!make_dir(folder))
		return FALSE;

	for (model = MODEL_M100; model <= MODEL_PC8300; model++)
	{
		/* Models with no ROM yet are left for check_installation */
		struct stat	st;
		model_file(from, gBasePath, model, NULL);
		if (stat(from, &st) != 0)
			continue;

		model_file(to, folder, model, "");
		to[strlen(to) - 1] = '\0';
		if (!make_dir(to))
			return FALSE;

		for (c = 0; c < sizeof(names) / sizeof(names[0]); c++)
		{
			model_file(from, gBasePath, model, names[c]);
			model_file(to, folder, model, names[c]);
			if (!copy_file(from, to))
				return FALSE;
		}
	}
	return TRUE;
}

/*
=============================================================================
adjust_prefs:	Changes a new copy's preferences, just duplicated from the
				first copy's, so the two don't share anything they can't.
=============================================================================
*/
static int adjust_prefs(const char* folder)
{
	static const char* files[][2] = {
		{ "_ReMemFile",		"remem.bin" },
		{ "_RampacFile",	"rampac.bin" },
		{ "_RexFlashFile",	"rex_flash.bin" },
		{ "_Rex2RamFile",	"rex2_ram.bin" } };
	char	pref[64];
	char	from[256], to[600];
	int		model, c, value, pass;

	/* The memory files, which may be anywhere, become our own.  Copy them all
	   before changing any preference, so a failure leaves nothing to save. */
	for (pass = 0; pass < 2; pass++)
	for (model = MODEL_M100; model <= MODEL_PC8300; model++)
	{
		for (c = 0; c < 4; c++)
		{
			get_model_string(pref, model);
			strcat(pref, files[c][0]);
			virtualt_prefs.get(pref, from, "", sizeof(from) - 1);
			if (from[0] == '\0')
				continue;

			if (pass == 1)
			{
				model_file(to, folder, model, files[c][1]);
				virtualt_prefs.set(pref, to);
				continue;
			}
			model_file(to, folder, model, "");
			to[strlen(to) - 1] = '\0';
			if (!make_dir(to))
				return FALSE;
			model_file(to, folder, model, files[c][1]);
			if (!copy_file(from, to))
				return FALSE;
		}
	}

	/* The emulation folder (macOS reads this one back) */
	virtualt_prefs.set("Path", folder);

	/* A real serial port can't be shared */
	virtualt_prefs.get("ComMode", value, SETUP_COM_NONE);
	if ((value == SETUP_COM_HOST) || (value == SETUP_COM_OTHER))
		virtualt_prefs.set("ComMode", SETUP_COM_NONE);

	/* Nor can the remote control port: use the next ones up */
	virtualt_prefs.get("SocketPort", value, 0);
	if ((value > 0) && (value + gInstance - 1 <= 65535))
		virtualt_prefs.set("SocketPort", value + gInstance - 1);

	virtualt_prefs.flush();
	return TRUE;
}

/*
=============================================================================
select_instance:	Claims a copy number and switches to its preferences and
					emulation folder.  Call it once path is known, before any
					preferences are read.
=============================================================================
*/
int select_instance(void)
{
	char		main_prefs[FL_PATH_MAX], own_prefs[FL_PATH_MAX + 64];
	char		prefs_dir[FL_PATH_MAX];
	char		name[32], msg[700], folder[600];
	char*		pName;
	struct stat	st;
	int			first, last, result = LOCK_BUSY;
	int			new_prefs;

	/* Find the folder the preferences are in */
	main_prefs[0] = '\0';
	virtualt_prefs.filename(main_prefs, sizeof(main_prefs));
	strcpy(prefs_dir, main_prefs);
	pName = (char *) fl_filename_name(prefs_dir);
	*pName = '\0';
	if (prefs_dir[0] != '\0')
		fl_make_path_for_file(main_prefs);

	/* Take the number asked for, or the first one free */
	first = gInstanceRequested ? gInstanceRequested : 1;
	last = gInstanceRequested ? gInstanceRequested : INSTANCE_MAX;
	for (gInstance = first; gInstance <= last; gInstance++)
	{
		result = lock_instance(prefs_dir, gInstance);
		if (result != LOCK_BUSY)
			break;
	}
	if (result == LOCK_BUSY)
	{
		if (gInstanceRequested)
			snprintf(msg, sizeof(msg), "instance %d is already running", gInstanceRequested);
		else
			snprintf(msg, sizeof(msg), "%d copies are already running", INSTANCE_MAX);
		instance_error(msg);
		return FALSE;
	}

	/* With nowhere to keep a lock, run as VirtualT always has */

#ifdef __APPLE__
	/* The first copy's Path preference overrides the folder found */
	virtualt_prefs.get("Path", folder, "", 511);
	if ((folder[0] != '\0') && (stat(folder, &st) == 0))
	{
		strcpy(path, folder);
		if (path[strlen(path) - 1] != '/')
			strcat(path, "/");
	}
#endif
	strcpy(gBasePath, path);
	if (gInstance == 1)
		return TRUE;

	/* File names are kept in 256 bytes all over VirtualT */
	if (path[0] == '\0')
	{
		instance_error("start VirtualT once on its own to choose its folder first");
		return FALSE;
	}
	if (strlen(path) > 210)
	{
		instance_error("the emulation folder's name is too long to run several copies");
		return FALSE;
	}

	/* Make our own emulation folder if this number is new.  It is built under
	   another name, so one left half made is not taken for a good one. */
	snprintf(folder, sizeof(folder), "%sinstance%d", path, gInstance);
	if (stat(folder, &st) != 0)
	{
		char	temp[600];
		snprintf(temp, sizeof(temp), "%sinstance%d.new/", path, gInstance);
		int ok = make_folder(temp);
		temp[strlen(temp) - 1] = '\0';
		if (!ok || (rename(temp, folder) != 0))
		{
			snprintf(msg, sizeof(msg), "could not create the folder %s", folder);
			instance_error(msg);
			return FALSE;
		}
	}
#ifdef WIN32
	strcat(folder, "\\");
#else
	strcat(folder, "/");
#endif

	/* Duplicate the preferences if we have none */
	prefs_name(name, sizeof(name), gInstance);
	snprintf(own_prefs, sizeof(own_prefs), "%s%s.prefs", prefs_dir, name);
	new_prefs = (fl_access(own_prefs, 0) != 0);
	if (new_prefs)
	{
		FILE*	in = fl_fopen(main_prefs, "rb");
		if (in != NULL)
		{
			FILE*	out = fl_fopen(own_prefs, "wb");
			int		ok = FALSE;
			if (out != NULL)
				ok = copy_stream(in, out);
			else
				fclose(in);
			if (!ok)
			{
				fl_unlink(own_prefs);
				instance_error("could not save the preferences for another copy");
				return FALSE;
			}
		}
	}

	/* Point virtualt_prefs at them.  It is a global object used everywhere,
	   and Fl_Preferences can't be told to change files: make it again. */
	virtualt_prefs.~Fl_Preferences();
	new (&virtualt_prefs) Fl_Preferences(Fl_Preferences::USER, "virtualt.", name);

	if (new_prefs && !adjust_prefs(folder))
	{
		fl_unlink(own_prefs);
		instance_error("could not copy the memory files for another copy");
		return FALSE;
	}

	strcpy(path, folder);
	return TRUE;
}
