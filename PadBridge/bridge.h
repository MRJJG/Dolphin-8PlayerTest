#pragma once
#include <windows.h>
#include <cstdint>
namespace mp7 {
constexpr wchar_t mapping[]=L"Local\\MP7Pads_v1";
constexpr wchar_t lockname[]=L"Local\\MP7PadsLock_v1";
struct Pad {
 uint32_t connected, buttons, pov, axis[6];
};
struct Frame {
 uint32_t version, sequence;
 uint64_t millis;
 Pad pads[8];
};
static_assert(sizeof(Frame)==304);
inline bool read_frame(HANDLE mutex,const Frame* view,Frame& result){
 result={};
 DWORD status=WaitForSingleObject(mutex,0);
 if(status==WAIT_ABANDONED){ReleaseMutex(mutex);return false;}
 if(status!=WAIT_OBJECT_0)return false;
 Frame copy=*view;
 ReleaseMutex(mutex);
 if(copy.version!=1 || GetTickCount64()-copy.millis>150)return false;
 result=copy;
 return true;
}
}

