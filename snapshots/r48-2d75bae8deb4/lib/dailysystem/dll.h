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
#include<windows.h>
using namespace std;

#if BUILDING_DLL
#define DLLIMPORT __declspec(dllexport)
#else
#define DLLIMPORT __declspec(dllimport)
#endif
extern "C" {
	DLLIMPORT bool dllinit(Setfunc A);
	DLLIMPORT bool Ntext(void* a[],void* b)
	{
		HWND hWnd=*(HWND*)a[0];
		string S=*(string*)a[1];
		int varpos,varpos1,f;
		for(int i=0;i<S.size();i++)
		{
			PostMessage(hWnd,WM_CHAR,(WPARAM)(S[i] & 0xFF),0);
			Sleep(*(int*)a[2]);
		}
		if(*(bool*)a[3])PostMessage(hWnd,WM_KEYDOWN,(WPARAM)VK_RETURN,0);
		*(bool*)b=0;
		return 0;
	}
	DLLIMPORT bool Nget(void* a[],void* b)
	{
		HWND hWnd = GetForegroundWindow();
		DWORD FormThreadID = GetCurrentThreadId();
		DWORD CWndThreadID = GetWindowThreadProcessId(hWnd, NULL);
		AttachThreadInput(CWndThreadID, FormThreadID, true);
		hWnd = GetFocus();
		AttachThreadInput(CWndThreadID, FormThreadID, false);
		*(HWND*)b=hWnd;
		return 0;
	}
	DLLIMPORT bool Ndelay(void* a[],void* b)
	{
		//cout<<"Delay^"<<*(int*)a[0]<<endl;
		Sleep(*(int*)a[0]);
		*(bool*)b=0;
		return 0;
	}
	DLLIMPORT bool Nkey(void* a[],void* b)
	{
		HWND hWnd=*(HWND*)a[0];
		UINT Msg;
		switch(*(int*)a[1])
		{
			case 1:Msg= WM_KEYDOWN;break;
			case 2:Msg= WM_KEYUP;break;
		}
		WPARAM KeyN=*(int*)a[2];
		PostMessage(hWnd,Msg,KeyN,0);
		*(bool*)b=0;
	
	return 0;
}
	DLLIMPORT bool Nmouse(void* a[],void* b)
	{
		HWND hWnd=*(HWND*)a[0];
		UINT Msg;
		switch(*(int*)a[1])
		{
			case 1:Msg= WM_LBUTTONDOWN;break;
			case 2:Msg= WM_LBUTTONUP;break;
			case 3:Msg= WM_RBUTTONDOWN;break;
			case 4:Msg= WM_RBUTTONUP;break;
		}
		PostMessage(hWnd,Msg,0,MAKELPARAM(*(int*)a[2],*(int*)a[3]));
		*(bool*)b=0;
	
	return 0;
}
	
	//
	DLLIMPORT bool Nsystem(void* a[],void* b)
	{
		system((*(string*)a[0]).c_str());
		*(bool*)b=0;
		return 0;
	}
	DLLIMPORT bool Nkeyd(void* a[],void* b)
	{
		*(bool*)b=((GetAsyncKeyState(*(int*)a[0]) & 0x8000) ? 1:0); 
		return 0;
	}
	DLLIMPORT bool Ngetpos(void* a[],void* b)
	{
		POINT c;
		GetCursorPos(&c);
		*(int*)a[0]=c.x,*(int*)a[1]=c.y;
		*(bool*)b=0;
		return 0;
	}
	DLLIMPORT bool Ncwpos(void* a[],void* b)
	{
		HWND hwnd=*(HWND*)a[0];
		POINT c;c.x=*(int*)a[1],c.y=*(int*)a[2];
		ScreenToClient(hwnd,&c);
		*(int*)a[1]=c.x,*(int*)a[2]=c.y;
		*(bool*)b=0;
		return 0;
	}
	DLLIMPORT bool Nsetpos(void* a[],void* b)
	{
		SetCursorPos(*(int*)a[0],*(int*)a[1]);
	
	return 0;
}
	DLLIMPORT bool Ngetfore(void* a[],void* b)
	{
		*(HWND*)b=GetForegroundWindow();
	
	return 0;
}
	DLLIMPORT bool Ngetcon(void* a[],void* b)
	{
		*(HWND*)b=GetConsoleWindow();
	
	return 0;
}
	DLLIMPORT bool Nshowwindow(void* a[],void* b)
	{
		ShowWindow(*(HWND*)a[0],(*(int*)a[1]?SW_SHOW:SW_HIDE));
	
	return 0;
}
	DLLIMPORT bool Nbeep(void* a[],void* b)
	{
		Beep(*(int*)a[0],*(int*)a[1]);
	
	return 0;
}
//

}

#endif
