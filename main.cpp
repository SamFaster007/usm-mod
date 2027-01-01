#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "uxtheme.lib")
#define _CRT_SECURE_NO_WARNINGS
#include <windows.h>
#include <commctrl.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <unordered_map>
#pragma comment(lib,"comctl32.lib")
static float g_SpideySpeed=1.35f,g_TorchSpeed=1.65f,g_EnemyDmg=3.5f,g_Aggro=1.54f;
static int g_LockTod=-1;static DWORD g_LastTodMs=0;static bool g_Snow=false,g_AepsHooked=false;static float g_Wind=1.0f;static int g_SnowCount=2200;struct Snow3D{float x,y,z,vx,vy,vz,sz;int kind;};static Snow3D* g_SnowPts=0;static bool g_SnowInit=false;static uint8_t* g_TrampAeps=0,*g_TrampSetTex=0;static HBRUSH g_BrBg=0,g_BrEdit=0;static bool g_Menu=false,g_FreeCam=false,g_PrevCam=false,g_TorchBoost=false,g_CombatActive=true,g_HooksInstalled=false,g_WinterCity=false;
static HWND g_Panel=0,g_Lbl0=0,g_Lbl1=0,g_Lbl2=0,g_Lbl3=0,g_LblTarget=0,g_Trk0=0,g_Trk1=0,g_Trk2=0,g_Trk3=0,g_ChkTorch=0,g_ChkCam=0,g_ChkCombat=0,g_BtnDay=0,g_BtnNight=0,g_BtnAuto=0,g_ChkSnow=0,g_LblWind=0,g_TrkWind=0,g_LblSnowAmt=0,g_TrkSnowAmt=0,g_EdtCmd=0,g_BtnRun=0,g_LblCmd=0,g_ChkWinter=0;
static float g_PrevHeroHp=-1.f,g_PrevStormX=0,g_PrevStormY=0,g_PrevStormZ=0,g_StormRealSpd=0,g_StormVecSpd=0;static DWORD g_LastLogMs=0;static bool g_DumpedMem=false;
static uintptr_t g_PrevHeroPtr=0,g_StormActor=0;static bool g_HasStormPrev=false;
typedef void(__thiscall*SetCam_t)(uintptr_t,int);static SetCam_t fnSetCam=(SetCam_t)0x0054F8C0;
typedef void(__cdecl*TeleportPos_t)(uintptr_t,const float*);static TeleportPos_t fnTeleport=(TeleportPos_t)0x004E1230;
typedef void(__cdecl*SetAbsPo_t)(uintptr_t,uintptr_t);static SetAbsPo_t fnSetAbsPo=(SetAbsPo_t)0x004E1100;typedef void(__cdecl*SwitchTod_t)(int);static SwitchTod_t fnSwitchTod=(SwitchTod_t)0x00408790;typedef void(__cdecl*VoidFn_t)();static VoidFn_t fnUpdateShadows=(VoidFn_t)0x0051BCA0;typedef void(__thiscall*SetHash_t)(uint32_t*,const char*);static SetHash_t fnSetHash=(SetHash_t)0x00542710;typedef uintptr_t(__cdecl*RunSc_t)(uint32_t,uintptr_t);static RunSc_t fnRunSc=(RunSc_t)0x005028B0;typedef uintptr_t(__cdecl*FindObj_t)(uint32_t*);static FindObj_t fnFindObj=(FindObj_t)0x0059ED20;typedef void(__thiscall*ForceMsn_t)(uintptr_t,int,const char*,int,const char*);static ForceMsn_t fnForceMsn=(ForceMsn_t)0x005C5A00;typedef void(__thiscall*MStrCtor_t)(void*,const char*);static MStrCtor_t fnMStr=(MStrCtor_t)0x00421100;typedef void(__thiscall*PushPack_t)(uintptr_t,void*,void*,int,bool);static PushPack_t fnPushPack=(PushPack_t)0x005D7FE0;
static uint8_t* g_TrampTick=0;
void SaveIni(){FILE* f=fopen("HardcoreMod.ini","w");if(f){fprintf(f,"SPIDEY_SPEED=%.2f\nENEMY_DMG=%.2f\nTORCH_SPEED=%.2f\nENEMY_AGGRO=%.2f\n",g_SpideySpeed,g_EnemyDmg,g_TorchSpeed,g_Aggro);fclose(f);}}
inline bool CanRead(uintptr_t p,size_t sz){return p>=0x00400000&&p<0x7FEE0000&&!IsBadReadPtr((void*)p,sz);}
inline bool CanWrite(uintptr_t p,size_t sz){return p>=0x00A00000&&p<0x7FEE0000&&!IsBadWritePtr((void*)p,sz);}
uintptr_t GetHero(){if(!CanRead(0x0095C770,4))return 0;uintptr_t w=*(uintptr_t*)0x0095C770;if(!CanRead(w+0x234,4))return 0;return *(uintptr_t*)(w+0x230);}
uintptr_t FindStormByHash(){if(!CanRead(0x0095A0D0,4))return 0;uintptr_t sl=*(uintptr_t*)0x0095A0D0;for(int i=0;i<10240;++i){if(!CanRead(sl+i*8,8))break;uintptr_t e=*(uintptr_t*)(sl+i*8);if(!CanRead(e,0x80))continue;if(*(uint32_t*)(e+0x10)==0x96478E0A&&*(uintptr_t*)(e+0x6C)!=0)return e;}return 0;}
void UpdateCam(){uintptr_t g=*(uintptr_t*)0x009682E0;if(!CanWrite(g+0x174,4))return;if(g_FreeCam!=g_PrevCam){*(uint8_t*)(g+0x172)=g_FreeCam?1:0;fnSetCam(g,g_FreeCam?1:0);if(g_FreeCam&&CanRead(g+0x64,4)){uintptr_t cam=*(uintptr_t*)(g+0x5C),sc=*(uintptr_t*)(g+0x60);if(CanRead(cam,0x18)&&CanRead(sc,0x18)){uintptr_t p1=*(uintptr_t*)(cam+0x14),p2=*(uintptr_t*)(sc+0x14);if(CanWrite(p1,0x40)&&CanRead(p2,0x40))fnSetAbsPo(cam,p2);}}g_PrevCam=g_FreeCam;}if(!g_FreeCam)return;*(float*)0x00921E2C=15000.f;*(float*)0x00921E30=15000.f;uintptr_t hero=GetHero();if(CanWrite(hero,0x10)){uint32_t fl=*(uint32_t*)(hero+8);*(uint32_t*)(hero+8)=(fl&0xFFFFFFF0u)|0x0Fu|0x200u;}uintptr_t cam=CanRead(g+0x60,4)?*(uintptr_t*)(g+0x5C):0;if(!CanRead(cam,0x18))return;uintptr_t po=*(uintptr_t*)(cam+0x14);if(!CanWrite(po,0x40))return;float spd=(GetAsyncKeyState(VK_SHIFT)&0x8000)?4.5f:1.2f,fwd=0,str=0,up=0,yaw=0,pit=0;if(GetAsyncKeyState(0x49)&0x8000)fwd+=spd;if(GetAsyncKeyState(0x4B)&0x8000)fwd-=spd;if(GetAsyncKeyState(0x4C)&0x8000)str+=spd;if(GetAsyncKeyState(0x4A)&0x8000)str-=spd;if((GetAsyncKeyState(0x55)&0x8000)||(GetAsyncKeyState(VK_PRIOR)&0x8000))up+=spd;if((GetAsyncKeyState(0x4F)&0x8000)||(GetAsyncKeyState(VK_NEXT)&0x8000))up-=spd;if((GetAsyncKeyState(VK_NUMPAD4)&0x8000)||(GetAsyncKeyState(VK_LEFT)&0x8000))yaw-=0.04f;if((GetAsyncKeyState(VK_NUMPAD6)&0x8000)||(GetAsyncKeyState(VK_RIGHT)&0x8000))yaw+=0.04f;if((GetAsyncKeyState(VK_NUMPAD8)&0x8000)||(GetAsyncKeyState(VK_UP)&0x8000))pit-=0.03f;if((GetAsyncKeyState(VK_NUMPAD2)&0x8000)||(GetAsyncKeyState(VK_DOWN)&0x8000))pit+=0.03f;float fx=*(float*)(po+0x20),fy=*(float*)(po+0x24),fz=*(float*)(po+0x28);if(yaw!=0){float c=cosf(yaw),s=sinf(yaw),nx=fx*c-fz*s,nz=fx*s+fz*c;fx=nx;fz=nz;}if(pit!=0){float hl=sqrtf(fx*fx+fz*fz);if(hl>0.001f){float c=cosf(pit),s=sinf(pit),nhl=hl*c-fy*s,nfy=hl*s+fy*c;if(nhl>0.05f){fx=fx*(nhl/hl);fz=fz*(nhl/hl);fy=nfy;}}}float fl=sqrtf(fx*fx+fy*fy+fz*fz);if(fl>0.0001f){fx/=fl;fy/=fl;fz/=fl;}float rx=fz,ry=0.f,rz=-fx,rl=sqrtf(rx*rx+rz*rz);if(rl>0.0001f){rx/=rl;rz/=rl;}float ux=fy*rz-fz*ry,uy=fz*rx-fx*rz,uz=fx*ry-fy*rx;float* np=(float*)malloc(64);memcpy(np,(void*)po,64);*(np+0)=rx;*(np+1)=ry;*(np+2)=rz;*(np+4)=ux;*(np+5)=uy;*(np+6)=uz;*(np+8)=fx;*(np+9)=fy;*(np+10)=fz;*(np+12)+=fx*fwd+rx*str;*(np+13)+=fy*fwd+up;*(np+14)+=fz*fwd+rz*str;fnSetAbsPo(cam,(uintptr_t)np);free(np);}
static int g_NativeRainMode=0,g_GetResHooked=0,g_SfxInited=0;static DWORD g_LastSpawnMs=0,g_LastLtngMs=0;static HWND g_BtnRainOn=0,g_BtnRainOff=0;
static uint8_t* g_FxSplash=0,*g_FxPuddle=0,*g_FxLtng=0;
struct VmStk{uint32_t buf[96];char* buffer;char* SP;void* thr;};
typedef bool(__fastcall*SlfFn_t)(void*,void*,VmStk*,int);
typedef uint8_t*(__cdecl*GetRes_t)(const void*,int*,void**);static GetRes_t origGetRes=0;
typedef void(__fastcall*CseCtor_t)(void*,void*);static CseCtor_t fnCseCtor=(CseCtor_t)0x005020D0;
typedef void(__fastcall*CseFill_t)(void*,void*);static CseFill_t fnCseFill=(CseFill_t)0x004D4E10;
typedef void(__fastcall*CseAdv_t)(void*,void*,float);static CseAdv_t fnCseAdv=(CseAdv_t)0x004D81F0;
typedef void(__fastcall*CseSpawn_t)(void*,void*,bool,const float*,const float*,void*,void*,void*,const float*,bool,bool);static CseSpawn_t fnCseSpawn=(CseSpawn_t)0x004EFC00;
typedef void(__cdecl*LoadSndBank_t)(const char*,bool);static LoadSndBank_t fnLoadSndBank=(LoadSndBank_t)0x0054DC10;
struct LooseRainItem{uint32_t h;int t;const char* fn;uint8_t* mem;int sz;};
static LooseRainItem g_RainFiles[]={
{0x9F21CB26u,4,"C:\\USM_Mod\\rain_s01\\0x-60DE34DA.ENT",0,0},{0x9F21CB26u,6,"C:\\USM_Mod\\rain_s01\\0x-60DE34DA.DDS",0,0},
{0x0E238CD2u,4,"C:\\USM_Mod\\rain_s01\\FX_RAINSPLASH.ENT",0,0},{0x0E238CD2u,6,"C:\\USM_Mod\\rain_s01\\FX_RAINSPLASH.DDS",0,0},
{0x077A3645u,4,"C:\\USM_Mod\\rain_s01\\FX_RAINPUDDLE.ENT",0,0},{0x077A3645u,8,"C:\\USM_Mod\\rain_s01\\FX_RAINPUDDLE.IFL",0,0},
{0x077A3645u,21,"C:\\USM_Mod\\rain_s01\\FX_RAINPUDDLE.PCMESH",0,0},{0x077A3645u,51,"C:\\USM_Mod\\rain_s01\\FX_RAINPUDDLE.PCMESHDEF",0,0},
{0xCEE0E1E9u,6,"C:\\USM_Mod\\rain_s01\\0x-311F1E17.DDS",0,0},{0xCEE0E1E8u,6,"C:\\USM_Mod\\rain_s01\\0x-311F1E18.DDS",0,0},
{0xCEE0E1E7u,6,"C:\\USM_Mod\\rain_s01\\0x-311F1E19.DDS",0,0},{0xCEE0E1E6u,6,"C:\\USM_Mod\\rain_s01\\0x-311F1E1A.DDS",0,0},
{0x8E5CE0A1u,4,"C:\\USM_Mod\\rain_s01\\0x-71A31F5F.ENT",0,0},{0x0CA95325u,6,"C:\\USM_Mod\\rain_s01\\FX_LTNGSTRIKE_B.DDS",0,0},
{0x12C6AD82u,6,"C:\\USM_Mod\\rain_s01\\FX_HALO_02.DDS",0,0},{0x1B9DE956u,6,"C:\\USM_Mod\\rain_s01\\FX_BOLT_CORE.DDS",0,0},
{0x34E6867Du,6,"C:\\USM_Mod\\rain_s01\\FX_SMOKE_02.DDS",0,0}};
uint8_t* __cdecl hkGetRes(const void* rid,int* msz,void** slot){uint8_t* r=origGetRes?origGetRes(rid,msz,slot):0;if(g_NativeRainMode==1&&!r&&CanRead((uintptr_t)rid,8)){FILE* lf=fopen("C:\\USM_Mod\\Work\\Ultimate Spider-Man\\Scripts\\rain_log.txt","a");if(lf){fprintf(lf,"MISS h=%08X t=%d\n",*(const uint32_t*)rid,*(const int*)((uintptr_t)rid+4));fclose(lf);}}if(!r&&CanRead((uintptr_t)rid,8)){uint32_t h=*(const uint32_t*)rid;int t=*(const int*)((uintptr_t)rid+4);for(int i=0;i<17;++i){if(g_RainFiles[i].h==h&&(g_RainFiles[i].t==t||(g_RainFiles[i].t==4&&t==5))){if(!g_RainFiles[i].mem){FILE* f=fopen(g_RainFiles[i].fn,"rb");if(f){fseek(f,0,SEEK_END);int s=(int)ftell(f);fseek(f,0,SEEK_SET);uint8_t* b=(uint8_t*)VirtualAlloc(0,s+64,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);if(b){fread(b,1,s,f);g_RainFiles[i].mem=b;g_RainFiles[i].sz=s;}fclose(f);}}if(g_RainFiles[i].mem){FILE* lf=fopen("C:\\USM_Mod\\Work\\Ultimate Spider-Man\\Scripts\\rain_log.txt","a");if(lf){fprintf(lf,"HIT h=%08X t=%d\n",h,t);fclose(lf);}if(msz)*msz=g_RainFiles[i].sz;if(slot)*slot=0;return g_RainFiles[i].mem;}}}}return r;}
typedef bool(__cdecl*RawIfEx_t)();static RawIfEx_t origIfEx=0;
bool __stdcall OnGetResIfExists(const void* rid,void* a2,uint8_t** a3,void* slot,int* msz){
    if(g_NativeRainMode==1&&CanRead((uintptr_t)rid,8)){
        uint32_t h=*(const uint32_t*)rid;int t=*(const int*)((uintptr_t)rid+4);
        FILE* lf=fopen("C:\\USM_Mod\\Work\\Ultimate Spider-Man\\Scripts\\rain_log.txt","a");
        if(lf){fprintf(lf,"IFEX h=%08X t=%d\n",h,t);fclose(lf);}
        for(int i=0;i<17;++i){
            if(g_RainFiles[i].h==h&&(g_RainFiles[i].t==t||(g_RainFiles[i].t==4&&t==5))){
                if(!g_RainFiles[i].mem){FILE* f=fopen(g_RainFiles[i].fn,"rb");if(f){fseek(f,0,SEEK_END);int s=(int)ftell(f);fseek(f,0,SEEK_SET);uint8_t* b=(uint8_t*)VirtualAlloc(0,s+64,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);if(b){fread(b,1,s,f);g_RainFiles[i].mem=b;g_RainFiles[i].sz=s;}fclose(f);}}
                if(g_RainFiles[i].mem){if(msz)*msz=g_RainFiles[i].sz;if(a3)*a3=g_RainFiles[i].mem;return true;}
            }
        }
    }
    return false;
}
__declspec(naked) void hkGetResIfExists(){
    __asm{
        pushad
        push [esp+44]
        push [esp+44]
        push [esp+44]
        push [esp+44]
        push eax
        call OnGetResIfExists
        test al,al
        jnz hit_ok
        popad
        jmp origIfEx
    hit_ok:
        popad
        mov al,1
        ret
    }
}
void EnsureResHook(){if(g_GetResHooked)return;FILE* lf0=fopen("C:\\USM_Mod\\Work\\Ultimate Spider-Man\\Scripts\\rain_log.txt","a");if(lf0){fprintf(lf0,"HOOK_TRY b0=%02X\n",*(uint8_t*)0x00531B30);fclose(lf0);}uint8_t* tr=(uint8_t*)VirtualAlloc(0,32,MEM_COMMIT|MEM_RESERVE,PAGE_EXECUTE_READWRITE);if(!tr)return;memcpy(tr,(void*)0x00531B30,6);tr[6]=0xE9;*(int32_t*)(tr+7)=(int32_t)((uintptr_t)0x00531B36-(uintptr_t)(tr+11));origGetRes=(GetRes_t)tr;DWORD op=0;VirtualProtect((void*)0x00531B30,6,PAGE_EXECUTE_READWRITE,&op);*(uint8_t*)0x00531B30=0xE9;*(int32_t*)0x00531B31=(int32_t)((uintptr_t)&hkGetRes-(uintptr_t)0x00531B35);*(uint8_t*)0x00531B35=0x90;VirtualProtect((void*)0x00531B30,6,op,&op);uint8_t* tr2=(uint8_t*)VirtualAlloc(0,32,MEM_COMMIT|MEM_RESERVE,PAGE_EXECUTE_READWRITE);if(tr2){memcpy(tr2,(void*)0x0052FC30,6);tr2[6]=0xE9;*(int32_t*)(tr2+7)=(int32_t)((uintptr_t)0x0052FC36-(uintptr_t)(tr2+11));origIfEx=(RawIfEx_t)tr2;DWORD op2=0;VirtualProtect((void*)0x0052FC30,6,PAGE_EXECUTE_READWRITE,&op2);*(uint8_t*)0x0052FC30=0xE9;*(int32_t*)0x0052FC31=(int32_t)((uintptr_t)&hkGetResIfExists-(uintptr_t)0x0052FC35);*(uint8_t*)0x0052FC35=0x90;VirtualProtect((void*)0x0052FC30,6,op2,&op2);}g_GetResHooked=1;FILE* lf1=fopen("C:\\USM_Mod\\Work\\Ultimate Spider-Man\\Scripts\\rain_log.txt","a");if(lf1){fprintf(lf1,"HOOK_DONE b0=%02X\n",*(uint8_t*)0x00531B30);fclose(lf1);}}
uint32_t CallCreatePfxStr(const char* s){VmStk st={0};for(int i=0;i<96;++i)st.buf[i]=0x7BAD05CFu;st.buffer=(char*)st.buf;st.buf[0]=(uint32_t)s;st.SP=st.buffer+4;uint32_t dummy[8]={0};((SlfFn_t)0x00678E20)(dummy,0,&st,0);return st.buf[0];}
uint8_t* MakeCachedFx(uint32_t entHash,int poolCnt){uint8_t* fx=(uint8_t*)calloc(1,0x40);fnCseCtor(fx,0);*(uint32_t*)(fx+0x00)=entHash;*(int32_t*)(fx+0x04)=4;*(uint32_t*)(fx+0x08)=entHash;*(int32_t*)(fx+0x0C)=4;*(int32_t*)(fx+0x38)=poolCnt;fnCseFill(fx,0);return fx;}
void InstallHooks();
void UpdateNativeRain(){EnsureResHook();if(g_NativeRainMode!=1)return;static DWORD s_dbg=0;if(GetTickCount()-s_dbg>2000){s_dbg=GetTickCount();FILE* lf=fopen("C:\\USM_Mod\\Work\\Ultimate Spider-Man\\Scripts\\rain_log.txt","a");if(lf){fprintf(lf,"tick hero=%08X pfx=%08X\n",(uint32_t)GetHero(),CallCreatePfxStr("effects\\aeps\\fx_rainfall"));fclose(lf);}}uintptr_t hero=GetHero();if(!CanRead(hero,0x20))return;uintptr_t hpo=*(uintptr_t*)(hero+0x14);if(!CanRead(hpo,0x40))return;float hx=*(float*)(hpo+0x30),hy=*(float*)(hpo+0x34),hz=*(float*)(hpo+0x38);if(!g_SfxInited){g_SfxInited=1;__try{fnLoadSndBank("s01_fathers_pride",false);}__except(1){}}if(!g_FxSplash)g_FxSplash=MakeCachedFx(0x0E238CD2u,6);if(!g_FxPuddle)g_FxPuddle=MakeCachedFx(0x077A3645u,4);if(!g_FxLtng)g_FxLtng=MakeCachedFx(0x8E5CE0A1u,2);DWORD now=GetTickCount();float nrm[3]={0.f,1.f,0.f},vel[3]={0.f,-12.f,0.f};if(now-g_LastSpawnMs>=2000){g_LastSpawnMs=now;uint32_t resPfx=0;__try{resPfx=CallCreatePfxStr("effects\\aeps\\fx_rainfall");}__except(1){}FILE* lf=fopen("Scripts\\rain_log.txt","a");if(lf){fprintf(lf,"pfx=%08X\n",resPfx);fclose(lf);}float ps[3]={hx,hy+0.1f,hz};__try{fnCseSpawn(g_FxSplash,0,false,ps,nrm,0,0,0,vel,false,false);fnCseSpawn(g_FxPuddle,0,false,ps,nrm,0,0,0,vel,false,false);}__except(1){}}if(now-g_LastLtngMs>=6000){g_LastLtngMs=now;float pl[3]={hx,hy+18.f,hz+15.f};__try{fnCseSpawn(g_FxLtng,0,false,pl,nrm,0,0,0,vel,false,false);}__except(1){}}__try{fnCseAdv(g_FxSplash,0,0.016f);fnCseAdv(g_FxPuddle,0,0.016f);fnCseAdv(g_FxLtng,0,0.016f);}__except(1){}}
void ApplyTod(){if(g_NativeRainMode==-1&&CanRead(0x0091E000,4)&&*(int*)0x0091E000==2){fnSwitchTod(g_LockTod>=0?g_LockTod:1);fnUpdateShadows();}if(g_LockTod<0)return;if(!IsBadWritePtr((void*)0x0095C1EC,4))*(float*)0x0095C1EC=(g_LockTod==0)? 69.0f : 240.0f;DWORD now=GetTickCount();int cur=CanRead(0x0091E000,4)?*(int*)0x0091E000:-1;if(cur!=g_LockTod||now-g_LastTodMs>400){fnSwitchTod(g_LockTod);fnUpdateShadows();g_LastTodMs=now;}}uintptr_t ExecScSmart(uint32_t h){uintptr_t th=0;uint32_t rc=0xB67F0C12u;uintptr_t so=fnFindObj(&rc);if(CanRead(so,0x10)){uintptr_t inst=*(uintptr_t*)(so+8);if(CanRead(inst,0x34))th=fnRunSc(h,inst);}if(!th&&CanRead(0x0096BB50,4)){uintptr_t gsoi=*(uintptr_t*)0x0096BB50;if(CanRead(gsoi,0x34))th=fnRunSc(h,gsoi);}return th;}void RunConsoleCmd(const char*raw){if(!raw||!*raw)return;char*buf=(char*)calloc(1,128);strncpy(buf,raw,127);char*cmd=buf;while(*cmd==' ')cmd++;if(!_strnicmp(cmd,"rain ",5)){int rv=atoi(cmd+5);g_NativeRainMode=(rv!=0)?1:-1;if(g_NativeRainMode==1){g_LockTod=2;g_LastTodMs=0;}else if(g_LockTod==2){g_LockTod=1;g_LastTodMs=0;}InstallHooks();SetWindowTextA(g_LblCmd,g_NativeRainMode==1?"OK: Native Rain ON":"OK: Native Rain OFF");free(buf);return;}if(!_strnicmp(cmd,"snow ",5)){g_Snow=(atoi(cmd+5)!=0);g_SnowInit=false;SetWindowTextA(g_LblCmd,g_Snow?"OK: snow ON":"OK: snow OFF");free(buf);return;}if(!_strnicmp(cmd,"wind ",5)){g_Wind=(float)atof(cmd+5);SetWindowTextA(g_LblCmd,"OK: wind set");free(buf);return;}if(!_strnicmp(cmd,"tod ",4)){int t=atoi(cmd+4);if(t>=0&&t<=3){g_LockTod=t;ApplyTod();SetWindowTextA(g_LblCmd,"OK: tod switched");}else SetWindowTextA(g_LblCmd,"ERR: tod 0..3");free(buf);return;}if(!_strnicmp(cmd,"force_mission ",14)){const char*mn=cmd+14;while(*mn==' ')mn++;if(CanRead(0x00968518,4)){uintptr_t mm=*(uintptr_t*)0x00968518;if(CanRead(mm,0x20)){fnForceMsn(mm,0,mn,0,0);SetWindowTextA(g_LblCmd,"OK: force_mission");}}free(buf);return;}const char*arg=cmd;if(!_strnicmp(cmd,"sc ",3)){arg=cmd+3;while(*arg==' ')arg++;}uint32_t h=0;if(!_strnicmp(arg,"0x",2))h=(uint32_t)strtoul(arg+2,0,16);else fnSetHash(&h,arg);uintptr_t th=ExecScSmart(h);char*out=(char*)calloc(1,128);sprintf(out,th?"OK: %s -> 0x%X":"MISS: %s (0x%X)",arg,th?(uint32_t)th:h);SetWindowTextA(g_LblCmd,out);free(out);free(buf);}typedef void(__cdecl*NglAddQuad_t)(void*);
void AddRoundFlake(void* q,float sx,float sy,float rx,float ry,uint32_t cCore,uint32_t cHalo){void* wt=CanRead(0x00973840,4)?*(void**)0x00973840:0;memset(q,0,100);float* f=(float*)q;uint32_t* u=(uint32_t*)q;*(float*)((uintptr_t)q+0x50)=0.05f;*(void**)((uintptr_t)q+0x54)=wt;*(uint32_t*)((uintptr_t)q+0x58)=2;*(f+0)=sx-rx;*(f+1)=sy-ry*0.72f;*(f+2)=0.f;*(f+3)=0.f;*(u+4)=cHalo;*(f+5)=sx+rx;*(f+6)=sy-ry*0.72f;*(f+7)=1.f;*(f+8)=0.f;*(u+9)=cHalo;*(f+10)=sx-rx;*(f+11)=sy+ry*0.72f;*(f+12)=0.f;*(f+13)=1.f;*(u+14)=cHalo;*(f+15)=sx+rx;*(f+16)=sy+ry*0.72f;*(f+17)=1.f;*(f+18)=1.f;*(u+19)=cHalo;((NglAddQuad_t)0x0077AFE0)(q);*(f+0)=sx-rx*0.72f;*(f+1)=sy-ry;*(u+4)=cHalo;*(f+5)=sx+rx*0.72f;*(f+6)=sy-ry;*(u+9)=cHalo;*(f+10)=sx-rx*0.72f;*(f+11)=sy+ry;*(u+14)=cHalo;*(f+15)=sx+rx*0.72f;*(f+16)=sy+ry;*(u+19)=cHalo;((NglAddQuad_t)0x0077AFE0)(q);*(f+0)=sx-rx*0.52f;*(f+1)=sy-ry*0.52f;*(u+4)=cCore;*(f+5)=sx+rx*0.52f;*(f+6)=sy-ry*0.52f;*(u+9)=cCore;*(f+10)=sx-rx*0.52f;*(f+11)=sy+ry*0.52f;*(u+14)=cCore;*(f+15)=sx+rx*0.52f;*(f+16)=sy+ry*0.52f;*(u+19)=cCore;((NglAddQuad_t)0x0077AFE0)(q);}
void RenderSnowInScene(){if(!g_Snow)return;int W=1024,H=768;if(CanRead(0x00971F94,4)){uintptr_t dev=*(uintptr_t*)0x00971F94;if(CanRead(dev,8)){uintptr_t vt=*(uintptr_t*)dev;if(CanRead(vt,0xC4)){uint32_t* vp=(uint32_t*)calloc(6,4);((int(__stdcall*)(uintptr_t,uint32_t*))(*(uintptr_t*)(vt+0xC0)))(dev,vp);if(*(vp+2)>=320&&*(vp+3)>=240){W=(int)*(vp+2);H=(int)*(vp+3);}free(vp);}}}float cx=0,cy=20,cz=0,rx=1,ry=0,rz=0,ux=0,uy=1,uz=0,fx=0,fy=0,fz=1;float hx=0,hy=-9999.f,hz=0,hvx=0,hvy=0,hvz=0;bool hasHero=false;uintptr_t hero=GetHero();if(CanRead(hero,0x74)){uintptr_t hpo=*(uintptr_t*)(hero+0x14);if(CanRead(hpo,0x40)){hx=*(float*)(hpo+0x30);hy=*(float*)(hpo+0x34)+0.95f;hz=*(float*)(hpo+0x38);hasHero=true;}uintptr_t phys=*(uintptr_t*)(hero+0x6C);if(CanRead(phys,0x30)){hvx=*(float*)(phys+0x20);hvy=*(float*)(phys+0x24);hvz=*(float*)(phys+0x28);}}if(CanRead(0x009682E0,4)){uintptr_t g=*(uintptr_t*)0x009682E0;if(CanRead(g+0x60,4)){uintptr_t cam=*(uintptr_t*)(g+0x5C);if(CanRead(cam,0x18)){uintptr_t po=*(uintptr_t*)(cam+0x14);if(CanRead(po,0x40)){rx=*(float*)(po+0);ry=*(float*)(po+4);rz=*(float*)(po+8);ux=*(float*)(po+16);uy=*(float*)(po+20);uz=*(float*)(po+24);fx=*(float*)(po+32);fy=*(float*)(po+36);fz=*(float*)(po+40);cx=*(float*)(po+48);cy=*(float*)(po+52);cz=*(float*)(po+56);}}}}if(!g_SnowPts){g_SnowPts=(Snow3D*)calloc(4500,sizeof(Snow3D));g_SnowInit=false;}if(!g_SnowInit){for(int i=0;i<4500;++i){Snow3D* d=g_SnowPts+i;d->x=cx+((rand()%4800)-2400)*0.01f;d->y=cy+((rand()%3200)-1600)*0.01f;d->z=cz+((rand()%4800)-2400)*0.01f;d->vx=((rand()%100)-50)*0.002f;d->vy=0.45f+(rand()%100)*0.009f;d->vz=((rand()%100)-50)*0.002f;d->sz=0.85f+(rand()%100)*0.022f;d->kind=(i%3);}g_SnowInit=true;}void* q=malloc(112);float t=GetTickCount()*0.003f,gust=g_Wind*(0.75f+0.35f*sinf(t*0.8f)),fov=(float)W*0.85f;float hSpd=sqrtf(hvx*hvx+hvy*hvy+hvz*hvz);for(int i=0;i<4500;++i){Snow3D* d=g_SnowPts+i;d->y-=0.085f*d->vy;d->x+=sinf(t+i*0.37f)*0.03f+0.15f*gust+d->vx;d->z+=cosf(t+i*0.29f)*0.03f+0.05f*gust+d->vz;if(hasHero){float rxp=d->x-hx,ryp=d->y-hy,rzp=d->z-hz;float dist2=rxp*rxp+ryp*ryp+rzp*rzp;if(dist2<2.1f&&dist2>0.001f){float dist=sqrtf(dist2),push=(1.45f-dist)*0.85f;d->x+=(rxp/dist)*push+hvx*0.025f;d->y+=(ryp/dist)*push+0.05f;d->z+=(rzp/dist)*push+hvz*0.025f;}else if(dist2<14.0f&&hSpd>4.0f){float swirl=(14.0f-dist2)*0.004f;d->x+=(-rzp*0.4f-hvx*0.04f)*swirl;d->y+=(0.6f-hvy*0.02f)*swirl;d->z+=(rxp*0.4f-hvz*0.04f)*swirl;}}if(d->x-cx>24.f)d->x-=48.f;if(d->x-cx<-24.f)d->x+=48.f;if(d->y-cy>16.f)d->y-=32.f;if(d->y-cy<-16.f)d->y+=32.f;if(d->z-cz>24.f)d->z-=48.f;if(d->z-cz<-24.f)d->z+=48.f;float dx=d->x-cx,dy=d->y-cy,dz=d->z-cz;float vz=dx*fx+dy*fy+dz*fz;if(vz<1.2f||vz>42.f)continue;float vx=dx*rx+dy*ry+dz*rz,vy=dx*ux+dy*uy+dz*uz;float sx=W*0.5f+(vx/vz)*fov,sy=H*0.5f-(vy/vz)*fov;if(sx<2||sx>=W-4||sy<2||sy>=H-4)continue;float rad=(15.f/vz)*d->sz;if(rad<1.3f)rad=1.3f;if(rad>5.5f)rad=5.5f;float strk=(hSpd>8.0f&&vz<14.f)?(rad*(1.0f+hSpd*0.028f)):rad;if(d->kind==0)AddRoundFlake(q,sx,sy,rad*0.65f,rad*0.65f,0xB8E6F8FFu,0x48B8DCFFu);else if(d->kind==1)AddRoundFlake(q,sx,sy,rad,strk,0xE8F6FFFFu,0x64C6E4FFu);else AddRoundFlake(q,sx,sy,rad*1.2f,strk*1.2f,0xF8FFFFFFu,0x78D0EEFFu);}free(q);}
static uintptr_t g_TexSnowRoad=0,g_TexSnowRoof=0,g_TexFrost=0;
struct CachedTexInfo{uintptr_t origDx;uint32_t hash;uint8_t cls;};
static std::unordered_map<uintptr_t,CachedTexInfo> g_TexCache;
void AddRefDxTex(uintptr_t dxTex){
  if(dxTex<0x00100000u||dxTex>0x7FFF0000u)return;
  uintptr_t vt=*(uintptr_t*)dxTex;
  if(vt>0x00100000u&&vt<0x7FFF0000u)((uint32_t(__stdcall*)(uintptr_t))(*(uintptr_t*)(vt+0x04)))(dxTex);
}
uintptr_t MakeProcSnowTex(int mode){
  if(!CanRead(0x00971F94,4))return 0;uintptr_t dev=*(uintptr_t*)0x00971F94;if(!CanRead(dev,8))return 0;uintptr_t vt=*(uintptr_t*)dev;if(!CanRead(vt,0x64))return 0;
  if(((int(__stdcall*)(uintptr_t))(*(uintptr_t*)(vt+0x0C)))(dev)!=0)return 0;
  uintptr_t tex=0;
  int hr=((int(__stdcall*)(uintptr_t,uint32_t,uint32_t,uint32_t,uint32_t,uint32_t,uint32_t,uintptr_t*,void*))(*(uintptr_t*)(vt+0x5C)))(dev,256,256,0,0x00000400,21,1,&tex,0);
  if(hr<0||!CanRead(tex,8))return 0;
  uintptr_t tvt=*(uintptr_t*)tex;uint32_t* lr=(uint32_t*)calloc(4,4);
  if(((int(__stdcall*)(uintptr_t,uint32_t,uint32_t*,void*,uint32_t))(*(uintptr_t*)(tvt+0x4C)))(tex,0,lr,0,0)>=0&&*(lr+1)){
    int pitch=(int)(*(lr+0))/4;uint32_t* px=(uint32_t*)(*(uintptr_t*)(lr+1));
    for(int y=0;y<256;++y){
      for(int x=0;x<256;++x){
        uint32_t h=(uint32_t)(x*374761393u+y*668265263u);h=(h^(h>>13))*1274126177u;int n=(int)((h>>24)&31)-15;
        uint32_t h2=(uint32_t)((x/4)*1597334677u+(y/4)*3812015801u);h2=(h2^(h2>>15))*2246822519u;int clump=(int)((h2>>24)&31)-15;
        float fx=(float)x*0.049087f,fy=(float)y*0.049087f;
        float drift=sinf(fx)*cosf(fy)+0.5f*sinf(fx*2.f+fy*2.f)+0.25f*cosf(fx*4.f-fy*2.f);
        int r=244,g=248,b=255;
        if(mode==0){
          float v=(float)y/255.f;float edge=fabsf(v-0.5f)*2.f;
          float wobble=0.04f*sinf(fx*2.f)+0.02f*cosf(fx*5.f);
          float rut1=expf(-((v-0.31f)*(v-0.31f))*180.f),rut2=expf(-((v-0.69f)*(v-0.69f))*180.f);
          float snowAmt=fmaxf(0.f,fminf(1.f,(edge+wobble-0.60f)*3.4f+0.14f-0.50f*(rut1+rut2)+drift*0.08f));
          if(v>0.490f&&v<0.510f&&((x/20)%2)==0)snowAmt=fmaxf(snowAmt,0.52f);
          int ar=54+n/3+clump/3,ag=58+n/3+clump/3,ab=66+n/3+clump/3;
          int sr=242+(int)(drift*9.f)+n/4,sg=247+(int)(drift*8.f)+n/4,sb=254+(int)(drift*5.f)+n/4;
          r=(int)(ar*(1.f-snowAmt)+sr*snowAmt);
          g=(int)(ag*(1.f-snowAmt)+sg*snowAmt);
          b=(int)(ab*(1.f-snowAmt)+sb*snowAmt);
        }else if(mode==1){
          int d=(int)(drift*14.f)+clump/2+n/4;
          r=242+d;g=247+d;b=254+d/2;
          if(n>12){r=255;g=255;b=255;}
        }else{
          int row=y/16;int bx=(x+((row&1)?16:0))%32;int by=y%16;
          bool mortar=(bx==0||by==0);
          float frostMask=fmaxf(0.f,fminf(1.f,0.68f+drift*0.28f+(float)clump*0.015f));
          int br=mortar?225:195+n/3,bg=mortar?232:202+n/3,bb=mortar?245:218+n/3;
          int fr=244+n/4,fg=249+n/4,fb=255;
          r=(int)(br*(1.f-frostMask)+fr*frostMask);
          g=(int)(bg*(1.f-frostMask)+fg*frostMask);
          b=(int)(bb*(1.f-frostMask)+fb*frostMask);
        }
        if(r<12)r=12;if(r>255)r=255;if(g<12)g=12;if(g>255)g=255;if(b<12)b=12;if(b>255)b=255;
        px[y*pitch+x]=0xFF000000u|((uint32_t)r<<16)|((uint32_t)g<<8)|(uint32_t)b;
      }
    }
    ((int(__stdcall*)(uintptr_t,uint32_t))(*(uintptr_t*)(tvt+0x50)))(tex,0);
  }
  free(lr);return tex;
}
uint8_t ClassifyCityTex(const char* raw){
  char s[40];int len=0;for(;len<32&&raw[len];++len){char ch=raw[len];if(ch>='A'&&ch<='Z')ch=(char)(ch+32);s[len]=ch;}s[len]=0;
  if(len<3)return 0;
  if(strstr(s,"blg_")||strstr(s,"wall")||strstr(s,"wll")||strstr(s,"brick")||strstr(s,"brk_")||strstr(s,"win")||strstr(s,"glass")||strstr(s,"door")||strstr(s,"sign")||strstr(s,"bill")||strstr(s,"ad_")||strstr(s,"store")||strstr(s,"shop")||strstr(s,"apt")||strstr(s,"front")||strstr(s,"facade")||strstr(s,"road")||strstr(s,"street")||strstr(s,"asphalt")||strstr(s,"hwy")||strstr(s,"avenue")||strstr(s,"lane")||strstr(s,"cross")||strstr(s,"xwalk")||strstr(s,"xwlk")||strstr(s,"zebra")||strstr(s,"str_base")||strstr(s,"obj_")||strstr(s,"vent")||strstr(s,"tower")||strstr(s,"tank")||strstr(s,"water")||strstr(s,"pipe")||strstr(s,"duct")||strstr(s,"hvac")||strstr(s,"spidey")||strstr(s,"venom")||strstr(s,"ped")||strstr(s,"car")||strstr(s,"veh")||strstr(s,"hud")||strstr(s,"font")||strstr(s,"icon")||strstr(s,"sky")||strstr(s,"fire")||strstr(s,"web")||strstr(s,"face")||strstr(s,"body")||strstr(s,"eye")||strstr(s,"hit"))return 0;
  if(strstr(s,"rain")||strstr(s,"ltng")||strstr(s,"halo_02")||strstr(s,"bolt")||strstr(s,"parker")||strstr(s,"peter")||strstr(s,"spidey")||strstr(s,"venom")||strstr(s,"carnage")||strstr(s,"mj")||strstr(s,"mary")||strstr(s,"johnny")||strstr(s,"goblin")||strstr(s,"head")||strstr(s,"face")||strstr(s,"skin")||strstr(s,"hair")||strstr(s,"eye")||strstr(s,"hand")||strstr(s,"body")||strstr(s,"shirt")||strstr(s,"pant")||strstr(s,"shoe")||strstr(s,"jacket")||strstr(s,"suit")||strstr(s,"costume")||strstr(s,"ch_"))return 0;if(strstr(s,"rf_")||strstr(s,"roof")||strstr(s,"sidewalk")||strstr(s,"curb")||strstr(s,"busmwalk")||strstr(s,"grass")||strstr(s,"park")||strstr(s,"ground")||strstr(s,"dirt")||strstr(s,"plaza")||strstr(s,"concrete")||strstr(s,"conctop")||strstr(s,"ledge")||strstr(s,"pave"))return 2;
  if(strstr(s,"tree")||strstr(s,"leaf")||strstr(s,"bush")||strstr(s,"hedge"))return 3;
  return 0;
}
void __stdcall OnBindTexSafe(uintptr_t tex){
  if(tex<0x00100000u||tex>0x7FFF0000u)return;
  uint32_t nameHash=*(uint32_t*)(tex+0x60);
  auto it=g_TexCache.find(tex);
  if(it!=g_TexCache.end()&&it->second.hash!=nameHash){g_TexCache.erase(it);it=g_TexCache.end();}
  if(!g_WinterCity){
    if(it!=g_TexCache.end()&&it->second.origDx){
      uintptr_t cur=*(uintptr_t*)(tex+0x3C);
      if(cur==g_TexSnowRoad||cur==g_TexSnowRoof||cur==g_TexFrost)*(uintptr_t*)(tex+0x3C)=it->second.origDx;
      g_TexCache.erase(it);
    }
    return;
  }
  if(!g_TexSnowRoof||!g_TexFrost)return;
  uintptr_t cur=*(uintptr_t*)(tex+0x3C);
  if(!cur||cur==g_TexSnowRoof||cur==g_TexFrost)return;
  uint8_t cls=0;
  if(it!=g_TexCache.end()){cls=it->second.cls;}
  else{
    cls=ClassifyCityTex((const char*)(tex+0x64));
    if(cls==0)cls=ClassifyCityTex((const char*)(tex+0x60));
    CachedTexInfo info;info.origDx=cur;info.hash=nameHash;info.cls=cls;
    g_TexCache[tex]=info;
    if(cls==2||cls==3)AddRefDxTex((cls==2)?g_TexSnowRoof:g_TexFrost);
  }
  if(cls==2||cls==3){
    uintptr_t target=(cls==2)?g_TexSnowRoof:g_TexFrost;
    if(it!=g_TexCache.end()&&it->second.origDx!=cur){it->second.origDx=cur;AddRefDxTex(target);}
    *(uintptr_t*)(tex+0x3C)=target;
  }
}
void __stdcall OnBindTex(uintptr_t tex){__try{OnBindTexSafe(tex);}__except(1){}}__declspec(naked) void hkSetTexture(){__asm{pushad}__asm{mov eax,[esp+0x28]}__asm{push eax}__asm{call OnBindTex}__asm{popad}__asm{jmp dword ptr [g_TrampSetTex]}}
void __stdcall OnAepsPostRender(){__try{RenderSnowInScene();}__except(1){}}__declspec(naked) void hkAepsDirect(){__asm{pushad}__asm{call OnAepsPostRender}__asm{popad}__asm{jmp dword ptr [g_TrampAeps]}}void EnsureAepsHook(){if(g_AepsHooked)return;DWORD op;g_TrampAeps=(uint8_t*)VirtualAlloc(0,32,MEM_COMMIT|MEM_RESERVE,PAGE_EXECUTE_READWRITE);if(g_TrampAeps&&VirtualProtect((void*)0x004EA9F0,16,PAGE_EXECUTE_READWRITE,&op)){memcpy(g_TrampAeps,(void*)0x004EA9F0,9);*(g_TrampAeps+9)=0xE9;*(int32_t*)(g_TrampAeps+10)=(int32_t)(0x004EA9F9-(uintptr_t)(g_TrampAeps+14));*(uint8_t*)0x004EA9F0=0xE9;*(int32_t*)0x004EA9F1=(int32_t)((uintptr_t)hkAepsDirect-0x004EA9F5);*(uint8_t*)0x004EA9F5=0x90;*(uint8_t*)0x004EA9F6=0x90;*(uint8_t*)0x004EA9F7=0x90;*(uint8_t*)0x004EA9F8=0x90;VirtualProtect((void*)0x004EA9F0,16,op,&op);g_AepsHooked=true;}}
void EnsureTexHook(){if(g_TrampSetTex)return;DWORD op;g_TrampSetTex=(uint8_t*)VirtualAlloc(0,32,MEM_COMMIT|MEM_RESERVE,PAGE_EXECUTE_READWRITE);if(g_TrampSetTex&&VirtualProtect((void*)0x007754B0,12,PAGE_EXECUTE_READWRITE,&op)){memcpy(g_TrampSetTex,(void*)0x007754B0,8);*(g_TrampSetTex+8)=0xE9;*(int32_t*)(g_TrampSetTex+9)=(int32_t)(0x007754B8-(uintptr_t)(g_TrampSetTex+13));*(uint8_t*)0x007754B0=0xE9;*(int32_t*)0x007754B1=(int32_t)((uintptr_t)hkSetTexture-0x007754B5);*(uint8_t*)0x007754B5=0x90;*(uint8_t*)0x007754B6=0x90;*(uint8_t*)0x007754B7=0x90;VirtualProtect((void*)0x007754B0,12,op,&op);}}void UpdateWorld(){ApplyTod();EnsureAepsHook();EnsureTexHook();UpdateNativeRain();if(g_WinterCity){if(!g_TexSnowRoad)g_TexSnowRoad=MakeProcSnowTex(0);if(!g_TexSnowRoof)g_TexSnowRoof=MakeProcSnowTex(1);if(!g_TexFrost)g_TexFrost=MakeProcSnowTex(2);}ApplyTod();uintptr_t hero=GetHero();if(g_CombatActive&&CanRead(hero,0x90)){static std::unordered_map<uintptr_t,float> s_hp;static int s_tk=0;static DWORD s_lastMs=0;if(hero!=g_PrevHeroPtr){g_PrevHeroPtr=hero;s_hp.clear();}DWORD nowMs=GetTickCount();if(nowMs-s_lastMs>=45){s_lastMs=nowMs;if((++s_tk%40)==1||s_hp.empty()){s_hp.clear();MEMORY_BASIC_INFORMATION m;for(uintptr_t a=0x00A00000;a<0x7FEE0000;a=(uintptr_t)m.BaseAddress+m.RegionSize){if(!VirtualQuery((void*)a,&m,sizeof(m)))break;if(m.State==MEM_COMMIT&&m.Type==MEM_PRIVATE&&m.Protect==PAGE_READWRITE){uintptr_t b=(uintptr_t)m.BaseAddress,e=b+m.RegionSize-16;for(uintptr_t p=b;p<e;p+=4){float cur=*(float*)p,mn=*(float*)(p+4),mxv=*(float*)(p+8);if(mn==0.f&&cur>=25.f&&cur<=mxv&&(mxv==100.f||mxv==200.f))s_hp[p]=cur;}}}}if(g_EnemyDmg>1.01f){for(auto it=s_hp.begin();it!=s_hp.end();){if(IsBadWritePtr((void*)it->first,4)){it=s_hp.erase(it);continue;}float nh=*(float*)it->first,oh=it->second;if(oh-nh>=2.0f&&nh>=-50.f&&oh-nh<90.f){float adj=fmaxf(0.f,oh-(oh-nh)*g_EnemyDmg);*(float*)it->first=adj;it->second=adj;}else if(nh>oh&&nh<=200.f)it->second=nh;++it;}}}uintptr_t phys=*(uintptr_t*)(hero+0x6C);if(g_SpideySpeed>1.01f&&CanRead(phys,0x180)){uint32_t pf=*(uint32_t*)(phys+0x0C);if(pf&0x80000){uintptr_t bp=*(uintptr_t*)(phys+0x178);if(CanRead(bp,0x10)){uintptr_t* rbs=*(uintptr_t**)(bp+0x08);if(CanRead((uintptr_t)rbs,40)){for(int i=0;i<10;++i){uintptr_t rb=*(rbs+i);if(CanWrite(rb,0xE0)){float vx=*(float*)(rb+0xD0),vz=*(float*)(rb+0xD8);float v2=vx*vx+vz*vz;if(v2>2.f&&v2<2500.f){float b=1.f+(g_SpideySpeed-1.f)*0.035f;*(float*)(rb+0xD0)=vx*b;*(float*)(rb+0xD8)=vz*b;}}}}}}}}if(!CanRead(g_StormActor,0x80)||*(uint32_t*)(g_StormActor+0x10)!=0x96478E0A){g_StormActor=FindStormByHash();g_HasStormPrev=false;}if(CanRead(g_StormActor,0x80)){uintptr_t po=*(uintptr_t*)(g_StormActor+0x14);if(CanRead(po,0x40)){float x=*(float*)(po+0x30),y=*(float*)(po+0x34),z=*(float*)(po+0x38);if(g_HasStormPrev){float dx=x-g_PrevStormX,dy=y-g_PrevStormY,dz=z-g_PrevStormZ;float step=sqrtf(dx*dx+dy*dy+dz*dz);g_StormRealSpd=step*60.f;if(g_TorchBoost&&g_TorchSpeed>1.01f&&step>0.02f&&step<2.5f){float m=(g_TorchSpeed-1.f)*0.25f;float* pos=(float*)malloc(12);*pos=x+dx*m;*(pos+1)=y+dy*m;*(pos+2)=z+dz*m;fnTeleport(g_StormActor,pos);g_StormVecSpd=step*(1.f+m)*60.f;free(pos);}else g_StormVecSpd=g_StormRealSpd;}g_PrevStormX=x;g_PrevStormY=y;g_PrevStormZ=z;g_HasStormPrev=true;}}else{g_HasStormPrev=false;g_StormRealSpd=0;g_StormVecSpd=0;}}
void __stdcall RunTick(){__try{UpdateCam();UpdateWorld();}__except(1){}}
__declspec(naked) void hkHandleStates(){__asm{pushad}__asm{call RunTick}__asm{popad}__asm{jmp dword ptr [g_TrampTick]}}
void __fastcall hkAiFrameAdvance(uintptr_t aiCore,void*,float dt){__try{if(g_CombatActive&&g_Aggro>1.01f&&CanRead(aiCore+0x64,4)){uintptr_t ow=*(uintptr_t*)(aiCore+0x64);if(ow!=0&&ow!=GetHero())dt*=g_Aggro;}}__except(1){}((void(__thiscall*)(uintptr_t,float))0x006B48A0)(aiCore,dt);}void InstallHooks(){if(g_HooksInstalled)return;DWORD op;if(VirtualProtect((void*)0x006B4B1A,8,PAGE_EXECUTE_READWRITE,&op)){*(int32_t*)0x006B4B1B=(int32_t)((uintptr_t)hkAiFrameAdvance-0x006B4B1F);VirtualProtect((void*)0x006B4B1A,8,op,&op);}if(VirtualProtect((void*)0x006B4C7A,8,PAGE_EXECUTE_READWRITE,&op)){*(int32_t*)0x006B4C7B=(int32_t)((uintptr_t)hkAiFrameAdvance-0x006B4C7F);VirtualProtect((void*)0x006B4C7A,8,op,&op);}if(VirtualProtect((void*)0x006B4B1A,8,PAGE_EXECUTE_READWRITE,&op)){*(int32_t*)0x006B4B1B=(int32_t)((uintptr_t)hkAiFrameAdvance-0x006B4B1F);VirtualProtect((void*)0x006B4B1A,8,op,&op);}if(VirtualProtect((void*)0x006B4C7A,8,PAGE_EXECUTE_READWRITE,&op)){*(int32_t*)0x006B4C7B=(int32_t)((uintptr_t)hkAiFrameAdvance-0x006B4C7F);VirtualProtect((void*)0x006B4C7A,8,op,&op);}g_TrampTick=(uint8_t*)VirtualAlloc(0,32,MEM_COMMIT|MEM_RESERVE,PAGE_EXECUTE_READWRITE);if(g_TrampTick&&VirtualProtect((void*)0x0055D510,8,PAGE_EXECUTE_READWRITE,&op)){memcpy(g_TrampTick,(void*)0x0055D510,6);*(g_TrampTick+6)=0xE9;*(int32_t*)(g_TrampTick+7)=(int32_t)(0x0055D516-(uintptr_t)(g_TrampTick+11));*(uint8_t*)0x0055D510=0xE9;*(int32_t*)0x0055D511=(int32_t)((uintptr_t)hkHandleStates-0x0055D515);*(uint8_t*)0x0055D515=0x90;VirtualProtect((void*)0x0055D510,8,op,&op);}g_HooksInstalled=true;}
void UpdateLabels(){char* b=(char*)malloc(96);sprintf(b,"Spider-Man Speed: %.2fx",g_SpideySpeed);SetWindowTextA(g_Lbl0,b);sprintf(b,"Johnny Storm Speed: %.2fx",g_TorchSpeed);SetWindowTextA(g_Lbl1,b);sprintf(b,"Enemy & Boss Damage: %.2fx",g_EnemyDmg);SetWindowTextA(g_Lbl2,b);sprintf(b,"Enemy & Boss Aggression: %.2fx",g_Aggro);SetWindowTextA(g_Lbl3,b);if(CanRead(g_StormActor,0x18))sprintf(b,"Storm: %.1f m/s (set %.1f)",g_StormRealSpd,g_StormVecSpd);else sprintf(b,"Storm: searching 0x96478E0A...");SetWindowTextA(g_LblTarget,b);free(b);}

