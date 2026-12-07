#ifndef _DLL_H_
#define _DLL_H_
#include<bits/stdc++.h>
#include "../../plugin.h"
#include<windows.h>
#ifdef VERYSH_USE_EXTERNAL_EASYX
#include <graphics.h>
#else
#include "graphics.h"
#endif
using namespace std;

#if BUILDING_DLL
#define DLLIMPORT __declspec(dllexport)
#else
#define DLLIMPORT __declspec(dllimport)
#endif
extern "C" {
	DLLIMPORT bool dllinit(Setfunc A);
	DLLIMPORT bool Eig(void* a[],void* b)
	{
		initgraph(*(int*)a[0],*(int*)a[1],1);
		*(bool*)b=1;
		return 0;
	}
	DLLIMPORT bool Eeg(void* a[],void* b)
	{
		closegraph();
		*(bool*)b=1;
		return 0;
	}
	DLLIMPORT bool Epp(void* a[],void* b)
	{
		putpixel(*(int*)a[0],*(int*)a[1],*(int*)a[2]);
		*(bool*)b=1;
		return 0;
	}
	DLLIMPORT bool Ecc(void* a[],void* b)
	{
		setbkcolor(*(int*)a[0]);
		*(bool*)b=1;
		return 0;
	}
	DLLIMPORT bool Ecg(void* a[],void* b)
	{
		cleardevice();
		*(bool*)b=1;
		return 0;
	}
	DLLIMPORT bool Emrc(void* a[],void* b)
	{
		*(COLORREF*)b=RGB(*(int*)a[0],*(int*)a[1],*(int*)a[2]);
		return 0;
	}
	
//

}

#endif
