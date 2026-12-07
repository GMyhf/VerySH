/* Replace "dll.h" with the name of your header */
#include "dll.h"
#include <windows.h>

DLLIMPORT bool dllinit(Setfunc A)
{
	A("ABC","bidd",Nabc);
	return 0;
}


extern "C" __declspec(dllexport) void dlldoc(Setdoc set){
#include "../../.cache/library-docs/null.inc"
}
