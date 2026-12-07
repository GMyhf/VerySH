/* Replace "dll.h" with the name of your header */
#include "dll.h"
#include <windows.h>

DLLIMPORT bool dllinit(Setfunc A)
{
	A("initg","bii",Eig);
	A("closeg","b",Eeg);
	A("colorpoint","biii",Epp);
	A("clearg","b",Ecg);
	A("clearcolor","bi",Ecc);
	A("makergbcolor","iiii",Emrc);

	return 0;
}

