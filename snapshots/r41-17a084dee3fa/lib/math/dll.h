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
#include "../../include/plugin.h"
using namespace std;

#if BUILDING_DLL
#define DLLIMPORT __declspec(dllexport)
#else
#define DLLIMPORT __declspec(dllimport)
#endif
extern "C" {
	
DLLIMPORT bool dllinit(Setfunc A);
DLLIMPORT bool Nsin(void* a[],void* b)
{
	*(double*)b=sin(*(double*)a[0]);
	return 0;
}
DLLIMPORT bool Ncos(void* a[],void* b)
{
	*(double*)b=cos(*(double*)a[0]);
	return 0;
}
DLLIMPORT bool Ntan(void* a[],void* b)
{
	*(double*)b=tan(*(double*)a[0]);
	return 0;
}
DLLIMPORT bool Narcsin(void* a[],void* b)
{
	*(double*)b=asin(*(double*)a[0]);
	return 0;
}
DLLIMPORT bool Narccos(void* a[],void* b)
{
	*(double*)b=acos(*(double*)a[0]);
	return 0;
}
DLLIMPORT bool Narctan(void* a[],void* b)
{
	*(double*)b=atan(*(double*)a[0]);
	return 0;
}
DLLIMPORT bool Nmin(void* a[],void* b)
{
	*(double*)b=min(*(double*)a[0],*(double*)a[1]);
	return 0;
}
DLLIMPORT bool Nmax(void* a[],void* b)
{
	*(double*)b=max(*(double*)a[0],*(double*)a[1]);
	return 0;
}
DLLIMPORT bool Nsqrt(void* a[],void* b)
{
	*(double*)b=sqrt(*(double*)a[0]);
	return 0;
}
}

#endif
