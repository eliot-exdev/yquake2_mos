/*
 * Copyright (C) 1997-2001 Id Software, Inc.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or (at
 * your option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but
 * WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 *
 * See the GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place - Suite 330, Boston, MA
 * 02111-1307, USA.
 *
 * =======================================================================
 *
 * This file is the starting point of the program. It does some platform
 * specific initialization stuff and calls the common initialization code.
 *
 * =======================================================================
 */

#include <errno.h>
#include <fcntl.h>
#include <libgen.h>
#include <unistd.h>
#include <sys/stat.h>
#ifndef FNDELAY
#define FNDELAY O_NDELAY
#endif

#include "../../common/header/common.h"

void registerHandler(void);
void setCustomCfgDir(const char* dir);

#ifdef __MORPHOS__
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include <errno.h>
#include <proto/dos.h>

#define VERSION "yquake2_mos " YQ2VERSION " (20.12.2026)"
unsigned char versiontag[] = "\0$VER: " VERSION;

/* Minimum stack size, the startup code enlarges the stack if
   needed. The default (4 KB) is far too small: The GL1 renderer
   alone keeps ~320 KB on the stack in R_Upload32() and ~300 KB
   when drawing cinematics. Match the usual 8 MB on Linux. */
unsigned long __stack = 8 * 1024 * 1024;

char *realpath(const char *path, char *resolved_path) {
	if (!path) {
		errno = EINVAL;
		return NULL;
	}

	// Lock the path (works for both files and directories, resolves assigns/links)
	BPTR lock = Lock((CONST_STRPTR)path, ACCESS_READ);
	if (!lock) {
		errno = ENOENT;
		return NULL;
	}

	char *out = resolved_path ? resolved_path : (char *)malloc(PATH_MAX);
	if (!out) {
		UnLock(lock);
		errno = ENOMEM;
		return NULL;
	}

	// Extract the full canonical volume path from the lock
	BOOL ok = NameFromLock(lock, (STRPTR)out, PATH_MAX);
	UnLock(lock);

	if (!ok) {
		if (!resolved_path) free(out);
		errno = ENAMETOOLONG;
		return NULL;
	}

	return out;
}
#endif

int
main(int argc, char **argv)
{
	// register signal handler
	registerHandler();

	// Setup FPU if necessary
	Sys_SetupFPU();

	// Implement command line options that the rather
	// crappy argument parser can't parse.
	for (int i = 0; i < argc; i++)
	{
		// Are we portable?
		if (strcmp(argv[i], "-portable") == 0)
		{
			is_portable = true;
		}

		// Inject a custom data dir.
		if (strcmp(argv[i], "-datadir") == 0)
		{
			// Mkay, did the user give us an argument?
			if (i != (argc - 1))
			{
				// Check if it exists.
				struct stat sb;

				if (stat(argv[i + 1], &sb) == 0)
				{
					if (!S_ISDIR(sb.st_mode))
					{
						printf("-datadir %s is not a directory\n", argv[i + 1]);
						return 1;
					}

					if(realpath(argv[i + 1], datadir) == NULL)
					{
						printf("realpath(datadir) failed: %s\n", strerror(errno));
						datadir[0] = '\0';
					}
				}
				else
				{
					printf("-datadir %s could not be found\n", argv[i + 1]);
					return 1;
				}
			}
			else
			{
				printf("-datadir needs an argument\n");
				return 1;
			}
		}

		// Inject a custom config dir.
		if (strcmp(argv[i], "-cfgdir") == 0)
		{
			// We need an argument.
			if (i != (argc - 1))
			{
				setCustomCfgDir(argv[i + 1]);
			}
			else
			{
				printf("-cfgdir needs an argument\n");
				return 1;
			}

		}
	}

	/* MorphOS is a single-user system without real UIDs; the
	   POSIX getuid()/geteuid() stubs always return 0, so these
	   checks are meaningless there. */
#ifndef __MORPHOS__
#ifndef __HAIKU__
	/* Prevent running Quake II as root. Only very mad
	   minded or stupid people even think about it. :) */
	if (getuid() == 0)
	{
		printf("Quake II shouldn't be run as root! Backing out to save your ass. If\n");
		printf("you really know what you're doing, edit src/unix/main.c and remove\n");
		printf("this check. But don't complain if Quake II eats your dog afterwards!\n");

		return 1;
	}
#endif

	// Enforce the real UID to prevent setuid crap
	if (getuid() != geteuid())
	{
		printf("The effective UID is not the real UID! Your binary is probably marked\n");
		printf("'setuid'. That is not good idea, please fix it :) If you really know\n");
		printf("what you're doing edit src/unix/main.c and remove this check. Don't\n");
		printf("complain if Quake II eats your dog afterwards!\n");

		return 1;
	}
#endif /* __MORPHOS__ */

	// enforce C locale
	// setenv("LC_ALL", "C", 1);

	/// Do not delay reads on stdin
	if (fcntl(fileno(stdin), F_SETFL, fcntl(fileno(stdin), F_GETFL, NULL) | FNDELAY))
	{
		Com_Printf("%s: change stdin to nodeleay %s\n",
			__func__, strerror(errno));
	}

	// Initialize the game.
	// Never returns.
	Qcommon_Init(argc, argv);

	return 0;
}

