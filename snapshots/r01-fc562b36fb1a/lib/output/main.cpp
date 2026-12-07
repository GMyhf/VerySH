/* Replace "dll.h" with the name of your header */
#include "dll.h"
#include <windows.h>

DLLIMPORT bool dllinit(Setfunc A)
{
	A("Text","bisib",Ntext);
	A("Speak","bs",Nspeak);
	A("Echo","bs",Necho);

	return 0;
}

