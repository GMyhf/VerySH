/* Replace "dll.h" with the name of your header */
#include "dll.h"
#include <windows.h>

DLLIMPORT bool dllinit(Setfunc A)
{
	A("GetL","l",Nget);
	A("Delay","bi",Ndelay);
	A("Key","blii",Nkey);
	A("Mouse","bliii",Nmouse);
	A("System","bs",Nsystem);
	A("KeyD","bi",Nkeyd);
	A("GetCP","bII",Ngetpos);
	A("GetWCP","blII",Ncwpos);
	A("SetCP","bii",Nsetpos);
	A("GetFW","l",Ngetfore);
	A("GetCW","l",Ngetcon);
	A("WindowS","bli",Nshowwindow);
	A("Beep","bii",Nbeep);

	return 0;
}


extern "C" __declspec(dllexport) void dlldoc(Setdoc set){
#include "../../.cache/library-docs/dailysystem.inc"
}
