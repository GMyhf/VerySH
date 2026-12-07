/* Replace "dll.h" with the name of your header */
#include "dll.h"
#include <windows.h>
#include <math.h>

DLLIMPORT bool dllinit(Setfunc A)
{
	A("sin","dd",Nsin);
	A("cos","dd",Ncos);
	A("tan","dd",Ntan);
	A("Asin","dd",Narcsin);
	A("Acos","dd",Narccos);
	A("Atan","dd",Narctan);
	A("Max","ddd",Nmax);
	A("Min","ddd",Nmin);
	A("sqrt","dd",Nsqrt);

	return 0;
}

