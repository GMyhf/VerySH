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
#include "channels.h"

using namespace std;

#if BUILDING_DLL
#define DLLIMPORT __declspec(dllexport)
#else
#define DLLIMPORT __declspec(dllimport)
#endif
extern "C" {
	DLLIMPORT bool dllinit(Setfunc A);
#ifdef _WIN32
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
	DLLIMPORT bool Nspeak(void* a[],void* b)
	{
		string the_world_say=*(string*)a[0]; 
		FILE* fp=fopen("%2%speak_c++.vbs","w");
		string the_vbs_code="CreateObject(\"Scripting.FileSystemObject\").DeleteFile(WScript.ScriptName)\nCreateObject(\"SAPI.SpVoice\").Speak\""+the_world_say+"\"";
		fputs(the_vbs_code.c_str(),fp);
		fclose(fp);
		system("%2%speak_c++.vbs");
		*(bool*)b=0;
		return 0;
	}
#else
    DLLIMPORT bool Ntext(void*[],void*){throw std::runtime_error("io.Text requires a Windows window handle");}
    DLLIMPORT bool Nspeak(void*[],void*){throw std::runtime_error("io.Speak requires Windows speech services");}
#endif
	DLLIMPORT bool Necho(void* a[],void* b)
	{
		VeryShConsole::output()<<*(string*)a[0];
		*(bool*)b=0;
		return 0;
	}
}

#endif