LRESULT CALLBACK PanelProc(HWND h,UINT m,WPARAM wp,LPARAM lp){
  if(m==WM_CTLCOLORSTATIC){HDC hdc=(HDC)wp;SetTextColor(hdc,RGB(220,235,255));SetBkColor(hdc,RGB(18,22,38));return(LRESULT)g_BrBg;}
  if(m==WM_CTLCOLOREDIT){HDC hdc=(HDC)wp;SetTextColor(hdc,RGB(240,248,255));SetBkColor(hdc,RGB(28,36,62));return(LRESULT)g_BrEdit;}
  if(m==WM_HSCROLL){
    g_Wind=SendMessageA(g_TrkWind,TBM_GETPOS,0,0)/100.f;
    g_SnowCount=(int)SendMessageA(g_TrkSnowAmt,TBM_GETPOS,0,0);
    char* wb=(char*)malloc(64);sprintf(wb,"Wind: %.2fx",g_Wind);SetWindowTextA(g_LblWind,wb);sprintf(wb,"Snow Flakes: %d",g_SnowCount);SetWindowTextA(g_LblSnowAmt,wb);free(wb);
    g_SpideySpeed=SendMessageA(g_Trk0,TBM_GETPOS,0,0)/100.f;g_TorchSpeed=SendMessageA(g_Trk1,TBM_GETPOS,0,0)/100.f;g_EnemyDmg=SendMessageA(g_Trk2,TBM_GETPOS,0,0)/100.f;g_Aggro=SendMessageA(g_Trk3,TBM_GETPOS,0,0)/100.f;
    UpdateLabels();
  }
  if(m==WM_COMMAND){
    int id=LOWORD(wp);
    if(id==101){g_TorchBoost=(SendMessageA(g_ChkTorch,BM_GETCHECK,0,0)==BST_CHECKED);g_StormActor=0;InstallHooks();UpdateLabels();}
    if(id==102){g_FreeCam=(SendMessageA(g_ChkCam,BM_GETCHECK,0,0)==BST_CHECKED);InstallHooks();}
    if(id==104){g_CombatActive=(SendMessageA(g_ChkCombat,BM_GETCHECK,0,0)==BST_CHECKED);g_PrevHeroHp=-1.f;InstallHooks();}
    if(id==103){SaveIni();SetWindowTextA((HWND)lp,"Saved!");}
    if(id==107||id==108||id==109){g_LockTod=(id==107)?0:(id==108?1:-1);g_LastTodMs=0;if(g_LockTod>=0)InstallHooks();SetWindowTextA(g_BtnDay,g_LockTod==0?"Day [ON]":"Day");SetWindowTextA(g_BtnNight,g_LockTod==1?"Night [ON]":"Night");SetWindowTextA(g_BtnAuto,g_LockTod<0?"Auto [ON]":"Auto");}
    if(id==117){g_WinterCity=(SendMessageA(g_ChkWinter,BM_GETCHECK,0,0)==BST_CHECKED);EnsureTexHook();UpdateNativeRain();if(g_WinterCity){if(!g_TexSnowRoad)g_TexSnowRoad=MakeProcSnowTex(0);if(!g_TexSnowRoof)g_TexSnowRoof=MakeProcSnowTex(1);if(!g_TexFrost)g_TexFrost=MakeProcSnowTex(2);}SetWindowTextA(g_LblCmd,g_WinterCity?"Winter City Cover: ON":"Winter City Cover: OFF");}
    if(id==118||id==119){g_NativeRainMode=(id==118)?1:-1;if(g_NativeRainMode==1){g_LockTod=2;g_LastTodMs=0;SetWindowTextA(g_LblCmd,"Native Rain: ON (0x678E20)");}else{if(g_LockTod==2){g_LockTod=1;g_LastTodMs=0;}SetWindowTextA(g_LblCmd,"Native Rain: OFF");}InstallHooks();SetWindowTextA(g_BtnRainOn,g_NativeRainMode==1?"Native Rain [ON]":"Native Rain ON");SetWindowTextA(g_BtnRainOff,g_NativeRainMode==-1?"Rain OFF [ON]":"Native Rain OFF");}if(id==114){g_Snow=(SendMessageA(g_ChkSnow,BM_GETCHECK,0,0)==BST_CHECKED);g_SnowInit=false;if(g_Snow){InstallHooks();SetWindowTextA(g_LblCmd,"3D Snow (Physics): ON");}}
    if(id==112){char*cmd=(char*)calloc(1,128);GetWindowTextA(g_EdtCmd,cmd,127);RunConsoleCmd(cmd);free(cmd);}
  }
  if(m==WM_CLOSE){g_Menu=false;ShowWindow(h,SW_HIDE);return 0;}
  return DefWindowProcA(h,m,wp,lp);
}
void InitPanel(){INITCOMMONCONTROLSEX ic={sizeof(ic),ICC_BAR_CLASSES};InitCommonControlsEx(&ic);WNDCLASSA wc={0,PanelProc,0,0,GetModuleHandleA(0),0,LoadCursorA(0,IDC_ARROW),(g_BrBg=CreateSolidBrush(RGB(18,22,38))),0,"USM_HC_PANEL"};RegisterClassA(&wc);
g_Panel=CreateWindowExA(WS_EX_TOPMOST,"USM_HC_PANEL","USM Hardcore Mod (F1)",WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU,40,40,650,435,0,0,wc.hInstance,0);
g_ChkCombat=CreateWindowA("BUTTON","Enable Combat & Speed Boost",WS_CHILD|WS_VISIBLE|BS_AUTOCHECKBOX,16,12,295,22,g_Panel,(HMENU)104,wc.hInstance,0);
g_Lbl0=CreateWindowA("STATIC","",WS_CHILD|WS_VISIBLE,16,42,295,18,g_Panel,0,wc.hInstance,0);
g_Trk0=CreateWindowA("msctls_trackbar32","",WS_CHILD|WS_VISIBLE|TBS_HORZ,16,62,295,26,g_Panel,0,wc.hInstance,0);SendMessageA(g_Trk0,TBM_SETRANGE,1,MAKELONG(100,500));SendMessageA(g_Trk0,TBM_SETPOS,1,135);
g_Lbl1=CreateWindowA("STATIC","",WS_CHILD|WS_VISIBLE,16,96,295,18,g_Panel,0,wc.hInstance,0);
g_Trk1=CreateWindowA("msctls_trackbar32","",WS_CHILD|WS_VISIBLE|TBS_HORZ,16,116,295,26,g_Panel,0,wc.hInstance,0);SendMessageA(g_Trk1,TBM_SETRANGE,1,MAKELONG(100,1000));SendMessageA(g_Trk1,TBM_SETPOS,1,165);
g_ChkTorch=CreateWindowA("BUTTON","Torch Speed Boost (Race)",WS_CHILD|WS_VISIBLE|BS_AUTOCHECKBOX,16,150,295,22,g_Panel,(HMENU)101,wc.hInstance,0);
g_LblTarget=CreateWindowA("STATIC","",WS_CHILD|WS_VISIBLE,16,174,295,18,g_Panel,0,wc.hInstance,0);
g_Lbl2=CreateWindowA("STATIC","",WS_CHILD|WS_VISIBLE,16,200,295,18,g_Panel,0,wc.hInstance,0);
g_Trk2=CreateWindowA("msctls_trackbar32","",WS_CHILD|WS_VISIBLE|TBS_HORZ,16,220,295,26,g_Panel,0,wc.hInstance,0);SendMessageA(g_Trk2,TBM_SETRANGE,1,MAKELONG(100,500));SendMessageA(g_Trk2,TBM_SETPOS,1,350);
g_Lbl3=CreateWindowA("STATIC","",WS_CHILD|WS_VISIBLE,16,254,295,18,g_Panel,0,wc.hInstance,0);
g_Trk3=CreateWindowA("msctls_trackbar32","",WS_CHILD|WS_VISIBLE|TBS_HORZ,16,274,295,26,g_Panel,0,wc.hInstance,0);SendMessageA(g_Trk3,TBM_SETRANGE,1,MAKELONG(100,1000));SendMessageA(g_Trk3,TBM_SETPOS,1,154);
SendMessageA(g_ChkCombat,BM_SETCHECK,BST_CHECKED,0);InstallHooks();
g_ChkCam=CreateWindowA("BUTTON","Free Cam (IJKL+UO+Num8246+Shift)",WS_CHILD|WS_VISIBLE|BS_AUTOCHECKBOX,16,312,295,22,g_Panel,(HMENU)102,wc.hInstance,0);
CreateWindowA("BUTTON","Save to INI",WS_CHILD|WS_VISIBLE,16,348,140,28,g_Panel,(HMENU)103,wc.hInstance,0);
g_BtnDay=CreateWindowA("BUTTON","Day",WS_CHILD|WS_VISIBLE,330,12,92,28,g_Panel,(HMENU)107,wc.hInstance,0);
g_BtnNight=CreateWindowA("BUTTON","Night",WS_CHILD|WS_VISIBLE,428,12,92,28,g_Panel,(HMENU)108,wc.hInstance,0);
g_BtnAuto=CreateWindowA("BUTTON","Auto [ON]",WS_CHILD|WS_VISIBLE,526,12,102,28,g_Panel,(HMENU)109,wc.hInstance,0);
g_ChkSnow=CreateWindowA("BUTTON","3D Snow (Physics)",WS_CHILD|WS_VISIBLE|BS_AUTOCHECKBOX,330,52,298,22,g_Panel,(HMENU)114,wc.hInstance,0);
g_LblWind=CreateWindowA("STATIC","Wind: 1.00x",WS_CHILD|WS_VISIBLE,330,82,142,18,g_Panel,0,wc.hInstance,0);
g_TrkWind=CreateWindowA("msctls_trackbar32","",WS_CHILD|WS_VISIBLE|TBS_HORZ,330,102,142,26,g_Panel,0,wc.hInstance,0);SendMessageA(g_TrkWind,TBM_SETRANGE,1,MAKELONG(0,300));SendMessageA(g_TrkWind,TBM_SETPOS,1,100);
g_LblSnowAmt=CreateWindowA("STATIC","Snow Flakes: 2200",WS_CHILD|WS_VISIBLE,482,82,146,18,g_Panel,0,wc.hInstance,0);
g_TrkSnowAmt=CreateWindowA("msctls_trackbar32","",WS_CHILD|WS_VISIBLE|TBS_HORZ,482,102,146,26,g_Panel,0,wc.hInstance,0);SendMessageA(g_TrkSnowAmt,TBM_SETRANGE,1,MAKELONG(400,4500));SendMessageA(g_TrkSnowAmt,TBM_SETPOS,1,2200);
g_ChkWinter=CreateWindowA("BUTTON","Winter City (Snow & Frost Cover)",WS_CHILD|WS_VISIBLE|BS_AUTOCHECKBOX,330,142,298,22,g_Panel,(HMENU)117,wc.hInstance,0);g_BtnRainOn=CreateWindowA("BUTTON","Native Rain ON",WS_CHILD|WS_VISIBLE,330,268,146,26,g_Panel,(HMENU)118,wc.hInstance,0);g_BtnRainOff=CreateWindowA("BUTTON","Native Rain OFF",WS_CHILD|WS_VISIBLE,482,268,146,26,g_Panel,(HMENU)119,wc.hInstance,0);
CreateWindowA("STATIC","Dev Console (snow 1/0 | tod 0..3):",WS_CHILD|WS_VISIBLE,330,180,298,18,g_Panel,0,wc.hInstance,0);
g_EdtCmd=CreateWindowA("EDIT","snow 1",WS_CHILD|WS_VISIBLE|WS_BORDER|ES_AUTOHSCROLL,330,202,216,24,g_Panel,(HMENU)111,wc.hInstance,0);
g_BtnRun=CreateWindowA("BUTTON","Run",WS_CHILD|WS_VISIBLE,552,202,76,24,g_Panel,(HMENU)112,wc.hInstance,0);
g_LblCmd=CreateWindowA("STATIC","Ready.",WS_CHILD|WS_VISIBLE,330,236,298,22,g_Panel,0,wc.hInstance,0);
g_BrEdit=CreateSolidBrush(RGB(28,36,62));{typedef HRESULT(WINAPI*SWT_t)(HWND,LPCWSTR,LPCWSTR);HMODULE ux=GetModuleHandleA("uxtheme.dll");if(ux){SWT_t swt=(SWT_t)GetProcAddress(ux,"SetWindowTheme");if(swt){swt(g_ChkCombat,L"",L"");swt(g_ChkTorch,L"",L"");swt(g_ChkCam,L"",L"");swt(g_ChkSnow,L"",L"");swt(g_ChkWinter,L"",L"");}}}UpdateLabels();}
DWORD WINAPI Worker(LPVOID){InitPanel();bool wasKey=false;MSG msg;for(;;){while(PeekMessageA(&msg,0,0,0,PM_REMOVE)){TranslateMessage(&msg);DispatchMessageA(&msg);}Sleep(40);if(g_Menu&&g_TorchBoost)UpdateLabels();bool key=(GetAsyncKeyState(VK_F1)&0x8000)||(GetAsyncKeyState(VK_INSERT)&0x8000);if(key&&!wasKey){g_Menu=!g_Menu;ShowWindow(g_Panel,g_Menu?SW_SHOW:SW_HIDE);if(g_Menu)SetForegroundWindow(g_Panel);}wasKey=key;}}
BOOL WINAPI DllMain(HINSTANCE h,DWORD r,LPVOID){if(r==DLL_PROCESS_ATTACH){DisableThreadLibraryCalls(h);CreateThread(0,1048576,Worker,0,0,0);}return 1;}







