#ifndef VERYSH_IO_ABI_H
#define VERYSH_IO_ABI_H
#include <string>
// Stable across rebuilds and documentation edits, specific to the C++ ABI.
inline unsigned VeryShIoAbiVersion(){return 0x01000000u|((unsigned)__GNUC__<<16)|((unsigned)__GNUC_MINOR__<<8)|(unsigned)sizeof(std::string);}
#endif
