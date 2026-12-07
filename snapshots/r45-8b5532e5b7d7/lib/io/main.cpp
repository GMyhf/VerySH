#include "dll.h"
#include "console.h"
#include "format.h"
#include "../../include/io_abi.h"
using namespace VeryShConsole;
static const PluginFunction entries[]={
    {"Format","saa",VeryShFormat::positional,"Format ( String Template, List Values ): format indexed values; returns String."},
    {"FormatMap","saa",VeryShFormat::named,"FormatMap ( String Template, Map Values ): format named values; returns String."},
    {"Echo","bs",Necho,"Echo ( String text ): write text without adding a newline. $n/$t/$$ are script string escapes."},
    {"Text","bisib",Ntext,"Text ( Int window, String text, Int delayMs, Bool enter ): send characters to the selected window."},
    {"Speak","bs",Nspeak,"Speak ( String text ): legacy Windows speech output."},
    {"EchoLine","bs",echo_line,"EchoLine ( String text ): write text followed by a newline."},
    {"Flush","b",flush,"Flush (): flush console output."},
    {"ReadLine","s",read_line,"ReadLine (): read one line including spaces, excluding its line ending. EOF raises an error. Assign S ReadLine ()."},
    {"ReadToken","s",read_token,"ReadToken (): read a whitespace-delimited token. EOF raises an error."},
    {"ReadInt","i",read_number<int>,"ReadInt (): consume one complete signed integer token. Invalid input or EOF raises an error."},
    {"ReadDouble","d",read_number<double>,"ReadDouble (): consume one complete floating-point token. Invalid input or EOF raises an error."},
    {"ReadBool","b",read_bool,"ReadBool (): accept True, False, true, false, 1, or 0."},
    {"ReadChar","c",read_char,"ReadChar (): read a raw byte, including whitespace; Char uses the script's GBK byte encoding."},
    {"TryReadLine","bS",try_line,"TryReadLine ( String& destination ): return False at EOF; preserve destination on failure."},
    {"TryReadInt","bI",try_number<int>,"TryReadInt ( Int& destination ): return False for invalid input or EOF, leaving destination unchanged; invalid tokens are consumed."},
    {"TryReadDouble","bD",try_number<double>,"TryReadDouble ( Double& destination ): read a full numeric token; return False and preserve destination on failure."},
    {"TryReadBool","bB",try_bool,"TryReadBool ( Bool& destination ): return False and preserve destination for invalid Bool tokens or EOF."},
    {"TryReadChar","bC",try_char,"TryReadChar ( Char& destination ): read a raw byte; return False at EOF."},
    {"InputEOF","b",eof,"InputEOF (): report whether the previous input operation reached EOF."},
    {"ClearInput","b",clear,"ClearInput (): clear stream error/EOF flags; does not discard bytes."},
    {"DiscardLine","b",discard_line,"DiscardLine (): consume the remainder of the current line, including its newline. Useful between ReadToken/ReadInt and ReadLine."},
    {"GetKey","i",get_key,"GetKey (): blocking console key input without echo. Extended keys return a 0/224 prefix, then a key code on the next call. Requires an interactive console."},
    {"KeyHit","b",key_hit,"KeyHit (): return whether an interactive console key is waiting."}
};
extern "C" __declspec(dllexport) bool dllinit(Setfunc set){RegisterFunctions(set,entries,sizeof(entries)/sizeof(entries[0]));return false;}
extern "C" __declspec(dllexport) void dlldoc(Setdoc set){
#include "../../.cache/library-docs/io.inc"
}

extern "C" __declspec(dllexport) unsigned VeryShIoVersion(){return VeryShIoAbiVersion();}
extern "C" __declspec(dllexport) void dlleffects(Seteffects set){
    for(const char* name:{"Echo","EchoLine","Flush","ReadLine","ReadToken","ReadInt","ReadDouble","ReadBool","ReadChar","TryReadLine","TryReadInt","TryReadDouble","TryReadBool","TryReadChar","InputEOF","ClearInput","DiscardLine"})set(name,VSH_EFFECT_NO_HOST_CALLBACKS|VSH_EFFECT_VALUE_INPUTS_READONLY);
}
