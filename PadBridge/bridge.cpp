#include "bridge.h"
#include <mmsystem.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
using namespace mp7;
static volatile LONG stopped=0;
BOOL WINAPI stop(DWORD){InterlockedExchange(&stopped,1);return TRUE;}
Pad poll(UINT device){
 JOYINFOEX j{};
 j.dwSize=sizeof(j);
 j.dwFlags=JOY_RETURNALL;
 if(joyGetPosEx(device,&j)!=JOYERR_NOERROR)return {};
 return {1,j.dwButtons,j.dwPOV,{j.dwXpos,j.dwYpos,j.dwZpos,j.dwRpos,j.dwUpos,j.dwVpos}};
}
bool publish(HANDLE mutex,Frame* dest,const Frame& f){
 DWORD status=WaitForSingleObject(mutex,50);
 if(status!=WAIT_OBJECT_0&&status!=WAIT_ABANDONED)return false;
 *dest=f;
 return ReleaseMutex(mutex)!=0;
}
int main(int argc,char** argv){
 bool test=argc==2&&!strcmp(argv[1],"--test");
 if(argc==2&&!strcmp(argv[1],"--list")){
 unsigned count=0;
 for(UINT i=0;i<16;i++)if(poll(i).connected){
 JOYCAPSA caps{};
 joyGetDevCapsA(i,&caps,sizeof(caps));
 printf("%u %s\n",i,caps.szPname);++count;
 }
 printf("%u available devices\n",count);return 0;
 }
 if(!test&&argc!=5&&argc!=9){
 puts("PadBridge --list | --test | four device IDs for P5-P8 or eight for P1-P8");return 2;
 }
 UINT ids[8]{},used=0;
 int first=argc==5?4:0;
 if(!test)for(int i=first;i<8;i++){
 char* end=nullptr;
 const char* arg=argv[i-first+1];
 unsigned long n=strtoul(arg,&end,10);
 if(end==arg||*end||n>=16||(used&(1u<<n))){puts("Use distinct IDs 0-15");return 2;}
 ids[i]=n;used|=1u<<n;
 }
 HANDLE mutex=CreateMutexW(nullptr,FALSE,test?nullptr:lockname);
 HANDLE map=CreateFileMappingW(INVALID_HANDLE_VALUE,nullptr,PAGE_READWRITE,0,sizeof(Frame),test?nullptr:mapping);
 if(!map||!mutex||GetLastError()==ERROR_ALREADY_EXISTS){puts("Mapping unavailable or already active");return 3;}
 auto* dest=static_cast<Frame*>(MapViewOfFile(map,FILE_MAP_WRITE,0,0,sizeof(Frame)));
 if(!dest)return 4;
 Frame f{};
 f.version=1;
 if(test){
 auto* src=static_cast<const Frame*>(MapViewOfFile(map,FILE_MAP_READ,0,0,sizeof(Frame)));
 Frame result{};
 if(!src)return 5;
 for(unsigned k=0;k<1000;k++){
 f.sequence=k;f.millis=GetTickCount64();
 for(unsigned i=0;i<8;i++)f.pads[i]={1,1u<<i,i*4500,{i+k,i*7,k,0,65535,32768}};
 f.pads[k%8]={};
 if(!publish(mutex,dest,f)||!read_frame(mutex,src,result)||memcmp(&result,&f,sizeof(f)))return 6;
 }
 f.millis-=500;
 if(!publish(mutex,dest,f)||read_frame(mutex,src,result)||result.version)return 7;
 puts("PASS 1000 synthetic eight-slot frames, rotating disconnects, stale timeout");return 0;
 }
 SetConsoleCtrlHandler(stop,TRUE);
 puts("Publishing raw WinMM input. Ctrl+C to stop.");
 while(!InterlockedCompareExchange(&stopped,0,0)){
 for(int i=first;i<8;i++)f.pads[i]=poll(ids[i]);
 f.millis=GetTickCount64();++f.sequence;
 if(!publish(mutex,dest,f))return 8;
 if(f.sequence%60==1){
 for(int i=first;i<8;i++)printf("P%d %s %08X ",i+1,f.pads[i].connected?"on":"off",unsigned(f.pads[i].buttons));
 puts("");
 }
 Sleep(8);
 }
 publish(mutex,dest,Frame{});
 return 0;
}

