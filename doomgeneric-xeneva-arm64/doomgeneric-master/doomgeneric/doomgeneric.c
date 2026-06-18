#include <stdio.h>

#include "m_argv.h"

#include "doomgeneric.h"

uint32_t* DG_ScreenBuffer = 0;

void M_FindResponseFile(void);
void D_DoomMain (void);


void doomgeneric_Create(int argc, char **argv)
{
	// save arguments
    myargc = argc;
    myargv = argv;

	_KePrint("Opening response file \r\n");

	M_FindResponseFile();

	_KePrint("Response file opened \r\n");

	DG_ScreenBuffer = malloc(DOOMGENERIC_RESX * DOOMGENERIC_RESY * 4);

	_KePrint("Screen Buffer allocated \r\n");

	DG_Init();

	_KePrint("Window initialized \r\n");
	D_DoomMain ();
}

