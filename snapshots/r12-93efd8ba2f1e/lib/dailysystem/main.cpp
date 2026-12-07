/* Replace "dll.h" with the name of your header */
#include "dll.h"
#include <windows.h>

DLLIMPORT bool dllinit(Setfunc A)
{
	A("GetL","i",Nget);
	A("Delay","bi",Ndelay);
	A("Key","biii",Nkey);
	A("Mouse","biiii",Nmouse);
	A("System","bs",Nsystem);
	A("KeyD","bi",Nkeyd);
	A("GetCP","bII",Ngetpos);
	A("GetWCP","biII",Ncwpos);
	A("SetCP","bii",Nsetpos);
	A("GetFW","i",Ngetfore);
	A("GetCW","i",Ngetcon);
	A("WindowS","bii",Nshowwindow);
	A("Beep","bii",Nbeep);

	return 0;
}


extern "C" __declspec(dllexport) void dlldoc(Setdoc set){
#include "../../.cache/library-docs/dailysystem.inc"
}
