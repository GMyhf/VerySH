#include "dll.h"
static const PluginFunction entries[]={
    {"sin","dd",Nsin,"sin(angle): sine; angle is in radians."},
    {"cos","dd",Ncos,"cos(angle): cosine; angle is in radians."},
    {"tan","dd",Ntan,"tan(angle): tangent; angle is in radians."},
    {"Asin","dd",Narcsin,"Asin(value): arcsine in radians."},
    {"Acos","dd",Narccos,"Acos(value): arccosine in radians."},
    {"Atan","dd",Narctan,"Atan(value): arctangent in radians."},
    {"Max","ddd",Nmax,"Max(a,b): larger of two Double values."},
    {"Min","ddd",Nmin,"Min(a,b): smaller of two Double values."},
    {"sqrt","dd",Nsqrt,"sqrt(value): square root. Example: sqrt ( 9 )."}
};
extern "C" __declspec(dllexport) bool dllinit(Setfunc set){RegisterFunctions(set,entries,sizeof(entries)/sizeof(entries[0]));return false;}
extern "C" __declspec(dllexport) void dlldoc(Setdoc set){RegisterDocuments(set,entries,sizeof(entries)/sizeof(entries[0]));
#include "../../.cache/library-docs/math.inc"
}
