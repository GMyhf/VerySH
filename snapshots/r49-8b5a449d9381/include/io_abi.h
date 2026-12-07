#ifndef VERYSH_IO_ABI_H
#define VERYSH_IO_ABI_H
#include <string>
#ifdef _MSC_VER
#define __GNUC__ 0
#define __GNUC_MINOR__ _MSC_VER
#endif
// Stable across rebuilds and documentation edits, specific to the C++ ABI.
inline unsigned VeryShIoAbiVersion(){return 0x03000000u|((unsigned)__GNUC__<<16)|((unsigned)__GNUC_MINOR__<<8)|(unsigned)sizeof(std::string);}
#endif
