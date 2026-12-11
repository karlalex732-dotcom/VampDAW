#pragma once
#include "windows.h"
#define CALLBACK_FUNCTION 0x30000
#define CALLBACK_NULL 0
#define MIM_DATA 0x3c3
#define MIM_OPEN 0x3c1
#define MIM_CLOSE 0x3c2
#define MMSYSERR_NOERROR 0
unsigned midiInOpen(HMIDIIN*,UINT,DWORD_PTR,DWORD_PTR,DWORD);
unsigned midiInStart(HMIDIIN);unsigned midiInStop(HMIDIIN);unsigned midiInReset(HMIDIIN);unsigned midiInClose(HMIDIIN);
unsigned midiOutOpen(HMIDIOUT*,UINT,DWORD_PTR,DWORD_PTR,DWORD);unsigned midiOutReset(HMIDIOUT);unsigned midiOutClose(HMIDIOUT);

#define MIM_MOREDATA 0x3CC
