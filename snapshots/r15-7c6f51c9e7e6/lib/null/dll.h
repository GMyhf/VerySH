#ifndef _DLL_H_
#define _DLL_H_
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <map>
#include <sstream>
#include <string>
#include <vector>
#include "../../plugin.h"
#include<windows.h>
using namespace std;

#if BUILDING_DLL
#define DLLIMPORT __declspec(dllexport)
#else
#define DLLIMPORT __declspec(dllimport)
#endif
extern "C" {
	DLLIMPORT bool dllinit(Setfunc A);
	DLLIMPORT bool Nabc(void* a[],void* b)
	{
		int A=*(int*)a[0]/(*(double*)a[1]);
		*(bool*)b=(*(double*)a[2]>=A);
		return 0;
	}
//

}

#endif
