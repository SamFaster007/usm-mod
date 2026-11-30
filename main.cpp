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
static int g_LockTod=-1;static DWORD g_LastTodMs=0;static bool g_Snow=false,g_AepsHooked=false;static float g_Wind=1.0f;struct Snow3D{float x,y,z,vx,vy,vz,sz;int kind;};static Snow3D* g_SnowPts=0;static bool g_SnowInit=false;static uint8_t* g_TrampAeps=0;static HBRUSH g_BrBg=0,g_BrEdit=0;static bool g_Menu=false,g_FreeCam=false,g_PrevCam=false,g_TorchBoost=false,g_CombatActive=true,g_HooksInstalled=false,g_WebMode=false;
static HWND g_Panel=0,g_Lbl0=0,g_Lbl1=0,g_Lbl2=0,g_Lbl3=0,g_LblTarget=0,g_Trk0=0,g_Trk1=0,g_Trk2=0,g_Trk3=0,g_ChkTorch=0,g_ChkCam=0,g_ChkCombat=0,g_BtnDay=0,g_BtnNight=0,g_BtnAuto=0,g_ChkSnow=0,g_LblWind=0,g_TrkWind=0,g_EdtCmd=0,g_BtnRun=0,g_LblCmd=0,g_ChkWeb=0,g_BtnClrWeb=0;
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
void ApplyTod(){if(g_LockTod<0)return;if(!IsBadWritePtr((void*)0x0095C1EC,4))*(float*)0x0095C1EC=(g_LockTod==0)? 69.0f : 240.0f;DWORD now=GetTickCount();int cur=CanRead(0x0091E000,4)?*(int*)0x0091E000:-1;if(cur!=g_LockTod||now-g_LastTodMs>400){fnSwitchTod(g_LockTod);fnUpdateShadows();g_LastTodMs=now;}}uintptr_t ExecScSmart(uint32_t h){uintptr_t th=0;uint32_t rc=0xB67F0C12u;uintptr_t so=fnFindObj(&rc);if(CanRead(so,0x10)){uintptr_t inst=*(uintptr_t*)(so+8);if(CanRead(inst,0x34))th=fnRunSc(h,inst);}if(!th&&CanRead(0x0096BB50,4)){uintptr_t gsoi=*(uintptr_t*)0x0096BB50;if(CanRead(gsoi,0x34))th=fnRunSc(h,gsoi);}return th;}void RunConsoleCmd(const char*raw){if(!raw||!*raw)return;char*buf=(char*)calloc(1,128);strncpy(buf,raw,127);char*cmd=buf;while(*cmd==' ')cmd++;if(!_strnicmp(cmd,"snow ",5)){g_Snow=(atoi(cmd+5)!=0);g_SnowInit=false;SetWindowTextA(g_LblCmd,g_Snow?"OK: snow ON":"OK: snow OFF");free(buf);return;}if(!_strnicmp(cmd,"wind ",5)){g_Wind=(float)atof(cmd+5);SetWindowTextA(g_LblCmd,"OK: wind set");free(buf);return;}if(!_strnicmp(cmd,"tod ",4)){int t=atoi(cmd+4);if(t>=0&&t<=3){g_LockTod=t;ApplyTod();SetWindowTextA(g_LblCmd,"OK: tod switched");}else SetWindowTextA(g_LblCmd,"ERR: tod 0..3");free(buf);return;}if(!_strnicmp(cmd,"force_mission ",14)){const char*mn=cmd+14;while(*mn==' ')mn++;if(CanRead(0x00968518,4)){uintptr_t mm=*(uintptr_t*)0x00968518;if(CanRead(mm,0x20)){fnForceMsn(mm,0,mn,0,0);SetWindowTextA(g_LblCmd,"OK: force_mission");}}free(buf);return;}const char*arg=cmd;if(!_strnicmp(cmd,"sc ",3)){arg=cmd+3;while(*arg==' ')arg++;}uint32_t h=0;if(!_strnicmp(arg,"0x",2))h=(uint32_t)strtoul(arg+2,0,16);else fnSetHash(&h,arg);uintptr_t th=ExecScSmart(h);char*out=(char*)calloc(1,128);sprintf(out,th?"OK: %s -> 0x%X":"MISS: %s (0x%X)",arg,th?(uint32_t)th:h);SetWindowTextA(g_LblCmd,out);free(out);free(buf);}typedef void(__cdecl*NglAddQuad_t)(void*);
void AddRoundFlake(void* q,float sx,float sy,float rx,float ry,uint32_t cCore,uint32_t cHalo){void* wt=CanRead(0x00973840,4)?*(void**)0x00973840:0;memset(q,0,100);float* f=(float*)q;uint32_t* u=(uint32_t*)q;*(float*)((uintptr_t)q+0x50)=0.05f;*(void**)((uintptr_t)q+0x54)=wt;*(uint32_t*)((uintptr_t)q+0x58)=2;*(f+0)=sx-rx;*(f+1)=sy-ry*0.72f;*(f+2)=0.f;*(f+3)=0.f;*(u+4)=cHalo;*(f+5)=sx+rx;*(f+6)=sy-ry*0.72f;*(f+7)=1.f;*(f+8)=0.f;*(u+9)=cHalo;*(f+10)=sx-rx;*(f+11)=sy+ry*0.72f;*(f+12)=0.f;*(f+13)=1.f;*(u+14)=cHalo;*(f+15)=sx+rx;*(f+16)=sy+ry*0.72f;*(f+17)=1.f;*(f+18)=1.f;*(u+19)=cHalo;((NglAddQuad_t)0x0077AFE0)(q);*(f+0)=sx-rx*0.72f;*(f+1)=sy-ry;*(u+4)=cHalo;*(f+5)=sx+rx*0.72f;*(f+6)=sy-ry;*(u+9)=cHalo;*(f+10)=sx-rx*0.72f;*(f+11)=sy+ry;*(u+14)=cHalo;*(f+15)=sx+rx*0.72f;*(f+16)=sy+ry;*(u+19)=cHalo;((NglAddQuad_t)0x0077AFE0)(q);*(f+0)=sx-rx*0.52f;*(f+1)=sy-ry*0.52f;*(u+4)=cCore;*(f+5)=sx+rx*0.52f;*(f+6)=sy-ry*0.52f;*(u+9)=cCore;*(f+10)=sx-rx*0.52f;*(f+11)=sy+ry*0.52f;*(u+14)=cCore;*(f+15)=sx+rx*0.52f;*(f+16)=sy+ry*0.52f;*(u+19)=cCore;((NglAddQuad_t)0x0077AFE0)(q);}
void RenderSnowInScene(){if(!g_Snow)return;int W=1024,H=768;if(CanRead(0x00971F94,4)){uintptr_t dev=*(uintptr_t*)0x00971F94;if(CanRead(dev,8)){uintptr_t vt=*(uintptr_t*)dev;if(CanRead(vt,0xC4)){uint32_t* vp=(uint32_t*)calloc(6,4);((int(__stdcall*)(uintptr_t,uint32_t*))(*(uintptr_t*)(vt+0xC0)))(dev,vp);if(*(vp+2)>=320&&*(vp+3)>=240){W=(int)*(vp+2);H=(int)*(vp+3);}free(vp);}}}float cx=0,cy=20,cz=0,rx=1,ry=0,rz=0,ux=0,uy=1,uz=0,fx=0,fy=0,fz=1;float hx=0,hy=-9999.f,hz=0,hvx=0,hvy=0,hvz=0;bool hasHero=false;uintptr_t hero=GetHero();if(CanRead(hero,0x74)){uintptr_t hpo=*(uintptr_t*)(hero+0x14);if(CanRead(hpo,0x40)){hx=*(float*)(hpo+0x30);hy=*(float*)(hpo+0x34)+0.95f;hz=*(float*)(hpo+0x38);hasHero=true;}uintptr_t phys=*(uintptr_t*)(hero+0x6C);if(CanRead(phys,0x30)){hvx=*(float*)(phys+0x20);hvy=*(float*)(phys+0x24);hvz=*(float*)(phys+0x28);}}if(CanRead(0x009682E0,4)){uintptr_t g=*(uintptr_t*)0x009682E0;if(CanRead(g+0x60,4)){uintptr_t cam=*(uintptr_t*)(g+0x5C);if(CanRead(cam,0x18)){uintptr_t po=*(uintptr_t*)(cam+0x14);if(CanRead(po,0x40)){rx=*(float*)(po+0);ry=*(float*)(po+4);rz=*(float*)(po+8);ux=*(float*)(po+16);uy=*(float*)(po+20);uz=*(float*)(po+24);fx=*(float*)(po+32);fy=*(float*)(po+36);fz=*(float*)(po+40);cx=*(float*)(po+48);cy=*(float*)(po+52);cz=*(float*)(po+56);}}}}if(!g_SnowPts){g_SnowPts=(Snow3D*)calloc(1600,sizeof(Snow3D));g_SnowInit=false;}if(!g_SnowInit){for(int i=0;i<1600;++i){Snow3D* d=g_SnowPts+i;d->x=cx+((rand()%4800)-2400)*0.01f;d->y=cy+((rand()%3200)-1600)*0.01f;d->z=cz+((rand()%4800)-2400)*0.01f;d->vx=((rand()%100)-50)*0.002f;d->vy=0.45f+(rand()%100)*0.009f;d->vz=((rand()%100)-50)*0.002f;d->sz=0.85f+(rand()%100)*0.022f;d->kind=(i%3);}g_SnowInit=true;}void* q=malloc(112);float t=GetTickCount()*0.003f,gust=g_Wind*(0.75f+0.35f*sinf(t*0.8f)),fov=(float)W*0.85f;float hSpd=sqrtf(hvx*hvx+hvy*hvy+hvz*hvz);for(int i=0;i<1600;++i){Snow3D* d=g_SnowPts+i;d->y-=0.085f*d->vy;d->x+=sinf(t+i*0.37f)*0.03f+0.15f*gust+d->vx;d->z+=cosf(t+i*0.29f)*0.03f+0.05f*gust+d->vz;if(hasHero){float rxp=d->x-hx,ryp=d->y-hy,rzp=d->z-hz;float dist2=rxp*rxp+ryp*ryp+rzp*rzp;if(dist2<2.1f&&dist2>0.001f){float dist=sqrtf(dist2),push=(1.45f-dist)*0.85f;d->x+=(rxp/dist)*push+hvx*0.025f;d->y+=(ryp/dist)*push+0.05f;d->z+=(rzp/dist)*push+hvz*0.025f;}else if(dist2<14.0f&&hSpd>4.0f){float swirl=(14.0f-dist2)*0.004f;d->x+=(-rzp*0.4f-hvx*0.04f)*swirl;d->y+=(0.6f-hvy*0.02f)*swirl;d->z+=(rxp*0.4f-hvz*0.04f)*swirl;}}if(d->x-cx>24.f)d->x-=48.f;if(d->x-cx<-24.f)d->x+=48.f;if(d->y-cy>16.f)d->y-=32.f;if(d->y-cy<-16.f)d->y+=32.f;if(d->z-cz>24.f)d->z-=48.f;if(d->z-cz<-24.f)d->z+=48.f;float dx=d->x-cx,dy=d->y-cy,dz=d->z-cz;float vz=dx*fx+dy*fy+dz*fz;if(vz<1.2f||vz>42.f)continue;float vx=dx*rx+dy*ry+dz*rz,vy=dx*ux+dy*uy+dz*uz;float sx=W*0.5f+(vx/vz)*fov,sy=H*0.5f-(vy/vz)*fov;if(sx<2||sx>=W-4||sy<2||sy>=H-4)continue;float rad=(15.f/vz)*d->sz;if(rad<1.3f)rad=1.3f;if(rad>5.5f)rad=5.5f;float strk=(hSpd>8.0f&&vz<14.f)?(rad*(1.0f+hSpd*0.028f)):rad;if(d->kind==0)AddRoundFlake(q,sx,sy,rad*0.65f,rad*0.65f,0xB8E6F8FFu,0x48B8DCFFu);else if(d->kind==1)AddRoundFlake(q,sx,sy,rad,strk,0xE8F6FFFFu,0x64C6E4FFu);else AddRoundFlake(q,sx,sy,rad*1.2f,strk*1.2f,0xF8FFFFFFu,0x78D0EEFFu);}free(q);}
typedef bool(__cdecl*FindIsect_t)(const float*,const float*,void*,void*,float*,float*,void**,void**,void**,bool);
static FindIsect_t fnFindIsect=(FindIsect_t)0x005C4DD0;
struct Vec4G{float x,y,z,w;};
typedef Vec4G*(__cdecl*NglProj_t)(Vec4G*,Vec4G);
static NglProj_t fnNglProj=(NglProj_t)0x0076BAA0;
struct WebStrand{float x1,y1,z1,x2,y2,z2;bool active;};
static WebStrand* g_Webs=0;static int g_WebCount=0,g_WebStage=0;static float g_AncX=0,g_AncY=0,g_AncZ=0;static bool g_PrevLmb=false;
bool Project3D(float x,float y,float z,float& sx,float& sy,float& sz){
  Vec4G inP={x,y,z,1.f},outP={0,0,0,0};fnNglProj(&outP,inP);
  if(outP.z<=0.0005f||outP.z>=0.9999f)return false;
  sx=outP.x;sy=outP.y;sz=outP.z;return true;
}
void DrawWeb3DSeg(void* q,float x1,float y1,float z1,float x2,float y2,float z2,float radWorld){
  float sx1,sy1,sz1,sx2,sy2,sz2;
  if(!Project3D(x1,y1,z1,sx1,sy1,sz1)||!Project3D(x2,y2,z2,sx2,sy2,sz2))return;
  float vx=sx2-sx1,vy=sy2-sy1,len=sqrtf(vx*vx+vy*vy);if(len<0.5f)return;
  float sx1b,sy1b,sz1b;float r1=2.2f,r2=2.2f;
  if(Project3D(x1,y1+radWorld,z1,sx1b,sy1b,sz1b)){float d=fabsf(sy1b-sy1);if(d>0.8f&&d<14.f)r1=d;}
  if(Project3D(x2,y2+radWorld,z2,sx1b,sy1b,sz1b)){float d=fabsf(sy1b-sy2);if(d>0.8f&&d<14.f)r2=d;}
  float nx1=(-vy/len)*r1,ny1=(vx/len)*r1,nx2=(-vy/len)*r2,ny2=(vx/len)*r2;
  float zMid=(sz1+sz2)*0.5f;
  void* wt=CanRead(0x00973840,4)?*(void**)0x00973840:0;
  memset(q,0,100);float* f=(float*)q;uint32_t* u=(uint32_t*)q;
  *(float*)((uintptr_t)q+0x50)=zMid;*(void**)((uintptr_t)q+0x54)=wt;*(uint32_t*)((uintptr_t)q+0x58)=2;
  *(f+0)=sx1-nx1;*(f+1)=sy1-ny1;*(f+2)=0.f;*(f+3)=0.f;*(u+4)=0xF0E8F0FFu;
  *(f+5)=sx1+nx1;*(f+6)=sy1+ny1;*(f+7)=1.f;*(f+8)=0.f;*(u+9)=0xFFFFFFFFu;
  *(f+10)=sx2-nx2;*(f+11)=sy2-ny2;*(f+12)=0.f;*(f+13)=1.f;*(u+14)=0xF0E8F0FFu;
  *(f+15)=sx2+nx2;*(f+16)=sy2+ny2;*(f+17)=1.f;*(f+18)=1.f;*(u+19)=0xFFFFFFFFu;
  ((NglAddQuad_t)0x0077AFE0)(q);
}
void DrawNativeWebRope(void* q,float x1,float y1,float z1,float x2,float y2,float z2,float sag){
  float px=x1,py=y1,pz=z1;
  for(int i=1;i<=12;++i){
    float t=(float)i/12.f;
    float s=sag*(1.f-(2.f*t-1.f)*(2.f*t-1.f));
    float nx=x1+(x2-x1)*t,ny=y1+(y2-y1)*t-s,nz=z1+(z2-z1)*t;
    DrawWeb3DSeg(q,px,py,pz,nx,ny,nz,0.055f);
    px=nx;py=ny;pz=nz;
  }
}
void DrawCrosshair(void* q,float mx,float my,uint32_t col){
  void* wt=CanRead(0x00973840,4)?*(void**)0x00973840:0;
  for(int pass=0;pass<2;++pass){
    memset(q,0,100);float* f=(float*)q;uint32_t* u=(uint32_t*)q;
    *(float*)((uintptr_t)q+0x50)=0.0001f;*(void**)((uintptr_t)q+0x54)=wt;*(uint32_t*)((uintptr_t)q+0x58)=2;
    float x0=(pass==0)?(mx-16.f):(mx-1.5f),y0=(pass==0)?(my-1.5f):(my-16.f);
    float x1=(pass==0)?(mx+16.f):(mx+1.5f),y1=(pass==0)?(my+1.5f):(my+16.f);
    *(f+0)=x0;*(f+1)=y0;*(u+4)=col;*(f+5)=x1;*(f+6)=y0;*(u+9)=col;
    *(f+10)=x0;*(f+11)=y1;*(u+14)=col;*(f+15)=x1;*(f+16)=y1;*(u+19)=col;
    ((NglAddQuad_t)0x0077AFE0)(q);
  }
  AddRoundFlake(q,mx,my,4.0f,4.0f,col,0x90FFFFFFu);
}
void UpdateAndRenderWebs(){
  if(!g_Webs)g_Webs=(WebStrand*)calloc(64,sizeof(WebStrand));
  if(!g_WebMode&&g_WebCount==0&&g_WebStage==0)return;
  int W=1024,H=768;if(CanRead(0x00971F94,4)){uintptr_t dev=*(uintptr_t*)0x00971F94;if(CanRead(dev,8)){uintptr_t vt=*(uintptr_t*)dev;if(CanRead(vt,0xC4)){uint32_t* vp=(uint32_t*)calloc(6,4);((int(__stdcall*)(uintptr_t,uint32_t*))(*(uintptr_t*)(vt+0xC0)))(dev,vp);if(*(vp+2)>=320&&*(vp+3)>=240){W=(int)*(vp+2);H=(int)*(vp+3);}free(vp);}}}
  float cx=0,cy=20,cz=0,fx=0,fy=0,fz=1;
  if(CanRead(0x009682E0,4)){uintptr_t g=*(uintptr_t*)0x009682E0;if(CanRead(g+0x60,4)){uintptr_t cam=*(uintptr_t*)(g+0x5C);if(CanRead(cam,0x18)){uintptr_t po=*(uintptr_t*)(cam+0x14);if(CanRead(po,0x40)){fx=*(float*)(po+32);fy=*(float*)(po+36);fz=*(float*)(po+40);cx=*(float*)(po+48);cy=*(float*)(po+52);cz=*(float*)(po+56);}}}}
  float hx=0,hy=0,hz=0;bool hasH=false;uintptr_t hero=GetHero();uintptr_t hpo=0;
  if(CanRead(hero,0x74)){hpo=*(uintptr_t*)(hero+0x14);if(CanWrite(hpo,0x40)){hx=*(float*)(hpo+0x30);hy=*(float*)(hpo+0x34);hz=*(float*)(hpo+0x38);hasH=true;}}
  void* q=malloc(112);
  if(g_WebMode&&!g_Menu){
    DrawCrosshair(q,W*0.5f,H*0.5f,(g_WebStage==0)?0xFFFFFFFFu:0xFF40FF80u);
    bool trig=((GetAsyncKeyState(VK_LBUTTON)&0x8000)!=0)||((GetAsyncKeyState(VK_MBUTTON)&0x8000)!=0)||((GetAsyncKeyState(0x54)&0x8000)!=0);
    if(trig&&!g_PrevLmb&&CanRead(0x00960054,4)&&CanRead(0x00960064,4)){
      void* ef=*(void**)0x00960054;void* of=*(void**)0x00960064;
      if(ef&&of){
        float* p1=(float*)malloc(12);float* p2=(float*)malloc(12);float* hp=(float*)malloc(12);float* hn=(float*)malloc(12);
        *p1=cx+fx*1.5f;*(p1+1)=cy+fy*1.5f;*(p1+2)=cz+fz*1.5f;
        *p2=cx+fx*240.f;*(p2+1)=cy+fy*240.f;*(p2+2)=cz+fz*240.f;
        if(fnFindIsect(p1,p2,ef,of,hp,hn,0,0,0,false)){
          if(g_WebStage==0){g_AncX=*hp;g_AncY=*(hp+1);g_AncZ=*(hp+2);g_WebStage=1;SetWindowTextA(g_LblCmd,"Anchor 1 attached! Aim 2nd wall...");}
          else{WebStrand* s=g_Webs+(g_WebCount%64);s->x1=g_AncX;s->y1=g_AncY;s->z1=g_AncZ;s->x2=*hp;s->y2=*(hp+1);s->z2=*(hp+2);s->active=true;g_WebCount++;g_WebStage=0;SetWindowTextA(g_LblCmd,"3D Web attached! Walk on it or Space to jump.");}
        }
        free(p1);free(p2);free(hp);free(hn);
      }
    }
    g_PrevLmb=trig;
  }
  if(g_WebStage==1&&hasH)DrawNativeWebRope(q,hx,hy+1.1f,hz,g_AncX,g_AncY,g_AncZ,0.25f);
  int lim=(g_WebCount<64)?g_WebCount:64;
  for(int i=0;i<lim;++i){
    WebStrand* s=g_Webs+i;if(!s->active)continue;
    DrawNativeWebRope(q,s->x1,s->y1,s->z1,s->x2,s->y2,s->z2,0.55f);
    if(hasH){
      float abx=s->x2-s->x1,aby=s->y2-s->y1,abz=s->z2-s->z1,ab2=abx*abx+aby*aby+abz*abz;
      if(ab2>0.1f){
        float t=((hx-s->x1)*abx+(hy-s->y1)*aby+(hz-s->z1)*abz)/ab2;
        if(t>=0.f&&t<=1.f){
          float sagOff=0.55f*(1.f-(2.f*t-1.f)*(2.f*t-1.f));
          float px=s->x1+abx*t,py=s->y1+aby*t-sagOff,pz=s->z1+abz*t;
          float dx=hx-px,dz=hz-pz,dy=hy-py;
          if((dx*dx+dz*dz)<1.4f&&dy>=-1.3f&&dy<=1.2f){
            uintptr_t phys=*(uintptr_t*)(hero+0x6C);
            if(CanWrite(phys,0x30)){
              if((GetAsyncKeyState(VK_SPACE)&0x8000)!=0){
                *(float*)(phys+0x24)=16.5f;
              }else{
                *(float*)(hpo+0x34)=py+0.04f;
                if(*(float*)(phys+0x24)<0.f)*(float*)(phys+0x24)=0.f;
                if((GetAsyncKeyState(0x46)&0x8000)!=0){*(float*)(phys+0x20)*=0.45f;*(float*)(phys+0x28)*=0.45f;}
              }
            }
          }
        }
      }
    }
  }
  free(q);
}
void __stdcall OnAepsPostRender(){__try{RenderSnowInScene();UpdateAndRenderWebs();}__except(1){}}__declspec(naked) void hkAepsDirect(){__asm{pushad}__asm{call OnAepsPostRender}__asm{popad}__asm{jmp dword ptr [g_TrampAeps]}}void EnsureAepsHook(){if(g_AepsHooked)return;DWORD op;g_TrampAeps=(uint8_t*)VirtualAlloc(0,32,MEM_COMMIT|MEM_RESERVE,PAGE_EXECUTE_READWRITE);if(g_TrampAeps&&VirtualProtect((void*)0x004EA9F0,16,PAGE_EXECUTE_READWRITE,&op)){memcpy(g_TrampAeps,(void*)0x004EA9F0,9);*(g_TrampAeps+9)=0xE9;*(int32_t*)(g_TrampAeps+10)=(int32_t)(0x004EA9F9-(uintptr_t)(g_TrampAeps+14));*(uint8_t*)0x004EA9F0=0xE9;*(int32_t*)0x004EA9F1=(int32_t)((uintptr_t)hkAepsDirect-0x004EA9F5);*(uint8_t*)0x004EA9F5=0x90;*(uint8_t*)0x004EA9F6=0x90;*(uint8_t*)0x004EA9F7=0x90;*(uint8_t*)0x004EA9F8=0x90;VirtualProtect((void*)0x004EA9F0,16,op,&op);g_AepsHooked=true;}}
void UpdateWorld(){ApplyTod();EnsureAepsHook();ApplyTod();uintptr_t hero=GetHero();if(g_CombatActive&&CanRead(hero,0x90)){static std::unordered_map<uintptr_t,float> s_hp;static int s_tk=0;static DWORD s_lastMs=0;if(hero!=g_PrevHeroPtr){g_PrevHeroPtr=hero;s_hp.clear();}DWORD nowMs=GetTickCount();if(nowMs-s_lastMs>=45){s_lastMs=nowMs;if((++s_tk%40)==1||s_hp.empty()){s_hp.clear();MEMORY_BASIC_INFORMATION m;for(uintptr_t a=0x00A00000;a<0x7FEE0000;a=(uintptr_t)m.BaseAddress+m.RegionSize){if(!VirtualQuery((void*)a,&m,sizeof(m)))break;if(m.State==MEM_COMMIT&&m.Type==MEM_PRIVATE&&m.Protect==PAGE_READWRITE){uintptr_t b=(uintptr_t)m.BaseAddress,e=b+m.RegionSize-16;for(uintptr_t p=b;p<e;p+=4){float cur=*(float*)p,mn=*(float*)(p+4),mxv=*(float*)(p+8);if(mn==0.f&&cur>=25.f&&cur<=mxv&&(mxv==100.f||mxv==200.f))s_hp[p]=cur;}}}}if(g_EnemyDmg>1.01f){for(auto it=s_hp.begin();it!=s_hp.end();){if(IsBadWritePtr((void*)it->first,4)){it=s_hp.erase(it);continue;}float nh=*(float*)it->first,oh=it->second;if(oh-nh>=2.0f&&nh>=-50.f&&oh-nh<90.f){float adj=fmaxf(0.f,oh-(oh-nh)*g_EnemyDmg);*(float*)it->first=adj;it->second=adj;}else if(nh>oh&&nh<=200.f)it->second=nh;++it;}}}uintptr_t phys=*(uintptr_t*)(hero+0x6C);if(g_SpideySpeed>1.01f&&CanRead(phys,0x180)){uint32_t pf=*(uint32_t*)(phys+0x0C);if(pf&0x80000){uintptr_t bp=*(uintptr_t*)(phys+0x178);if(CanRead(bp,0x10)){uintptr_t* rbs=*(uintptr_t**)(bp+0x08);if(CanRead((uintptr_t)rbs,40)){for(int i=0;i<10;++i){uintptr_t rb=*(rbs+i);if(CanWrite(rb,0xE0)){float vx=*(float*)(rb+0xD0),vz=*(float*)(rb+0xD8);float v2=vx*vx+vz*vz;if(v2>2.f&&v2<2500.f){float b=1.f+(g_SpideySpeed-1.f)*0.035f;*(float*)(rb+0xD0)=vx*b;*(float*)(rb+0xD8)=vz*b;}}}}}}}}if(!CanRead(g_StormActor,0x80)||*(uint32_t*)(g_StormActor+0x10)!=0x96478E0A){g_StormActor=FindStormByHash();g_HasStormPrev=false;}if(CanRead(g_StormActor,0x80)){uintptr_t po=*(uintptr_t*)(g_StormActor+0x14);if(CanRead(po,0x40)){float x=*(float*)(po+0x30),y=*(float*)(po+0x34),z=*(float*)(po+0x38);if(g_HasStormPrev){float dx=x-g_PrevStormX,dy=y-g_PrevStormY,dz=z-g_PrevStormZ;float step=sqrtf(dx*dx+dy*dy+dz*dz);g_StormRealSpd=step*60.f;if(g_TorchBoost&&g_TorchSpeed>1.01f&&step>0.02f&&step<2.5f){float m=(g_TorchSpeed-1.f)*0.25f;float* pos=(float*)malloc(12);*pos=x+dx*m;*(pos+1)=y+dy*m;*(pos+2)=z+dz*m;fnTeleport(g_StormActor,pos);g_StormVecSpd=step*(1.f+m)*60.f;free(pos);}else g_StormVecSpd=g_StormRealSpd;}g_PrevStormX=x;g_PrevStormY=y;g_PrevStormZ=z;g_HasStormPrev=true;}}else{g_HasStormPrev=false;g_StormRealSpd=0;g_StormVecSpd=0;}}
void __stdcall RunTick(){__try{UpdateCam();UpdateWorld();}__except(1){}}
__declspec(naked) void hkHandleStates(){__asm{pushad}__asm{call RunTick}__asm{popad}__asm{jmp dword ptr [g_TrampTick]}}
void __fastcall hkAiFrameAdvance(uintptr_t aiCore,void*,float dt){__try{if(g_CombatActive&&g_Aggro>1.01f&&CanRead(aiCore+0x64,4)){uintptr_t ow=*(uintptr_t*)(aiCore+0x64);if(ow!=0&&ow!=GetHero())dt*=g_Aggro;}}__except(1){}((void(__thiscall*)(uintptr_t,float))0x006B48A0)(aiCore,dt);}void InstallHooks(){if(g_HooksInstalled)return;DWORD op;if(VirtualProtect((void*)0x006B4B1A,8,PAGE_EXECUTE_READWRITE,&op)){*(int32_t*)0x006B4B1B=(int32_t)((uintptr_t)hkAiFrameAdvance-0x006B4B1F);VirtualProtect((void*)0x006B4B1A,8,op,&op);}if(VirtualProtect((void*)0x006B4C7A,8,PAGE_EXECUTE_READWRITE,&op)){*(int32_t*)0x006B4C7B=(int32_t)((uintptr_t)hkAiFrameAdvance-0x006B4C7F);VirtualProtect((void*)0x006B4C7A,8,op,&op);}if(VirtualProtect((void*)0x006B4B1A,8,PAGE_EXECUTE_READWRITE,&op)){*(int32_t*)0x006B4B1B=(int32_t)((uintptr_t)hkAiFrameAdvance-0x006B4B1F);VirtualProtect((void*)0x006B4B1A,8,op,&op);}if(VirtualProtect((void*)0x006B4C7A,8,PAGE_EXECUTE_READWRITE,&op)){*(int32_t*)0x006B4C7B=(int32_t)((uintptr_t)hkAiFrameAdvance-0x006B4C7F);VirtualProtect((void*)0x006B4C7A,8,op,&op);}g_TrampTick=(uint8_t*)VirtualAlloc(0,32,MEM_COMMIT|MEM_RESERVE,PAGE_EXECUTE_READWRITE);if(g_TrampTick&&VirtualProtect((void*)0x0055D510,8,PAGE_EXECUTE_READWRITE,&op)){memcpy(g_TrampTick,(void*)0x0055D510,6);*(g_TrampTick+6)=0xE9;*(int32_t*)(g_TrampTick+7)=(int32_t)(0x0055D516-(uintptr_t)(g_TrampTick+11));*(uint8_t*)0x0055D510=0xE9;*(int32_t*)0x0055D511=(int32_t)((uintptr_t)hkHandleStates-0x0055D515);*(uint8_t*)0x0055D515=0x90;VirtualProtect((void*)0x0055D510,8,op,&op);}g_HooksInstalled=true;}
void UpdateLabels(){char* b=(char*)malloc(96);sprintf(b,"Spider-Man Speed: %.2fx",g_SpideySpeed);SetWindowTextA(g_Lbl0,b);sprintf(b,"Johnny Storm Speed: %.2fx",g_TorchSpeed);SetWindowTextA(g_Lbl1,b);sprintf(b,"Enemy & Boss Damage: %.2fx",g_EnemyDmg);SetWindowTextA(g_Lbl2,b);sprintf(b,"Enemy & Boss Aggression: %.2fx",g_Aggro);SetWindowTextA(g_Lbl3,b);if(CanRead(g_StormActor,0x18))sprintf(b,"Storm: %.1f m/s (set %.1f)",g_StormRealSpd,g_StormVecSpd);else sprintf(b,"Storm: searching 0x96478E0A...");SetWindowTextA(g_LblTarget,b);free(b);}
LRESULT CALLBACK PanelProc(HWND h,UINT m,WPARAM wp,LPARAM lp){if(m==WM_HSCROLL){g_Wind=SendMessageA(g_TrkWind,TBM_GETPOS,0,0)/100.f;char* wb=(char*)malloc(48);sprintf(wb,"Snow Wind Power: %.2fx",g_Wind);SetWindowTextA(g_LblWind,wb);free(wb);g_SpideySpeed=SendMessageA(g_Trk0,TBM_GETPOS,0,0)/100.f;g_TorchSpeed=SendMessageA(g_Trk1,TBM_GETPOS,0,0)/100.f;g_EnemyDmg=SendMessageA(g_Trk2,TBM_GETPOS,0,0)/100.f;g_Aggro=SendMessageA(g_Trk3,TBM_GETPOS,0,0)/100.f;g_BrEdit=CreateSolidBrush(RGB(28,36,62));{typedef HRESULT(WINAPI*SWT_t)(HWND,LPCWSTR,LPCWSTR);HMODULE ux=GetModuleHandleA("uxtheme.dll");if(ux){SWT_t swt=(SWT_t)GetProcAddress(ux,"SetWindowTheme");if(swt){swt(g_ChkCombat,L"",L"");swt(g_ChkTorch,L"",L"");swt(g_ChkCam,L"",L"");swt(g_ChkSnow,L"",L"");}}}UpdateLabels();}if(m==WM_COMMAND){int id=LOWORD(wp);if(id==101){g_TorchBoost=(SendMessageA(g_ChkTorch,BM_GETCHECK,0,0)==BST_CHECKED);g_StormActor=0;InstallHooks();g_BrEdit=CreateSolidBrush(RGB(28,36,62));{typedef HRESULT(WINAPI*SWT_t)(HWND,LPCWSTR,LPCWSTR);HMODULE ux=GetModuleHandleA("uxtheme.dll");if(ux){SWT_t swt=(SWT_t)GetProcAddress(ux,"SetWindowTheme");if(swt){swt(g_ChkCombat,L"",L"");swt(g_ChkTorch,L"",L"");swt(g_ChkCam,L"",L"");swt(g_ChkSnow,L"",L"");}}}UpdateLabels();}if(id==102){g_FreeCam=(SendMessageA(g_ChkCam,BM_GETCHECK,0,0)==BST_CHECKED);InstallHooks();}if(id==104){g_CombatActive=(SendMessageA(g_ChkCombat,BM_GETCHECK,0,0)==BST_CHECKED);g_PrevHeroHp=-1.f;InstallHooks();}if(id==103){SaveIni();SetWindowTextA((HWND)lp,"Saved!");}if(id==107||id==108||id==109){g_LockTod=(id==107)?0:(id==108?1:-1);g_LastTodMs=0;if(g_LockTod>=0)InstallHooks();SetWindowTextA(g_BtnDay,g_LockTod==0?"Day [ON]":"Day");SetWindowTextA(g_BtnNight,g_LockTod==1?"Night [ON]":"Night");SetWindowTextA(g_BtnAuto,g_LockTod<0?"Auto [ON]":"Auto");}if(id==115){g_WebMode=(SendMessageA(g_ChkWeb,BM_GETCHECK,0,0)==BST_CHECKED);g_WebStage=0;if(g_WebMode){InstallHooks();SetWindowTextA(g_LblCmd,"Web Builder (LMB): ON");}}if(id==116){g_WebCount=0;g_WebStage=0;SetWindowTextA(g_LblCmd,"Webs Cleared!");}if(id==114){g_Snow=(SendMessageA(g_ChkSnow,BM_GETCHECK,0,0)==BST_CHECKED);g_SnowInit=false;if(g_Snow){InstallHooks();SetWindowTextA(g_LblCmd,"3D Snow (Physics): ON");}}if(id==112){char*cmd=(char*)calloc(1,128);GetWindowTextA(g_EdtCmd,cmd,127);RunConsoleCmd(cmd);free(cmd);}}if(m==WM_CLOSE){g_Menu=false;ShowWindow(h,SW_HIDE);return 0;}return DefWindowProcA(h,m,wp,lp);}
void InitPanel(){INITCOMMONCONTROLSEX ic={sizeof(ic),ICC_BAR_CLASSES};InitCommonControlsEx(&ic);WNDCLASSA wc={0,PanelProc,0,0,GetModuleHandleA(0),0,LoadCursorA(0,IDC_ARROW),(g_BrBg=CreateSolidBrush(RGB(18,22,38))),0,"USM_HC_PANEL"};RegisterClassA(&wc);g_Panel=CreateWindowExA(WS_EX_TOPMOST,"USM_HC_PANEL","USM Hardcore Mod (F1)",WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU,40,40,395,685,0,0,wc.hInstance,0);g_ChkCombat=CreateWindowA("BUTTON","Enable Combat & Speed Boost",WS_CHILD|WS_VISIBLE|BS_AUTOCHECKBOX,15,10,355,22,g_Panel,(HMENU)104,wc.hInstance,0);g_Lbl0=CreateWindowA("STATIC","",WS_CHILD|WS_VISIBLE,15,38,300,20,g_Panel,0,wc.hInstance,0);g_Trk0=CreateWindowA("msctls_trackbar32","",WS_CHILD|WS_VISIBLE|TBS_HORZ,15,58,300,28,g_Panel,0,wc.hInstance,0);SendMessageA(g_Trk0,TBM_SETRANGE,1,MAKELONG(100,500));SendMessageA(g_Trk0,TBM_SETPOS,1,135);g_Lbl1=CreateWindowA("STATIC","",WS_CHILD|WS_VISIBLE,15,92,300,20,g_Panel,0,wc.hInstance,0);g_Trk1=CreateWindowA("msctls_trackbar32","",WS_CHILD|WS_VISIBLE|TBS_HORZ,15,112,300,28,g_Panel,0,wc.hInstance,0);SendMessageA(g_Trk1,TBM_SETRANGE,1,MAKELONG(100,1000));SendMessageA(g_Trk1,TBM_SETPOS,1,165);g_ChkTorch=CreateWindowA("BUTTON","Torch Speed Boost (Race)",WS_CHILD|WS_VISIBLE|BS_AUTOCHECKBOX,15,144,310,22,g_Panel,(HMENU)101,wc.hInstance,0);g_LblTarget=CreateWindowA("STATIC","",WS_CHILD|WS_VISIBLE,15,168,320,20,g_Panel,0,wc.hInstance,0);g_Lbl2=CreateWindowA("STATIC","",WS_CHILD|WS_VISIBLE,15,194,300,20,g_Panel,0,wc.hInstance,0);g_Trk2=CreateWindowA("msctls_trackbar32","",WS_CHILD|WS_VISIBLE|TBS_HORZ,15,214,300,28,g_Panel,0,wc.hInstance,0);SendMessageA(g_Trk2,TBM_SETRANGE,1,MAKELONG(100,500));SendMessageA(g_Trk2,TBM_SETPOS,1,350);g_Lbl3=CreateWindowA("STATIC","",WS_CHILD|WS_VISIBLE,15,248,300,20,g_Panel,0,wc.hInstance,0);g_Trk3=CreateWindowA("msctls_trackbar32","",WS_CHILD|WS_VISIBLE|TBS_HORZ,15,268,300,28,g_Panel,0,wc.hInstance,0);SendMessageA(g_Trk3,TBM_SETRANGE,1,MAKELONG(100,1000));SendMessageA(g_Trk3,TBM_SETPOS,1,154);SendMessageA(g_ChkCombat,BM_SETCHECK,BST_CHECKED,0);InstallHooks();g_ChkCam=CreateWindowA("BUTTON","Free Cam (IJKL + UO + Num8246 + Shift)",WS_CHILD|WS_VISIBLE|BS_AUTOCHECKBOX,15,302,355,22,g_Panel,(HMENU)102,wc.hInstance,0);CreateWindowA("BUTTON","Save to INI",WS_CHILD|WS_VISIBLE,15,335,120,28,g_Panel,(HMENU)103,wc.hInstance,0);g_BtnDay=CreateWindowA("BUTTON","Day",WS_CHILD|WS_VISIBLE,15,374,95,28,g_Panel,(HMENU)107,wc.hInstance,0);g_BtnNight=CreateWindowA("BUTTON","Night",WS_CHILD|WS_VISIBLE,118,374,95,28,g_Panel,(HMENU)108,wc.hInstance,0);g_BtnAuto=CreateWindowA("BUTTON","Auto [ON]",WS_CHILD|WS_VISIBLE,221,374,149,28,g_Panel,(HMENU)109,wc.hInstance,0);g_ChkSnow=CreateWindowA("BUTTON","3D Snow (Physics)",WS_CHILD|WS_VISIBLE|BS_AUTOCHECKBOX,15,410,355,22,g_Panel,(HMENU)114,wc.hInstance,0);g_LblWind=CreateWindowA("STATIC","Snow Wind Power: 1.00x",WS_CHILD|WS_VISIBLE,15,438,355,18,g_Panel,0,wc.hInstance,0);g_TrkWind=CreateWindowA("msctls_trackbar32","",WS_CHILD|WS_VISIBLE|TBS_HORZ,15,456,355,26,g_Panel,0,wc.hInstance,0);SendMessageA(g_TrkWind,TBM_SETRANGE,1,MAKELONG(0,300));SendMessageA(g_TrkWind,TBM_SETPOS,1,100);CreateWindowA("STATIC","Dev Console (snow 1/0 | tod 0..3):",WS_CHILD|WS_VISIBLE,15,492,355,18,g_Panel,0,wc.hInstance,0);g_EdtCmd=CreateWindowA("EDIT","snow 1",WS_CHILD|WS_VISIBLE|WS_BORDER|ES_AUTOHSCROLL,15,514,270,24,g_Panel,(HMENU)111,wc.hInstance,0);g_BtnRun=CreateWindowA("BUTTON","Run",WS_CHILD|WS_VISIBLE,292,514,78,24,g_Panel,(HMENU)112,wc.hInstance,0);g_ChkWeb=CreateWindowA("BUTTON","Web Builder (LMB Aim & Attach)",WS_CHILD|WS_VISIBLE|BS_AUTOCHECKBOX,15,542,250,22,g_Panel,(HMENU)115,wc.hInstance,0);g_BtnClrWeb=CreateWindowA("BUTTON","Clear Webs",WS_CHILD|WS_VISIBLE,272,542,98,22,g_Panel,(HMENU)116,wc.hInstance,0);g_LblCmd=CreateWindowA("STATIC","Ready.",WS_CHILD|WS_VISIBLE,15,570,355,20,g_Panel,0,wc.hInstance,0);g_BrEdit=CreateSolidBrush(RGB(28,36,62));{typedef HRESULT(WINAPI*SWT_t)(HWND,LPCWSTR,LPCWSTR);HMODULE ux=GetModuleHandleA("uxtheme.dll");if(ux){SWT_t swt=(SWT_t)GetProcAddress(ux,"SetWindowTheme");if(swt){swt(g_ChkCombat,L"",L"");swt(g_ChkTorch,L"",L"");swt(g_ChkCam,L"",L"");swt(g_ChkSnow,L"",L"");}}}UpdateLabels();}
DWORD WINAPI Worker(LPVOID){InitPanel();bool wasKey=false;MSG msg;for(;;){while(PeekMessageA(&msg,0,0,0,PM_REMOVE)){TranslateMessage(&msg);DispatchMessageA(&msg);}Sleep(40);if(g_Menu&&g_TorchBoost)UpdateLabels();bool key=(GetAsyncKeyState(VK_F1)&0x8000)||(GetAsyncKeyState(VK_INSERT)&0x8000);if(key&&!wasKey){g_Menu=!g_Menu;ShowWindow(g_Panel,g_Menu?SW_SHOW:SW_HIDE);if(g_Menu)SetForegroundWindow(g_Panel);}wasKey=key;}}
BOOL WINAPI DllMain(HINSTANCE h,DWORD r,LPVOID){if(r==DLL_PROCESS_ATTACH){DisableThreadLibraryCalls(h);CreateThread(0,1048576,Worker,0,0,0);}return 1;}







