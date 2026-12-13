/* PoE2 AutoPotion 0.37-gui-preview. Native Windows x64; screen color detection only. */
typedef unsigned char BYTE; typedef void *HMODULE; typedef unsigned long DWORD; typedef unsigned long long U64; typedef unsigned short WORD; typedef int BOOL; typedef void *HANDLE; typedef void *HWND; typedef void *HDC; typedef unsigned int UINT; typedef long LONG; typedef unsigned short WCHAR;
#define IMP __declspec(dllimport)
#define NULL ((void*)0)
#define STD_OUTPUT_HANDLE ((DWORD)-11)
#define GRID 512
#define N (GRID*GRID)
typedef struct { LONG x,y; } POINT;
typedef struct { LONG left,top,right,bottom; } RECT;
typedef struct { WORD wVk,wScan; DWORD dwFlags,time; U64 extra; } KEYBD;
typedef struct { DWORD type,padding; union { KEYBD ki; U64 alignment[4]; } u; } INPUT;
typedef struct { DWORD size; LONG width,height; WORD planes,bits; DWORD compression,imageSize; LONG xppm,yppm; DWORD used,important; } BIH;
typedef struct { BIH h; DWORD colors[1]; } BI;
IMP void ExitProcess(UINT); IMP HANDLE GetStdHandle(DWORD); IMP BOOL WriteConsoleA(HANDLE,const char*,DWORD,DWORD*,void*); IMP void Sleep(DWORD); IMP U64 GetTickCount64(void);
IMP short GetAsyncKeyState(int); IMP HWND GetForegroundWindow(void); IMP int GetWindowTextW(HWND,WCHAR*,int); IMP BOOL GetClientRect(HWND,RECT*); IMP BOOL ClientToScreen(HWND,POINT*); IMP HDC GetDC(HWND); IMP int ReleaseDC(HWND,HDC); IMP UINT SendInput(UINT,INPUT*,int); IMP BOOL SetProcessDPIAware(void);
IMP HDC CreateCompatibleDC(HDC); IMP HANDLE CreateDIBSection(HDC,const BI*,UINT,void**,HANDLE,DWORD); IMP HANDLE SelectObject(HDC,HANDLE); IMP BOOL DeleteObject(HANDLE); IMP BOOL DeleteDC(HDC); IMP BOOL BitBlt(HDC,int,int,int,int,HDC,int,int,DWORD); IMP BOOL GdiFlush(void);
typedef struct { int x0,y0,x1,y1; } Bounds;
typedef struct { Bounds b; int kind,ready,armed,good,low; U64 last; WORD scan; const char *name; } Orb;
static Orb life={.kind=0,.scan=2,.armed=1,.name="Life"},mana={.kind=1,.scan=3,.armed=1,.name="Mana"};
static HANDLE out,bmp,oldBmp; static HWND game; static HDC mem; static DWORD *pixels; static RECT area; static POINT origin;
static int thresholds[2]={60,33}; static int cooldowns[2]={0,1500};
static unsigned calibrationUses; static U64 calibrationLast;
static int calX[2][2],calY[2][2];
static int calTrial,calMode,calScale,calFrames,calTrialX[2],calTrialY[2];
static void clearCalibration(void){calTrial=0;for(int m=0;m<2;m++)for(int k=0;k<2;k++)calX[m][k]=calY[m][k]=0;}

static int sw,sh,offsetY,prior[2]; static int mode, candidate, consecutive, hudScale=100; static U64 bridgeAttempt;
static char logs[32768];static int logLen,logDirty;static U64 boot,logTrimmed;
static void print(const char*s){while(*s){if(logLen>=32000){int cut=8000;while(cut<logLen&&logs[cut-1]!='\n')cut++;for(int i=cut;i<logLen;i++)logs[i-cut]=logs[i];logLen-=cut;logTrimmed+=(U64)cut;}logs[logLen++]=*s++;}logs[logLen]=0;logDirty=1;}
static void line(const char*s){print(s);print("\r\n");}
static void num(int n){char b[16];int p=15;b[p]=0;do{b[--p]=(char)('0'+n%10);n/=10;}while(n);print(b+p);}
static void stamp(void){print("[");num((int)((GetTickCount64()-boot)/1000));print("s] ");}
static void msg(Orb*o,const char*s){print(o->name);print(": ");line(s);}
static int gameWindow(HWND w){WCHAR t[256];const char*n="Path of Exile";int len=GetWindowTextW(w,t,256);for(int i=0;i<len;i++){int j=0;while(n[j]&&i+j<len&&t[i+j]==(WCHAR)n[j])j++;if(!n[j])return 1;}return 0;}
static int edge(int i,int key){int a=(GetAsyncKeyState(key)&0x8000)!=0;int r=a&&!prior[i];prior[i]=a;return r;}
static int geometry(HWND w,RECT*r,POINT*p){p->x=p->y=0;return GetClientRect(w,r)&&ClientToScreen(w,p);}
static int sameGeometry(void){RECT r;POINT p;if(!geometry(game,&r,&p))return 0;return p.x==origin.x&&p.y==origin.y&&r.right==area.right&&r.bottom==area.bottom;}
static void reset(Orb*o){o->low=o->good=0;}
static void clearSamples(void){life.good=life.low=mana.good=mana.low=0;}
static void invalidate(void){mode=candidate=consecutive=0;life.ready=mana.ready=0;reset(&life);reset(&mana);}
static void releaseCapture(void){if(mem&&oldBmp)SelectObject(mem,oldBmp);if(bmp)DeleteObject(bmp);if(mem)DeleteDC(mem);bmp=oldBmp=NULL;mem=NULL;pixels=NULL;}
static int setupCapture(void){releaseCapture();sw=area.right;offsetY=area.bottom*57/100;sh=area.bottom-offsetY;if(sw<640||area.bottom<400||sw>10000||sh>5000)return 0;HDC dc=GetDC(NULL);if(!dc)return 0;BI bi={0};bi.h.size=sizeof(BIH);bi.h.width=sw;bi.h.height=-sh;bi.h.planes=1;bi.h.bits=32;mem=CreateCompatibleDC(dc);if(mem)bmp=CreateDIBSection(dc,&bi,0,(void**)&pixels,NULL,0);ReleaseDC(NULL,dc);if(!mem||!bmp||!pixels){releaseCapture();return 0;}oldBmp=SelectObject(mem,bmp);if(!oldBmp||oldBmp==(HANDLE)-1){oldBmp=NULL;releaseCapture();return 0;}return 1;}
static int capture(void){if(!mem)return 0;HDC dc=GetDC(NULL);if(!dc)return 0;int ok=BitBlt(mem,0,0,sw,sh,dc,origin.x,origin.y+offsetY,0x00CC0020);GdiFlush();ReleaseDC(NULL,dc);return ok;}
/* Template-free HUD detection: horizontal metal skill-bar edges, elliptical orb geometry,
   chromatic liquid versus neutral interior. All coordinates scale with client height. */
static int ab(int v){return v<0?-v:v;}
static int scaled(int n,int scale){return n*area.bottom*scale/(1152*100);}
static int hudScores[2],orbScores[2],orbPct[2]={-1,-1},orbBand[2];static int frameOK[2];static int keyFault[2];
static int rgb(int x,int y,int *r,int *g,int *b){if(x<0||y<0||x>=sw||y>=sh)return 0;DWORD c=pixels[y*sw+x];*r=(c>>16)&255;*g=(c>>8)&255;*b=c&255;return 1;}
static int lum(int x,int y){int r,g,b;if(!rgb(x,y,&r,&g,&b))return -1;return (r+g+b)/3;}
/* Locate the clock plate by its long, nearly neutral metal lip and the dark
   recessed face immediately below. No reference image or clock digits needed. */
static int clockPlate(int sc,int *cx,int *top,int *quality){
 int left=scaled(535,sc),right=scaled(700,sc),minlen=scaled(48,sc),maxlen=scaled(120,sc);
 int dy=scaled(3,sc), gap=scaled(3,sc),best=0,bx=0,by=0;
 if(dy<2)dy=2;if(gap<1)gap=1;
 if(!pixels||left<0||right>=sw||minlen<15)return 0;
 for(int y=sh-scaled(56,sc);y<=sh-scaled(27,sc);y++){
  int start=-1,last=-1;
  for(int x=left;x<=right+gap+1;x++){
   int r,g,b,v,under,ok=0;
   if(x<=right&&rgb(x,y,&r,&g,&b)){
    v=(r+g+b)/3;under=lum(x,y+dy);
    ok=v>=65&&ab(r-b)<=45&&ab(r-g)<=28&&under>=0&&v-under>=22;
   }
   if(ok){if(start<0)start=x;last=x;}
   else if(start>=0&&x-last>gap){
    int len=last-start+1;
    if(len>=minlen&&len<=maxlen){
     int n=0,dark=0,contrast=0;
     for(int j=start;j<=last;j++){
      int v=lum(j,y),a=lum(j,y-2*dy),d=lum(j,y+dy);
      if(v>=0&&a>=0&&d>=0){n++;if(d<=65&&v-d>=20)dark++;if(v-a>=12)contrast++;}
     }
     if(n&&dark*100>=n*65&&contrast*100>=n*45){
      int score=dark*60/n+contrast*25/n+15-ab(len-scaled(72,sc))*15/(scaled(72,sc)+1);
      if(score>best){best=score;bx=last-scaled(23,sc);by=y-dy;}
     }
    }
    start=last=-1;
   }
  }
 }
 if(quality)*quality=best;
 if(best<72)return 0;*cx=bx;*top=by+offsetY;return 1;
}

static int edgeLine(int x0,int x1,int y,int dy){int n=0,sum=0;if(x0<0||x1>=sw||y-dy<0||y>=sh||x1<=x0)return 0;for(int i=0;i<40;i++){int x=x0+(x1-x0)*i/39;int r,g,b;rgb(x,y,&r,&g,&b);int v=(r+g+b)/3,d=v-lum(x,y-dy);if(d>=14&&v>=48&&ab(r-b)<65){n++;sum+=d>80?80:d;}}return n*70/40+sum*30/(40*80);}
static int layoutScore(int m,int sc){int dy=scaled(3,sc);if(dy<1)dy=1;int best=0;int base=sh+scaled(m==1?-160:-112,sc);for(int j=-1;j<=1;j++){int a,b,v;if(m==1){a=edgeLine(scaled(248,sc),scaled(490,sc),base+j,dy);b=edgeLine(sw-scaled(486,sc),sw-scaled(252,sc),base+j,dy);v=(a+b)/2;}else v=edgeLine(sw/2-scaled(350,sc),sw/2+scaled(350,sc),base+j,dy);if(v>best)best=v;}return best;}
static int identify(int *scale){int best[2]={0,0},sc[2]={100,100};for(int m=1;m<=2;m++)for(int k=80;k<=120;k++){int e=layoutScore(m,k);if(e>best[m-1]||(e==best[m-1]&&ab(k-100)<ab(sc[m-1]-100))){best[m-1]=e;sc[m-1]=k;}}hudScores[0]=best[0];hudScores[1]=best[1];int pick=best[0]>best[1]?0:1;if(best[pick]<60||best[pick]-best[1-pick]<15)return 0;*scale=sc[pick];return pick+1;}
static Bounds makeBounds(int m,int kind,int scale){int cx=m==1?(kind?-134:145):(kind?-168:166);int radius=m==1?76:85,top=m==1?-202:-213,bottom=m==1?-25:-16;int anchor=kind?sw:0;Bounds b={anchor+scaled(cx-radius,scale),sh+scaled(top,scale),anchor+scaled(cx+radius,scale),sh+scaled(bottom,scale)};return b;}
/* Validate metallic curved boundary without matching its artwork or colour exactly.
   A dark inner edge followed by a brighter outer edge is expected on the upper arc. */
static int rimScore(Bounds b){static const int vx[]={-87,-71,-50,-26,0,26,50,71,87};static const int vy[]={-50,-71,-87,-97,-100,-97,-87,-71,-50};int cx=(b.x0+b.x1)/2,cy=(b.y0+b.y1)/2,rx=(b.x1-b.x0)/2,ry=(b.y1-b.y0)/2,n=0,strength=0;if(rx<15||ry<15)return 0;for(int i=0;i<9;i++){int low=255,hi=0;for(int t=92;t<=110;t+=3){int v=lum(cx+rx*vx[i]*t/10000,cy+ry*vy[i]*t/10000);if(v>=0&&v<low)low=v;}for(int t=108;t<=127;t+=3){int v=lum(cx+rx*vx[i]*t/10000,cy+ry*vy[i]*t/10000);if(v>hi)hi=v;}if(hi-low>=24&&hi>=55){n++;strength+=hi-low>70?70:hi-low;}}return n*70/9+strength*30/(9*70);}
static int liquid(int r,int g,int b,int kind){if(!kind)return r>=29&&r-g>=10&&r-b>=10&&r*10>=g*12&&r*10>=b*12;return b>=27&&b-r>=12&&b-g>=4&&b*10>=r*13&&b*10>=g*10;}
/* Measure horizontal cross sections within the ellipse, not pixels from a reference image. */
static int rowColor(Bounds b,int p,int kind,int *neutral){int cx=(b.x0+b.x1)/2,rx=(b.x1-b.x0)/2,y=b.y0+(b.y1-b.y0)*p/100,n=0,g=0;int half=rx*43/100;if(p<12||p>88)half=rx*27/100;for(int i=-6;i<=6;i++){int r,gg,bl;if(!rgb(cx+half*i/6,y,&r,&gg,&bl))continue;if(liquid(r,gg,bl,kind))n++;else{int lo=r<gg?r:gg,hi=r>gg?r:gg;if(bl<lo)lo=bl;if(bl>hi)hi=bl;if(hi-lo<=25&&hi>=12)g++;}}if(neutral)*neutral=g;return n;}
/* Fit a single horizontal air/liquid boundary. Ignore the extreme glass caps,
   where highlights, dark reflections, and narrowing can hide the fluid. */
static int estimate(Orb*o){int row[101],grey=0,total=0,wet=0;for(int p=5;p<=95;p++){int n=0;row[p]=rowColor(o->b,p,o->kind,&n);grey+=n;total+=13;if(row[p]>=7)wet++;}int best=-99999,split=96;for(int k=5;k<=96;k++){int s=0;for(int p=5;p<=95;p++){int v=row[p]-6;/* Limit impact of bottom rim and white reflections. */if(p>=91&&v<0)v=0;if(p<=9&&v>0)v/=2;s+=p>=k?v:-v;}if(s>best){best=s;split=k;}}
 if(wet<=2){return grey*100>=total*62?0:-1;}
 int agree=0,valid=0;for(int p=8;p<=90;p++){if(ab(p-split)<=2)continue;valid++;if((p>=split)==(row[p]>=7))agree++;}if(valid&&agree*100<valid*82)return -1;
 if(split>=90&&wet<3)return -1;if(split<=7)return 100;return 100-split;}
static int band(Bounds b,int pct,int kind){return rowColor(b,pct,kind,0);}
static Bounds shiftedBounds(int m,int k,int sc,int dx,int dy){Bounds b=makeBounds(m,k,sc);int x=scaled(dx,sc),y=scaled(dy,sc);b.x0+=x;b.x1+=x;b.y0+=y;b.y1+=y;return b;}
static Bounds calibratedBounds(int m,int k,int sc){return shiftedBounds(m,k,sc,calX[m-1][k],calY[m-1][k]);}
/* Compare small offsets only. A better rim with a similar high-resource reading
   must persist for three frames. Never alter thresholds, arming, cooldown or verification. */
static int calDue(unsigned uses,U64 since){return uses>=5&&since>=60000;}
static int calImproves(int oldRim,int newRim,int oldPct,int newPct){return newRim>=oldRim+7&&newPct>=80&&ab(oldPct-newPct)<=4;}
static int calSafe(void){return mode>0&&consecutive>=3&&frameOK[0]&&frameOK[1]&&orbPct[0]>=80&&orbPct[1]>=80&&orbPct[0]>=(thresholds[0]+6>100?100:thresholds[0]+6)&&orbPct[1]>=(thresholds[1]+6>100?100:thresholds[1]+6)&&GetForegroundWindow()==game;}
static void calibrationStep(void){
 U64 now=GetTickCount64();
 if(!calSafe()){calTrial=0;return;}
 if(calTrial&&(mode!=calMode||hudScale!=calScale)){calTrial=0;return;}
 if(!calTrial){
  if(!calDue(calibrationUses,now-calibrationLast))return;
  calibrationLast=now;calibrationUses=0;calMode=mode;calScale=hudScale;calFrames=0;
  int changed=0;
  for(int k=0;k<2;k++){
   int dx=calX[mode-1][k],dy=calY[mode-1][k],best=orbScores[k];Orb trial=k?mana:life;
   calTrialX[k]=dx;calTrialY[k]=dy;
   for(int x=-4;x<=4;x+=2)for(int y=-4;y<=4;y+=2){
    if(x==dx&&y==dy)continue;trial.b=shiftedBounds(mode,k,hudScale,x,y);int r=rimScore(trial.b);
    if(r>best&&calImproves(orbScores[k],r,orbPct[k],estimate(&trial))){best=r;calTrialX[k]=x;calTrialY[k]=y;}
   }
   changed|=calTrialX[k]!=dx||calTrialY[k]!=dy;
  }
  stamp();line(changed?"Auto calibration: checking a candidate orb alignment over three frames.":"Auto calibration: current alignment retained; no clear improvement.");
  if(!changed)return;calTrial=1;
 }
 for(int k=0;k<2;k++)if(calTrialX[k]!=calX[mode-1][k]||calTrialY[k]!=calY[mode-1][k]){
  Orb trial=k?mana:life;trial.b=shiftedBounds(mode,k,hudScale,calTrialX[k],calTrialY[k]);
  if(!calImproves(orbScores[k],rimScore(trial.b),orbPct[k],estimate(&trial))){calTrial=0;stamp();line("Auto calibration: candidate rejected; current alignment retained.");return;}
 }
 if(++calFrames>=3){for(int k=0;k<2;k++){calX[mode-1][k]=calTrialX[k];calY[mode-1][k]=calTrialY[k];}calTrial=0;stamp();line("Auto calibration: improved alignment accepted; flask state preserved.");}
}
static void report(Orb*o){print(o->name);print(" ");num(thresholds[o->kind]);print("% sample X=");num((o->b.x0+o->b.x1)/2);print(" Y=");num(offsetY+o->b.y0+(o->b.y1-o->b.y0)*(100-thresholds[o->kind])/100);line(" (client pixels)");}
/* Native ViGEmClient x64 supplied locally at build time.
   Managed wrapper is not executed; the native client is loaded by Windows in the helper only.
   See library provenance in the accompanying source comment. */
typedef struct { WORD buttons; BYTE lt,rt; short lx,ly,rx,ry; } REPORT;
_Static_assert(sizeof(REPORT)==12,"XUSB_REPORT ABI");
IMP HANDLE CreateFileW(const WCHAR*,DWORD,DWORD,void*,DWORD,DWORD,HANDLE);
IMP BOOL CloseHandle(HANDLE);
IMP DWORD WaitForSingleObject(HANDLE,DWORD);
IMP DWORD GetLastError(void);
IMP HANDLE CreateThread(void*,U64,DWORD (*)(void*),void*,DWORD,DWORD*);
IMP DWORD GetTempPathW(DWORD,WCHAR*);
IMP UINT GetTempFileNameW(const WCHAR*,const WCHAR*,UINT,WCHAR*);
IMP BOOL WriteFile(HANDLE,const void*,DWORD,DWORD*,void*);
IMP BOOL DeleteFileW(const WCHAR*);
IMP HMODULE LoadLibraryExW(const WCHAR*,HANDLE,DWORD);
IMP void *GetProcAddress(HMODULE,const char*);
IMP BOOL FreeLibrary(HMODULE);
#define BAD_HANDLE ((HANDLE)(U64)-1)
#define VIGEM_OK 0x20000000UL
static int nativeMode;
static HMODULE clientModule;static void *client,*target;static int attached;
static WCHAR clientTemp[1024];
static void *(*vAlloc)(void),*(*vTargetAlloc)(void);
static DWORD (*vConnect)(void*),(*vAdd)(void*,void*),(*vRemove)(void*,void*),(*vUpdate)(void*,void*,REPORT);
static void (*vDisconnect)(void*),(*vFree)(void*),(*vTargetFree)(void*);
/* SHA256: 5e0ede288c2e9e753386f09400c592aa872bfdb7680faef6f780e9b1720ace7c */
static const BYTE embeddedClient[]={
#include "embedded_vigem.inc"
};
static void hex32(DWORD v){char b[9];const char *digits="0123456789ABCDEF";for(int i=7;i>=0;i--){b[i]=digits[v&15];v>>=4;}b[8]=0;print(b);}
static void libError(const char *stage,DWORD code){stamp();print(stage);print("; code 0x");hex32(code);line("");}
static void unloadClient(void){
 if(target){if(attached&&client&&vRemove)vRemove(client,target);if(vTargetFree)vTargetFree(target);target=NULL;attached=0;}
 if(client){if(vDisconnect)vDisconnect(client);if(vFree)vFree(client);client=NULL;}
 if(clientModule){FreeLibrary(clientModule);clientModule=NULL;}
 if(clientTemp[0]){if(!DeleteFileW(clientTemp))libError("Temporary client cleanup failed",GetLastError());clientTemp[0]=0;}
}
static int loadClient(void){
 WCHAR dir[1024];DWORD n=GetTempPathW(1024,dir),written=0;
 if(!n||n>=1024||!GetTempFileNameW(dir,L"P2V",0,clientTemp)){libError("ViGEmClient temporary file creation failed",GetLastError());return 0;}
 HANDLE f=CreateFileW(clientTemp,0x40000000UL,0,NULL,5,0x80,NULL);
 if(f==BAD_HANDLE){libError("ViGEmClient temporary file open failed",GetLastError());unloadClient();return 0;}
 BOOL ok=WriteFile(f,embeddedClient,sizeof(embeddedClient),&written,NULL);DWORD e=GetLastError();CloseHandle(f);
 if(!ok||written!=sizeof(embeddedClient)){libError("ViGEmClient extraction failed",e);unloadClient();return 0;}
 /* Absolute filename; only System32 is searched for dependencies. */
 clientModule=LoadLibraryExW(clientTemp,NULL,0x800);
 if(!clientModule){libError("ViGEmClient load failed (check x64 Visual C++ redistributable)",GetLastError());unloadClient();return 0;}
#define RESOLVE(v,name) v=(void*)GetProcAddress(clientModule,name);if(!v){line("Missing native export: " name);unloadClient();return 0;}
 RESOLVE(vAlloc,"vigem_alloc");RESOLVE(vConnect,"vigem_connect");RESOLVE(vDisconnect,"vigem_disconnect");RESOLVE(vFree,"vigem_free");
 RESOLVE(vTargetAlloc,"vigem_target_x360_alloc");RESOLVE(vAdd,"vigem_target_add");RESOLVE(vRemove,"vigem_target_remove");RESOLVE(vTargetFree,"vigem_target_free");RESOLVE(vUpdate,"vigem_target_x360_update");
#undef RESOLVE
 line("Loaded embedded x64 ViGEmClient ; no custom bus IOCTLs.");return 1;
}
/* Windows 10/11 XInput: verify that the virtual target actually exposes its buttons. */
typedef struct { DWORD packet; REPORT report; } XI_STATE;
_Static_assert(sizeof(XI_STATE)==16,"XInput state ABI");
IMP DWORD XInputGetState(DWORD,XI_STATE*);
static int xiSlot=-1,xiBefore=0,xiFault=0;
static int xiMask(void){int mask=0;XI_STATE st;for(int i=0;i<4;i++)if(XInputGetState(i,&st)==0)mask|=1<<i;return mask;}
static int xiRead(WORD mask,int down){XI_STATE st;return xiSlot>=0&&XInputGetState((DWORD)xiSlot,&st)==0&&((st.report.buttons&mask)!=0)==down;}
/* Automatic observational verification. State 2 is a likely response, never proof of flask consumption.
   A physical press during the observation invalidates that sample. */
static int verifyState[2],verifyBase[2],verifyRise[2],verifyGood[2];
static unsigned verifyManual[2];static U64 verifyAt[2];
static unsigned *manualCounter;
static void resetVerify(void){for(int i=0;i<2;i++){verifyState[i]=verifyBase[i]=verifyRise[i]=verifyGood[i]=0;verifyAt[i]=0;verifyManual[i]=0;}}
static void cancelOne(int i){if(verifyState[i]==1){verifyState[i]=verifyGood[i]?2:0;verifyAt[i]=0;verifyRise[i]=0;}}
static void cancelPending(void){for(int i=0;i<2;i++)cancelOne(i);}
static const char* verifyLabel(int i){return verifyState[i]==2?"likely automatic response; charge not measured":verifyState[i]==3?"no observed response / fault":verifyState[i]==1?"observing automatic response":"untested";}

/* Single writer after bridge startup. Use the native client's public API. */
static int submitReport(REPORT report){return client&&target&&attached&&vUpdate(client,target,report)==VIGEM_OK;}
static int submit(WORD buttons){REPORT r={0};r.buttons=buttons;return submitReport(r);}
static int physicalSlot=-1, selectedSource=-1;
static HANDLE bridgeThread;
static int bridgeStop,bridgeFault,bridgeCommand,bridgeResult;
static U64 commandWindow;
#define LOAD(p) __atomic_load_n(&(p),__ATOMIC_ACQUIRE)
#define STORE(p,v) __atomic_store_n(&(p),(v),__ATOMIC_RELEASE)
static int reportEqual(REPORT a,REPORT b){return a.buttons==b.buttons&&a.lt==b.lt&&a.rt==b.rt&&a.lx==b.lx&&a.ly==b.ly&&a.rx==b.rx&&a.ry==b.ry;}
static REPORT mergeReport(REPORT source,WORD extra){source.buttons|=extra;return source;}
/* Single-producer/single-consumer controller trace. Worker never writes the shared log buffer. */
typedef struct { U64 at; DWORD sourcePacket,targetPacket,code; WORD sourceButtons,targetButtons,requested; int sourceSlot,targetSlot,event,phase; } TRACE;
#define TRACE_CAP 256
static TRACE traces[TRACE_CAP];static unsigned traceHead,traceTail,traceDropped;
static void recordTrace(int ev,int phase,int slot,const XI_STATE *src,const XI_STATE *dst,WORD requested,DWORD code){
 unsigned head=LOAD(traceHead),tail=LOAD(traceTail);if(head-tail>=TRACE_CAP){__atomic_fetch_add(&traceDropped,1,__ATOMIC_RELAXED);return;}
 TRACE *t=&traces[head%TRACE_CAP];t->at=GetTickCount64()-boot;t->sourcePacket=src->packet;t->targetPacket=dst->packet;t->sourceButtons=src->report.buttons;t->targetButtons=dst->report.buttons;t->requested=requested;t->code=code;t->sourceSlot=slot;t->targetSlot=xiSlot;t->event=ev;t->phase=phase;STORE(traceHead,head+1);
}
static void drainTrace(void){
 static const char* names[]={"physical X/Y changed","virtual X/Y changed","command received","pulse down submitted","pulse up submitted","pulse readback down","pulse completed","pulse canceled: held / overlap / focus / source","virtual report failed","virtual slot read failed","pulse release timeout","physical source connected/disconnected"};
 unsigned dropped=__atomic_exchange_n(&traceDropped,0,__ATOMIC_ACQ_REL);if(dropped){print("[bridge] trace events dropped: ");num((int)dropped);line("");}
 unsigned tail=LOAD(traceTail),head=LOAD(traceHead);while(tail!=head){TRACE t=traces[tail%TRACE_CAP];print("[bridge +");num((int)t.at);print("ms] ");print(names[t.event]);print(" | source slot ");num(t.sourceSlot+1);print(" pkt 0x");hex32(t.sourcePacket);print(" buttons 0x");hex32(t.sourceButtons);print(" | virtual slot ");num(t.targetSlot+1);print(" pkt 0x");hex32(t.targetPacket);print(" buttons 0x");hex32(t.targetButtons);print(" | requested 0x");hex32(t.requested);print(" phase ");num(t.phase);print(" code 0x");hex32(t.code);line("");STORE(traceTail,++tail);}
}
static WORD referenceButton(int wire){return wire==3?0x4000:wire==4?0x8000:0;}
/* Results: 0 pending, 1 observed down/up, 2 canceled or physical button held,
   3 transport failed. Physical reports continue even when potion checks pause. */
static DWORD bridgeLoop(void*unused){
 (void)unused;REPORT last={0};int sent=0,phase=0,downSeen=0,canceled=0,lastSourceOK=-1;WORD button=0,prevSource=0,prevTarget=0;U64 started=0,released=0;
 while(!LOAD(bridgeStop)){
  XI_STATE source={0},targetState={0};int sourceSlot=LOAD(physicalSlot);
  int sourceOK=sourceSlot>=0&&sourceSlot!=xiSlot&&XInputGetState((DWORD)sourceSlot,&source)==0;
  DWORD targetCode=XInputGetState((DWORD)xiSlot,&targetState);
  if(targetCode!=0){recordTrace(9,phase,sourceSlot,&source,&targetState,button,targetCode);STORE(bridgeFault,1);break;}
  if(sourceOK!=lastSourceOK){recordTrace(11,phase,sourceSlot,&source,&targetState,button,(DWORD)sourceOK);lastSourceOK=sourceOK;}
  if((source.report.buttons^prevSource)&0xc000){
   WORD pressed=source.report.buttons&~prevSource;
   if(manualCounter){if(pressed&0x4000)__atomic_fetch_add(&manualCounter[0],1,__ATOMIC_RELEASE);if(pressed&0x8000)__atomic_fetch_add(&manualCounter[1],1,__ATOMIC_RELEASE);}
   recordTrace(0,phase,sourceSlot,&source,&targetState,button,0);prevSource=source.report.buttons;
  }
  if((targetState.report.buttons^prevTarget)&0xc000){recordTrace(1,phase,sourceSlot,&source,&targetState,button,0);prevTarget=targetState.report.buttons;}
  if(!sourceOK){REPORT neutral={0};source.report=neutral;if(phase||LOAD(bridgeCommand)){recordTrace(7,phase,sourceSlot,&source,&targetState,button,1);phase=0;button=0;STORE(bridgeCommand,0);STORE(bridgeResult,2);}}
  U64 now=GetTickCount64();int cmd=LOAD(bridgeCommand);
  if(!phase&&cmd&&sourceOK){button=(WORD)cmd;started=now;downSeen=0;canceled=0;recordTrace(2,phase,sourceSlot,&source,&targetState,button,0);
   if((source.report.buttons&button)||(targetState.report.buttons&button)||GetForegroundWindow()!=(HWND)LOAD(commandWindow)){recordTrace(7,phase,sourceSlot,&source,&targetState,button,2);STORE(bridgeCommand,0);STORE(bridgeResult,2);button=0;}
   else phase=1;
  }
  if(phase==1){if((targetState.report.buttons&button)&&!downSeen){downSeen=1;recordTrace(5,phase,sourceSlot,&source,&targetState,button,(DWORD)(now-started));}
   if((source.report.buttons&button)||GetForegroundWindow()!=(HWND)LOAD(commandWindow)||!LOAD(bridgeCommand)){canceled=1;recordTrace(7,phase,sourceSlot,&source,&targetState,button,3);phase=2;released=now;}
   else if(now-started>=150){phase=2;released=now;}}
  REPORT next=mergeReport(source.report,phase==1?button:0);
  if(!sent||!reportEqual(last,next)){
   DWORD result=client&&target&&attached?vUpdate(client,target,next):0;
   if(result!=VIGEM_OK){recordTrace(8,phase,sourceSlot,&source,&targetState,button,result);STORE(bridgeFault,1);break;}
   if(button&&((last.buttons^next.buttons)&button)){recordTrace((next.buttons&button)?3:4,phase,sourceSlot,&source,&targetState,button,result);}
   last=next;sent=1;
  }
  if(phase==2){
   if(source.report.buttons&button)canceled=1;
   if(!(targetState.report.buttons&button)&&!(source.report.buttons&button)){int result=canceled?2:downSeen?1:3;recordTrace(6,phase,sourceSlot,&source,&targetState,button,(DWORD)result);STORE(bridgeCommand,0);STORE(bridgeResult,result);phase=0;button=0;}
   else if(now-released>=250){int result=canceled?2:3;recordTrace(10,phase,sourceSlot,&source,&targetState,button,(DWORD)result);STORE(bridgeCommand,0);STORE(bridgeResult,result);phase=0;button=0;}
  }
  Sleep(4);
 }
 submit(0);STORE(bridgeCommand,0);STORE(bridgeResult,3);return 0;
}
static void stopNative(void){if(bridgeThread){STORE(bridgeStop,1);WaitForSingleObject(bridgeThread,0xffffffffUL);CloseHandle(bridgeThread);bridgeThread=NULL;}if(attached)submit(0);unloadClient();nativeMode=0;xiSlot=-1;STORE(physicalSlot,-1);resetVerify();}
static int startNative(void){
 if(nativeMode)return 1;stopNative();xiFault=0;xiBefore=xiMask();stamp();print("XInput occupied-slot bitmask before virtual device: ");num(xiBefore);line("");
 if(xiBefore==15){line("All four XInput slots occupied; no free virtual slot.");xiFault=1;return 0;}
 STORE(physicalSlot,-1);
 if(!loadClient())return 0;
 client=vAlloc();if(!client){line("ViGEmClient allocation failed.");stopNative();return 0;}
 DWORD err=vConnect(client);if(err!=VIGEM_OK){libError("ViGEmClient connect failed",err);stopNative();return 0;}
 target=vTargetAlloc();if(!target){line("ViGEmClient Xbox target allocation failed.");stopNative();return 0;}
 err=vAdd(client,target);if(err!=VIGEM_OK){libError("ViGEmClient target add failed",err);stopNative();return 0;}attached=1;
 if(!submit(0)){line("ViGEmClient initial neutral report failed.");stopNative();return 0;}
 /* Older bundled client does not export the XInput user-index API. Refuse ambiguous changes. */
 for(int n=0;n<40;n++){int now=xiMask(),added=now&~xiBefore;if(added&&!(added&(added-1))&&(now&xiBefore)==xiBefore){for(int j=0;j<4;j++)if(added==(1<<j))xiSlot=j;break;}Sleep(100);}
 if(xiSlot<0){line("XInput: virtual slot not uniquely identified. No controller input will be sent.");stopNative();xiFault=1;return 0;}
 stamp();print("Native ViGEmClient target is XInput slot ");num(xiSlot+1);line(" (1-based). Waiting for physical source.");
 STORE(bridgeStop,0);STORE(bridgeFault,0);STORE(bridgeCommand,0);STORE(bridgeResult,0);bridgeThread=CreateThread(NULL,0,bridgeLoop,NULL,0,NULL);
 if(!bridgeThread){line("Failed to start passthrough worker.");stopNative();xiFault=1;return 0;}
 nativeMode=1;line("ViGEmClient target started. No device hiding. Select virtual controller as Player 1 in game.");return 1;
}

/* Same executable, separate helper process. Anonymous inherited mapping; no game memory access.
   The parent owns the mapping, and the child watches the parent process handle. */
typedef struct {DWORD length;void *descriptor;BOOL inherit;} SECURITY;
typedef struct {DWORD cb;WCHAR *reserved,*desktop,*title;DWORD x,y,xsize,ysize,xchars,ychars,fill,flags;WORD show,reserved2;BYTE *reservedBytes;HANDLE in,out,err;} STARTINFO;
typedef struct {HANDLE process,thread;DWORD pid,tid;} PROCINFO;
_Static_assert(sizeof(STARTINFO)==104,"STARTUPINFOW ABI");
IMP HANDLE CreateFileMappingW(HANDLE,SECURITY*,DWORD,DWORD,DWORD,const WCHAR*);
IMP void *MapViewOfFile(HANDLE,DWORD,DWORD,DWORD,U64);
IMP BOOL UnmapViewOfFile(const void*);
IMP BOOL CreateProcessW(const WCHAR*,WCHAR*,void*,void*,BOOL,DWORD,void*,const WCHAR*,STARTINFO*,PROCINFO*);
IMP DWORD GetModuleFileNameW(HMODULE,WCHAR*,DWORD);
IMP WCHAR *GetCommandLineW(void);
IMP DWORD GetCurrentProcessId(void);
IMP HANDLE OpenProcess(DWORD,BOOL,DWORD);
IMP BOOL TerminateProcess(HANDLE,UINT);
IMP HANDLE CreateMutexW(SECURITY*,BOOL,const WCHAR*);
typedef struct {int quit,ready,fault,source,target,command,result,restart,selection,logSeq,logSize;U64 window,logStart,heartbeat;unsigned manual[2];char log[32768];} BRIDGE_IPC;
static BRIDGE_IPC *ipc;static HANDLE ipcMap,helperProcess;static U64 helperLogCursor;static int helperSeq=-1,helperReadyBefore;static int childLogDirty;
static WCHAR *wdecimal(WCHAR *p,U64 v){WCHAR t[24];int n=0;do{t[n++]=(WCHAR)('0'+v%10);v/=10;}while(v);while(n)*p++=t[--n];*p=0;return p;}
static U64 readDecimal(WCHAR **p){U64 v=0;while(**p>='0'&&**p<='9'){v=v*10+(**p-'0');(*p)++;}return v;}
static void publishHelper(void){if(!logDirty)return;int seq=LOAD(ipc->logSeq);STORE(ipc->logSeq,seq+1);for(int i=0;i<logLen;i++)ipc->log[i]=logs[i];ipc->logSize=logLen;ipc->logStart=logTrimmed;STORE(ipc->logSeq,seq+2);logDirty=0;}
static int selectSource(int mask,int *last,int *held,U64 *since){
 if(!mask||mask==15){*held=-1;return -1;}
 if(!(mask&(mask-1))){for(int i=0;i<4;i++)if(mask==(1<<i))return i;}
 /* More than one candidate: require an unambiguous deliberate A hold before making a target. */
 if(*last!=mask){*held=-1;*since=0;*last=mask;}
 int found=-1,count=0;XI_STATE st;
 for(int i=0;i<4;i++)if((mask&(1<<i))&&XInputGetState(i,&st)==0&&(st.report.buttons&0x1000)){found=i;count++;}
 if(count!=1){*held=-1;*since=0;return -1;}
 U64 now=GetTickCount64();if(*held!=found){*held=found;*since=now;return -1;}return now-*since>=600?found:-1;
}
static void helperMain(HANDLE map,DWORD parentPid){
 ipc=(BRIDGE_IPC*)MapViewOfFile(map,6,0,0,sizeof(BRIDGE_IPC));CloseHandle(map);if(!ipc)ExitProcess(2);
 HANDLE parent=OpenProcess(0x00100000,0,parentPid);if(!parent)ExitProcess(3);manualCounter=ipc->manual;boot=GetTickCount64();int lastMask=-1,last=-1,held=-1,pending=0;U64 heldSince=0,retry=0;
 line("Embedded ViGEmClient helper: reference command codes X=3/Y=4; no device hiding. X/Y transition trace enabled (helper-relative milliseconds).");
 while(!LOAD(ipc->quit)&&WaitForSingleObject(parent,0)==258){
  STORE(ipc->heartbeat,GetTickCount64());
  if(nativeMode&&(LOAD(bridgeFault)||LOAD(ipc->restart))){STORE(ipc->ready,0);STORE(ipc->fault,1);STORE(ipc->result,3);STORE(ipc->command,0);pending=0;line("Virtual target lost; recreating target.");stopNative();STORE(ipc->restart,0);retry=GetTickCount64()+1500;lastMask=-1;}
  if(!nativeMode&&GetTickCount64()>=retry){
   STORE(ipc->ready,0);STORE(ipc->source,-1);STORE(ipc->target,-1);
   if(startNative()){STORE(ipc->target,xiSlot);STORE(ipc->fault,0);lastMask=-1;held=-1;}
   else{STORE(ipc->fault,1);retry=GetTickCount64()+3000;}
  }
  if(nativeMode){
   int mask=xiMask()&~(1<<xiSlot),source=LOAD(physicalSlot);
   if(source>=0&&!(mask&(1<<source))){STORE(physicalSlot,-1);STORE(ipc->ready,0);STORE(ipc->source,-1);STORE(ipc->command,0);STORE(ipc->result,2);source=-1;held=-1;line("Physical controller disconnected; virtual target retained with neutral controls.");}
   if(mask!=lastMask){stamp();print("Physical candidates bitmask (virtual excluded): ");num(mask);line("");for(int j=0;j<4;j++){XI_STATE st={0};DWORD rc=XInputGetState(j,&st);print("  Slot ");num(j+1);print(j==xiSlot?" [virtual]":" [source candidate]");print(" XInput result 0x");hex32(rc);print(" packet 0x");hex32(st.packet);print(" buttons 0x");hex32(st.report.buttons);line("");}if(!mask)line("Waiting for physical controller. Connect or turn on GameSir.");else if(mask&(mask-1))line("Multiple physical candidates: hold A on desired controller for one second.");lastMask=mask;}
   if(source<0){
    STORE(ipc->selection,mask&&(mask&(mask-1)));source=selectSource(mask,&last,&held,&heldSince);
    if(source>=0&&source!=xiSlot){STORE(physicalSlot,source);STORE(ipc->source,source);STORE(ipc->selection,0);STORE(ipc->fault,0);STORE(ipc->ready,1);stamp();print("Passthrough ready: physical slot ");num(source+1);print(" -> virtual slot ");num(xiSlot+1);line(". Select virtual device in PoE2; both devices remain visible.");}
   }
  }
  if(nativeMode){int cmd=LOAD(ipc->command);if(!pending&&cmd&&LOAD(physicalSlot)<0){STORE(ipc->command,0);STORE(ipc->result,2);}else if(!pending&&cmd){STORE(bridgeResult,0);STORE(commandWindow,LOAD(ipc->window));WORD mapped=referenceButton(cmd);stamp();print("Helper wire command ");num(cmd);print(" -> XInput mask 0x");hex32(mapped);line("");if(mapped){STORE(bridgeCommand,mapped);pending=1;}else{STORE(ipc->command,0);STORE(ipc->result,3);line("Unknown controller command rejected.");}}if(pending){if(!cmd)STORE(bridgeCommand,0);int r=LOAD(bridgeResult);if(r){STORE(ipc->command,0);STORE(ipc->result,r);pending=0;}}}
  drainTrace();publishHelper();Sleep(10);
 }
 STORE(ipc->ready,0);stopNative();CloseHandle(parent);UnmapViewOfFile(ipc);ExitProcess(0);
}
static int launchHelper(void){
 SECURITY sa={sizeof(sa),NULL,1};ipcMap=CreateFileMappingW(BAD_HANDLE,&sa,4,0,sizeof(BRIDGE_IPC),NULL);if(!ipcMap)return 0;
 ipc=(BRIDGE_IPC*)MapViewOfFile(ipcMap,6,0,0,sizeof(BRIDGE_IPC));if(!ipc){CloseHandle(ipcMap);ipcMap=NULL;return 0;}
 static WCHAR exe[1024],cmd[1200];DWORD n=GetModuleFileNameW(NULL,exe,1024);if(!n||n>=1024)return 0;WCHAR *q=cmd;*q++='"';for(DWORD i=0;i<n;i++)*q++=exe[i];*q++='"';const WCHAR *arg=L" --bridge ";while(*arg)*q++=*arg++;q=wdecimal(q,(U64)ipcMap);*q++=' ';q=wdecimal(q,GetCurrentProcessId());
 STARTINFO si={0};si.cb=sizeof(si);PROCINFO pi={0};if(!CreateProcessW(exe,cmd,NULL,NULL,1,0,NULL,NULL,&si,&pi))return 0;helperProcess=pi.process;CloseHandle(pi.thread);return 1;
}
static void pollHelper(void){
 if(!ipc||!helperProcess){nativeMode=0;xiFault=1;return;}
 if(WaitForSingleObject(helperProcess,0)!=258){if(!xiFault)line("Controller helper exited unexpectedly. Restart AutoPotion to reconnect.");nativeMode=0;xiFault=1;return;}
 int seq=LOAD(ipc->logSeq);if(!(seq&1)&&seq!=helperSeq){static char copy[32768];int len=ipc->logSize;U64 start=ipc->logStart;if(len>=0&&len<32768){for(int i=0;i<len;i++)copy[i]=ipc->log[i];copy[len]=0;if(seq==LOAD(ipc->logSeq)){int off=helperLogCursor>start?(int)(helperLogCursor-start):0;if(off<0||off>len)off=0;if(off<len)print(copy+off);helperLogCursor=start+len;helperSeq=seq;}}}
 int oldTarget=xiSlot,oldSource=physicalSlot,oldFault=xiFault;
 nativeMode=LOAD(ipc->ready);xiSlot=LOAD(ipc->target);physicalSlot=nativeMode?LOAD(ipc->source):-1;xiFault=LOAD(ipc->fault);
 if(nativeMode!=helperReadyBefore||oldTarget!=xiSlot||oldSource!=physicalSlot||oldFault!=xiFault){resetVerify();if(mode==2)clearSamples();helperReadyBefore=nativeMode;}
}
static void closeHelper(void){if(ipc)STORE(ipc->quit,1);if(helperProcess){if(WaitForSingleObject(helperProcess,10000)==258){TerminateProcess(helperProcess,1);WaitForSingleObject(helperProcess,2000);}CloseHandle(helperProcess);}if(ipc)UnmapViewOfFile(ipc);if(ipcMap)CloseHandle(ipcMap);ipc=NULL;ipcMap=helperProcess=NULL;nativeMode=0;xiSlot=-1;helperReadyBefore=0;}
static int bridgeArg(void){WCHAR *p=GetCommandLineW();if(*p=='"'){p++;while(*p&&*p!='"')p++;if(*p)p++;}else while(*p&&*p!=' ')p++;while(*p==' ')p++;const WCHAR *a=L"--bridge ";while(*a&&*p==*a){p++;a++;}if(*a)return 0;U64 map=readDecimal(&p);while(*p==' ')p++;DWORD pid=(DWORD)readDecimal(&p);if(map&&pid)helperMain((HANDLE)map,pid);ExitProcess(2);return 1;}
static int potion(Orb*o){if(GetForegroundWindow()!=game||!sameGeometry())return 0;
 if(mode==2){if(!nativeMode||xiSlot<0||!ipc||LOAD(ipc->fault)){line("Passthrough unavailable; no press sent.");xiFault=1;return 0;}
  WORD button=o->kind?0x8000:0x4000;stamp();line(o->kind?"Automatic ButtonY request (reference wire 4, mask 0x8000).":"Automatic ButtonX request (reference wire 3, mask 0x4000).");
  STORE(ipc->result,0);STORE(ipc->window,(U64)game);STORE(ipc->command,o->kind?4:3);
  U64 start=GetTickCount64();int result=0;
  while(!(result=LOAD(ipc->result))&&!LOAD(ipc->fault)&&GetTickCount64()-start<1200){if(GetForegroundWindow()!=game)STORE(ipc->command,0);Sleep(5);}
  if(result==1){line("Merged button down/up verified at Windows level; PoE2 receipt still unverified.");return 1;}
  STORE(ipc->command,0);
  if(result==2){line("Flask pulse canceled: physical button held/overlap, source disconnected or game lost focus.");return 2;}
  xiFault=1;STORE(ipc->restart,1);line("Merged button readback failed or bridge disconnected; bridge will reconnect automatically.");return 0;}
 /* Top-row 1 / 2, not numpad. Preserve a manually held key. */
 WORD vk=o->kind?0x32:0x31;
 if(GetAsyncKeyState(vk)&0x8000){stamp();msg(o,"Keyboard key already held; skipped.");return 2;}
 if(GetForegroundWindow()!=game)return 2;
 INPUT in={0};in.type=1;in.u.ki.wScan=o->kind?0x03:0x02;in.u.ki.dwFlags=8;
 stamp();msg(o,o->kind?"Sending keyboard 2 (top row, scan 0x03), 100 ms.":"Sending keyboard 1 (top row, scan 0x02), 100 ms.");
 UINT a=SendInput(1,&in,sizeof(in));DWORD ae=a==1?0:GetLastError();
 if(a!=1){stamp();print("Keyboard key-down rejected; Windows error ");num((int)ae);line(". Check elevation mismatch; SendInput may be blocked by UIPI.");keyFault[o->kind]=1;return 0;}
 Sleep(100);in.u.ki.dwFlags=10;UINT b=SendInput(1,&in,sizeof(in));DWORD be=b==1?0:GetLastError();
 if(b!=1){Sleep(10);b=SendInput(1,&in,sizeof(in));}
 stamp();print("Keyboard SendInput down/up: OK / ");line(b==1?"OK (Windows accepted; game receipt unverified).":"FAILED");
 if(b!=1){print("Keyboard release error ");num((int)be);line("");}
 keyFault[o->kind]=b!=1;return b==1;
}
static void check(Orb*o){int k=o->kind;if(!frameOK[k]){reset(o);return;}int pct=orbPct[k],threshold=thresholds[k],rearm=threshold+6>100?100:threshold+6;if(pct>=rearm){o->low=0;if(o->good<3)o->good++;if(o->good>=3)o->armed=1;}else if(pct>=0&&pct<=threshold){o->good=0;if(o->low<3)o->low++;if(o->armed&&o->low>=3&&(!o->last||GetTickCount64()-o->last>=(U64)cooldowns[k])&&GetForegroundWindow()==game){unsigned manualBefore=ipc?LOAD(ipc->manual[k]):0;int ok=potion(o);o->last=GetTickCount64();if(ok==2){o->low=0;return;}o->armed=0;if(ok&&calibrationUses<5)calibrationUses++;if(ok&&mode==2){verifyState[k]=1;verifyBase[k]=pct;verifyRise[k]=0;verifyAt[k]=GetTickCount64();verifyManual[k]=manualBefore;stamp();msg(o,"Automatic response observation started; manual X/Y presses excluded.");}stamp();if(ok){print(o->name);print(": At or below approx. ");num(threshold);line("%: flask input sent; game receipt not verified.");}else msg(o,"Input failed for this flask only; rearmed after recovery. Other input paths remain enabled.");if(!ok){if(mode==2){verifyState[k]=3;verifyGood[k]=0;}else keyFault[k]=1;reset(o);}}}else{o->good=o->low=0;}}
/* Require a substantial sustained rise after a Windows-verified pulse, without a physical press.
   Regeneration can still mimic a flask, so the log never asserts confirmed consumption. */
static int responseDecision(int manual,int valid,int pct,int baseline,int consecutive,U64 elapsed){
 if(manual||!valid)return -1;
 if(pct>=baseline+20&&elapsed<=3500&&consecutive>=2)return 2;
 if(elapsed>=3500)return 3;
 return 1;
}
static void observeResponse(void){
 if(mode!=2)return;
 for(int k=0;k<2;k++)if(verifyState[k]==1){
  U64 elapsed=GetTickCount64()-verifyAt[k];int manual=!ipc||LOAD(ipc->manual[k])!=verifyManual[k];
  if(frameOK[k]&&orbPct[k]>=verifyBase[k]+20)verifyRise[k]++;else verifyRise[k]=0;
  int decision=responseDecision(manual,frameOK[k],orbPct[k],verifyBase[k],verifyRise[k],elapsed);
  if(decision==-1){cancelOne(k);stamp();msg(k?&mana:&life,manual?"Physical flask press observed; automatic response sample discarded.":"Orb obscured; automatic response sample discarded.");}
  else if(decision==2){verifyState[k]=2;verifyGood[k]=1;stamp();msg(k?&mana:&life,"Likely automatic flask response: sustained resource rise without a physical press; passive regeneration possible.");}
  else if(decision==3){verifyState[k]=3;verifyGood[k]=0;stamp();msg(k?&mana:&life,"No substantial recovery observed after pulse; check charges, damage or game routing.");}
 }
}
static void help(void){
 line("PoE2 AutoPotion v0.37-gui-preview | Windows x64 | Dual HUD");
 line("Keyboard HUD: life 1, mana 2. Controller HUD: life X, mana Y.");
 print("Life ");num(thresholds[0]);print("%, mana ");num(thresholds[1]);line("%; auto start, auto pause/resume, no memory reading.");
 line("Borderless windowed mode; Template-free geometry and liquid-level detection.");
 line("Controller output: independent helper process; installed ViGEmBus required. Native client embedded at build time; extracted to a temporary file in the helper and removed on normal exit. Multiple sources: hold A on desired controller until selected.");
 line("ViGEmBus only: physical and virtual devices are both visible. Select virtual device in game. No hiding or driver setting changes.");line("Controller status is automatic: green = likely observed response on at least one flask with no current fault; amber = untested; red = fault/no observed response. No manual confirmation. Flask charges are not measured.");
 line("Keyboard first: no virtual controller until a stable controller HUD is detected. Auto calibration after five successful submissions (at most once per minute); F10 control panel (Logs, Settings, Map Tools); F11 exit.");
 line("PoE2 launcher: first launch chooses Steam or standalone; subsequent launches remember the selection. Already-running game is not relaunched. AutoPotion exits after the game process closes.");
 print("One flask per low episode; cooldown life/mana ms: ");num(cooldowns[0]);print("/");num(cooldowns[1]);line("; 3 samples. Zero disables timed cooldown, not recovery rearm.");
 line("Unrecognized HUD or loss of game focus pauses input. Exit the utility before using menus/chat if the HUD remains visible.");
 line("Automated gameplay carries account ban risk. Not live-tested.");
}
/* Click-through Win32 HUD panel. No game injection or console window. */
typedef U64 WPARAM; typedef long long LPARAM,LRESULT;
typedef void *HINSTANCE,*HBRUSH,*HPEN,*HFONT;
typedef LRESULT (*WNDPROC)(HWND,UINT,WPARAM,LPARAM);
typedef struct { UINT style; WNDPROC proc; int clsExtra,wndExtra; HINSTANCE instance; HANDLE icon,cursor; HBRUSH background; const WCHAR *menu,*name; } WCLASS;
typedef struct { HDC dc; BOOL erase; RECT rect; BOOL restore,inc; BYTE reserved[32]; } PAINT;
typedef struct { HWND hwnd; UINT message; WPARAM wp; LPARAM lp; DWORD time; POINT pt; DWORD priv; } MESSAGE;
IMP HINSTANCE GetModuleHandleW(const WCHAR*);
IMP WORD RegisterClassW(const WCLASS*);
IMP HWND CreateWindowExW(DWORD,const WCHAR*,const WCHAR*,DWORD,int,int,int,int,HWND,HANDLE,HINSTANCE,void*);
IMP LRESULT DefWindowProcW(HWND,UINT,WPARAM,LPARAM);
IMP BOOL SetForegroundWindow(HWND); IMP BOOL IsWindow(HWND);
IMP int MessageBoxW(HWND,const WCHAR*,const WCHAR*,UINT);
IMP BOOL DestroyWindow(HWND); IMP BOOL ShowWindow(HWND,int); IMP BOOL SetWindowPos(HWND,HWND,int,int,int,int,UINT);
IMP BOOL SetLayeredWindowAttributes(HWND,DWORD,BYTE,DWORD); IMP BOOL SetWindowDisplayAffinity(HWND,DWORD);
IMP BOOL PeekMessageW(MESSAGE*,HWND,UINT,UINT,UINT); IMP BOOL TranslateMessage(const MESSAGE*); IMP LRESULT DispatchMessageW(const MESSAGE*);
IMP BOOL InvalidateRect(HWND,const RECT*,BOOL); IMP BOOL UpdateWindow(HWND);
IMP HDC BeginPaint(HWND,PAINT*); IMP BOOL EndPaint(HWND,const PAINT*);
IMP HBRUSH CreateSolidBrush(DWORD); IMP HPEN CreatePen(int,int,DWORD);
IMP HANDLE CreateCompatibleBitmap(HDC,int,int); IMP int FillRect(HDC,const RECT*,HBRUSH);
IMP BOOL Ellipse(HDC,int,int,int,int); IMP BOOL Polygon(HDC,const POINT*,int); IMP BOOL Rectangle(HDC,int,int,int,int);
IMP HFONT CreateFontW(int,int,int,int,int,DWORD,DWORD,DWORD,DWORD,DWORD,DWORD,DWORD,DWORD,const WCHAR*);
IMP int SetBkMode(HDC,int); IMP DWORD SetTextColor(HDC,DWORD); IMP BOOL TextOutA(HDC,int,int,const char*,int);
IMP LRESULT SendMessageA(HWND,UINT,WPARAM,LPARAM); IMP LRESULT SendMessageW(HWND,UINT,WPARAM,LPARAM); IMP BOOL MoveWindow(HWND,int,int,int,int,BOOL);
IMP HANDLE LoadCursorW(HINSTANCE,const WCHAR*); IMP HANDLE GetStockObject(int);
static HWND logWindow,logEdit,logScrollCheck,tabLogs,tabSettings,tabMap;
static HWND settingsEdit[4],settingsWidgets[20];static int settingsCount,activeTab,settingsReady,mapReady;
static HWND mapWidgets[16],mapPathLabel;static int mapCount;
static int initMap(void);static int mapCommand(int id);
static void fillSettings(void);static int settingsCommand(int id);static int initSettings(void);static void selectTab(int tab);
static int logVisible,autoScroll=1;static U64 lastLogRefresh,displayTrimmed;
static void refreshLogs(int force);
static void hideLogs(void){int focused=GetForegroundWindow()==logWindow;ShowWindow(logWindow,0);logVisible=0;if(focused&&game&&IsWindow(game))SetForegroundWindow(game);}
static void layoutLogs(HWND w){RECT r;if(!GetClientRect(w,&r))return;if(logScrollCheck)MoveWindow(logScrollCheck,10,38,160,24,1);if(logEdit)MoveWindow(logEdit,8,67,r.right>16?r.right-16:1,r.bottom>75?r.bottom-75:1,1);}
static void selectTab(int tab){if((tab==1&&!settingsReady)||(tab==2&&!mapReady)||tab<0||tab>2)tab=0;activeTab=tab;SendMessageA(tabLogs,0xF1,tab==0,0);SendMessageA(tabSettings,0xF1,tab==1,0);SendMessageA(tabMap,0xF1,tab==2,0);ShowWindow(logEdit,tab?0:5);ShowWindow(logScrollCheck,tab?0:5);for(int i=0;i<settingsCount;i++)ShowWindow(settingsWidgets[i],tab==1?5:0);for(int i=0;i<mapCount;i++)ShowWindow(mapWidgets[i],tab==2?5:0);if(!tab)refreshLogs(1);}
static void scrollToEnd(void){if(logEdit){SendMessageA(logEdit,0xB1,(WPARAM)logLen,(LPARAM)logLen);SendMessageA(logEdit,0xB7,0,0);}}
static LRESULT logProc(HWND w,UINT m,WPARAM wp,LPARAM lp){
 if(m==0x10){hideLogs();return 0;}
 if(m==5){layoutLogs(w);return 0;}
 if(m==0x24){POINT *p=(POINT*)lp;p[3].x=480;p[3].y=430;return 0;}
 if(m==0x111&&((wp>>16)&0xffff)==0){int id=(int)(wp&0xffff);if(id>=102&&id<=104){if(id==104&&!mapReady){MessageBoxW(w,L"Map Tools could not initialize. Check Logs for the Windows error code.",L"AutoPotion - Map Tools",0x30);return 0;}selectTab(id-102);return 0;}if(id>=201&&id<=203&&settingsCommand(id))return 0;if(id>=301&&id<=304&&mapCommand(id))return 0;}
 if(m==0x111&&logScrollCheck&&(HWND)lp==logScrollCheck&&((wp>>16)&0xffff)==0){autoScroll=SendMessageA(logScrollCheck,0xF0,0,0)==1;if(autoScroll){refreshLogs(1);scrollToEnd();}return 0;}
 return DefWindowProcW(w,m,wp,lp);
}
static int initLogs(void){
 HINSTANCE h=GetModuleHandleW(NULL);WCLASS c={0};c.proc=logProc;c.instance=h;c.cursor=LoadCursorW(NULL,(const WCHAR*)32512);c.background=(HBRUSH)6;c.name=(const WCHAR*)L"PoE2AutoPotionLogs15";if(!RegisterClassW(&c))return 0;
 logWindow=CreateWindowExW(0,c.name,(const WCHAR*)L"PoE2 AutoPotion - Control Panel (F10)",0x00CF0000UL,100,100,760,440,NULL,NULL,h,NULL);if(!logWindow)return 0;
 tabLogs=CreateWindowExW(0,L"BUTTON",L"Logs",0x50011004UL,8,6,120,27,logWindow,(HANDLE)(U64)102,h,NULL);
 tabSettings=CreateWindowExW(0,L"BUTTON",L"Settings",0x50011004UL,132,6,120,27,logWindow,(HANDLE)(U64)103,h,NULL);
 tabMap=CreateWindowExW(0,L"BUTTON",L"Map Tools",0x50011004UL,256,6,120,27,logWindow,(HANDLE)(U64)104,h,NULL);
 logScrollCheck=CreateWindowExW(0,(const WCHAR*)L"BUTTON",(const WCHAR*)L"Auto-scroll",0x50010003UL,10,5,160,24,logWindow,(HANDLE)(U64)101,h,NULL);
 logEdit=CreateWindowExW(0x200,(const WCHAR*)L"EDIT",(const WCHAR*)L"",0x50300844UL,8,34,700,350,logWindow,NULL,h,NULL);
 if(!logEdit||!logScrollCheck||!tabLogs||!tabSettings||!tabMap){DestroyWindow(logWindow);logWindow=logEdit=logScrollCheck=NULL;return 0;}
 SendMessageA(logScrollCheck,0x30,(WPARAM)GetStockObject(17),1);SendMessageA(logScrollCheck,0xF1,1,0);
 SendMessageA(logEdit,0x30,(WPARAM)GetStockObject(11),1);SendMessageA(tabLogs,0x30,(WPARAM)GetStockObject(17),1);SendMessageA(tabSettings,0x30,(WPARAM)GetStockObject(17),1);SendMessageA(tabMap,0x30,(WPARAM)GetStockObject(17),1);layoutLogs(logWindow);return 1;
}
static int adjustLogPos(int p,U64 trimmed){if(p<0||(U64)p<trimmed)return 0;U64 v=(U64)p-trimmed;return v>(U64)logLen?logLen:(int)v;}
static void refreshLogs(int force){
 if(!logEdit||!logVisible||activeTab||(!force&&(!logDirty||GetTickCount64()-lastLogRefresh<1000)))return;
 if(!logDirty){if(autoScroll&&force)scrollToEnd();return;}
 int anchor=0;DWORD selStart=0,selEnd=0;U64 trimmed=logTrimmed-displayTrimmed;
 if(!autoScroll){int first=(int)SendMessageA(logEdit,0xCE,0,0);anchor=(int)SendMessageA(logEdit,0xBB,(WPARAM)first,0);SendMessageA(logEdit,0xB0,(WPARAM)&selStart,(LPARAM)&selEnd);}
 SendMessageA(logEdit,0xB,0,0); /* WM_SETREDRAW: avoid flicker during text replacement. */
 SendMessageA(logEdit,0xC,0,(LPARAM)logs);
 if(autoScroll)scrollToEnd();else{
  SendMessageA(logEdit,0xB1,(WPARAM)adjustLogPos((int)selStart,trimmed),(LPARAM)adjustLogPos((int)selEnd,trimmed));
  int target=(int)SendMessageA(logEdit,0xC9,(WPARAM)adjustLogPos(anchor,trimmed),0);
  int current=(int)SendMessageA(logEdit,0xCE,0,0);SendMessageA(logEdit,0xB6,0,(LPARAM)(target-current));
 }
 SendMessageA(logEdit,0xB,1,0);InvalidateRect(logEdit,NULL,1);
 displayTrimmed=logTrimmed;lastLogRefresh=GetTickCount64();logDirty=0;
}
static void openPanel(int tab){
 if(!logWindow)return;if(!logVisible){fillSettings();logVisible=1;}ShowWindow(logWindow,9);
 selectTab(tab);SetWindowPos(logWindow,(HWND)(U64)-1,0,0,0,0,0x0001|0x0002|0x0040);SetForegroundWindow(logWindow);
}
static void toggleLogs(void){if(!logWindow)return;if(logVisible){hideLogs();line("Control panel closed; monitoring follows game focus.");}else openPanel(activeTab);}
#define RGB_(r,g,b) ((DWORD)(r)|((DWORD)(g)<<8)|((DWORD)(b)<<16))
/* Compact color-keyed HUD: status lamp plus input-device pictogram. */
#define OVR_W 88
#define OVR_H 26
#define OVR_KEY RGB_(255,0,255)
static HWND overlay; static int ovVisible,ovX,ovY,ovW,ovH,ovStatus=-1,ovMode=-1,ovIssues=-1;
static int ox(int v){return v*ovW/OVR_W;} static int oy(int v){return v*ovH/OVR_H;}
static void fill(HDC d,int x,int y,int w,int h,DWORD c){RECT r={ox(x),oy(y),ox(x+w),oy(y+h)};HBRUSH b=CreateSolidBrush(c);if(b){FillRect(d,&r,b);DeleteObject(b);}}
static void ellipse(HDC d,int x,int y,int w,int h,DWORD c,DWORD outline){HBRUSH b=CreateSolidBrush(c);HPEN p=CreatePen(0,1,outline);if(!b||!p){if(b)DeleteObject(b);if(p)DeleteObject(p);return;}HANDLE ob=SelectObject(d,b),op=SelectObject(d,p);Ellipse(d,ox(x),oy(y),ox(x+w),oy(y+h));SelectObject(d,op);SelectObject(d,ob);DeleteObject(p);DeleteObject(b);}
static void poly(HDC d,const POINT*src,int n,DWORD c,DWORD outline){POINT q[24];if(n>24)return;for(int i=0;i<n;i++){q[i].x=ox(src[i].x);q[i].y=oy(src[i].y);}HBRUSH b=CreateSolidBrush(c);HPEN p=CreatePen(0,1,outline);if(!b||!p){if(b)DeleteObject(b);if(p)DeleteObject(p);return;}HANDLE ob=SelectObject(d,b),op=SelectObject(d,p);Polygon(d,q,n);SelectObject(d,op);SelectObject(d,ob);DeleteObject(p);DeleteObject(b);}
static void paintOverlay(HDC dc){if(ovW<=0||ovH<=0)return;HDC d=CreateCompatibleDC(dc);HANDLE bm=d?CreateCompatibleBitmap(dc,ovW,ovH):NULL;HANDLE old=NULL;if(d&&bm)old=SelectObject(d,bm);if(!d||!bm||!old||old==(HANDLE)-1){if(bm)DeleteObject(bm);if(d)DeleteDC(d);d=dc;bm=NULL;old=NULL;}
 fill(d,0,0,OVR_W,OVR_H,OVR_KEY);
 DWORD dark=RGB_(39,29,19),white=RGB_(210,189,146),gold=RGB_(164,128,75);
 DWORD status=ovStatus==1?RGB_(65,222,115):ovStatus==2?RGB_(245,102,95):ovStatus==3?RGB_(245,102,95):RGB_(245,187,65);
 const POINT jewel[]={{10,1},{19,7},{19,18},{10,24},{1,18},{1,7}};poly(d,jewel,6,gold,dark);ellipse(d,4,5,12,16,status,dark);ellipse(d,6,7,4,4,RGB_(244,239,206),status);
 if(ovMode==2){
  const POINT body[]={{27,5},{31,3},{48,3},{52,5},{56,15},{56,19},{53,21},{49,20},{44,15},{35,15},{30,20},{26,21},{23,18},{24,12}};
  poly(d,body,sizeof(body)/sizeof(body[0]),white,gold);
  fill(d,29,6,3,9,dark);fill(d,26,9,9,3,dark);
  ellipse(d,46,6,3,3,dark,dark);ellipse(d,50,9,3,3,dark,dark);ellipse(d,42,9,3,3,dark,dark);ellipse(d,46,12,3,3,dark,dark);
 }else if(ovMode==1){
  const POINT kb[]={{22,5},{48,5},{48,19},{22,19}};poly(d,kb,4,white,gold);
  for(int row=0;row<2;row++)for(int col=0;col<5;col++)fill(d,25+col*4,8+row*4,2,2,dark);
  fill(d,29,15,13,2,dark);
  ellipse(d,51,4,10,16,white,dark);fill(d,55,6,2,5,dark);
 }
 if(ovMode==0){const POINT mark[]={{38,3},{48,13},{38,23},{28,13}};poly(d,mark,4,gold,dark);fill(d,37,7,2,8,dark);fill(d,37,17,2,2,dark);}
 if(ovIssues){int x=64;if(ovIssues&1){ellipse(d,x,5,10,15,RGB_(147,45,40),gold);fill(d,x+4,8,2,5,white);fill(d,x+4,15,2,2,white);x+=12;}if(ovIssues&2){ellipse(d,x,5,10,15,RGB_(45,96,164),gold);fill(d,x+4,8,2,5,white);fill(d,x+4,15,2,2,white);x+=12;}if(ovIssues&4){const POINT warn[]={{65,21},{76,3},{87,21}};poly(d,warn,3,RGB_(213,155,65),dark);fill(d,75,9,2,6,dark);fill(d,75,17,2,2,dark);}}
 if(bm){BitBlt(dc,0,0,ovW,ovH,d,0,0,0x00CC0020);SelectObject(d,old);DeleteObject(bm);DeleteDC(d);}
}
static LRESULT overlayProc(HWND w,UINT m,WPARAM wp,LPARAM lp){if(m==0x84)return -1;if(m==0x21)return 3;if(m==0x14)return 1;if(m==0x0f){PAINT p;HDC dc=BeginPaint(w,&p);if(dc)paintOverlay(dc);EndPaint(w,&p);return 0;}return DefWindowProcW(w,m,wp,lp);}
static int initOverlay(void){HINSTANCE h=GetModuleHandleW(NULL);WCLASS c={0};c.proc=overlayProc;c.instance=h;c.name=(const WCHAR*)L"PoE2AutoPotionOverlay15";if(!RegisterClassW(&c))return 0;overlay=CreateWindowExW(0x080800A8UL,c.name,(const WCHAR*)L"PoE2 AutoPotion",0x80000000UL,0,0,OVR_W,OVR_H,NULL,NULL,h,NULL);if(!overlay)return 0;if(!SetLayeredWindowAttributes(overlay,OVR_KEY,255,1)){DestroyWindow(overlay);overlay=NULL;return 0;}return 1;}
static void pumpOverlay(void){MESSAGE m;while(PeekMessageW(&m,NULL,0,0,1)){TranslateMessage(&m);DispatchMessageW(&m);}}
static void hideOverlay(void){if(overlay&&ovVisible){ShowWindow(overlay,0);ovVisible=0;}}
static int statusDecision(int mode,int running,int bothOrbs,int controllerFault,int controllerVerified){
 if(controllerFault)return 3;
 if(running&&bothOrbs&&(mode==1||(mode==2&&controllerVerified)))return 1;
 return 0;
}
static void updateOverlay(int active,int running){if(!overlay)return;if(!active||GetForegroundWindow()!=game||!sameGeometry()){hideOverlay();return;}
 int stable=mode&&candidate==mode&&consecutive>=3;int m=stable?mode:0;int controllerFault=m==2&&(xiFault||(ipc&&LOAD(ipc->fault))||(nativeMode&&xiSlot<0)||verifyState[0]==3||verifyState[1]==3);
 int controllerVerified=m==2&&(verifyGood[0]||verifyGood[1]);
 int keyboardFault=m==1&&(keyFault[0]||keyFault[1]);
 int status=statusDecision(m,running,frameOK[0]&&frameOK[1],controllerFault||keyboardFault,controllerVerified);
 int issues=m?((frameOK[0]?0:1)|(frameOK[1]?0:2)):3;if(((m==2&&controllerFault)||keyboardFault)&&!issues)issues=4;
 int h=area.bottom,w=area.right,sc=stable?hudScale:100;
 int width=scaled(OVR_W,sc),height=scaled(OVR_H,sc);
 if(width<48)width=48;if(height<18)height=18;
 int x=m==2?scaled(272,sc):scaled(272,100);
 int y=h-scaled(35,sc);
 if(m==1){
  int clockX=scaled(625,sc),clockY=h-scaled(43,sc),quality=0;
  int found=clockPlate(sc,&clockX,&clockY,&quality);
  /* Center visible icons, not the unused transparent portion of the window. */
  int visible=issues?((issues&2)?88:76):61;
  x=clockX-width*visible/(2*OVR_W);y=clockY-height-scaled(5,sc);
  static int previous=-1;
  if(found!=previous){stamp();line(found?"Clock plate detected: overlay anchored above plate.":"Clock plate uncertain: using scaled clock position.");previous=found;}
 }
 if(!m||(m==2&&x+width>w/2-scaled(415,sc))){x=scaled(272,100);y=h-scaled(330,100);}
 if(x+width>w)x=w-width;if(x<0)x=0;if(y<0)y=0;
 x+=origin.x;y+=origin.y;
 int change=ovStatus!=status||ovIssues!=issues||ovMode!=m||ovW!=width||ovH!=height||!ovVisible;
 int move=x!=ovX||y!=ovY||width!=ovW||height!=ovH||!ovVisible;
 ovStatus=status;ovIssues=issues;ovMode=m;ovX=x;ovY=y;ovW=width;ovH=height;
 if(move){SetWindowPos(overlay,(HWND)(U64)-1,x,y,width,height,0x0010|0x0040);ovVisible=1;}
 if(change){InvalidateRect(overlay,NULL,0);UpdateWindow(overlay);}
}

/* User-selected launcher, saved per Windows user. */
typedef struct { DWORD size,usage,pid; U64 heap; DWORD module,threads,parent; LONG pri; DWORD flags; WCHAR exe[260]; } PROCESS_ENTRY;
IMP HANDLE CreateToolhelp32Snapshot(DWORD,DWORD);
IMP BOOL Process32FirstW(HANDLE,PROCESS_ENTRY*); IMP BOOL Process32NextW(HANDLE,PROCESS_ENTRY*);
IMP DWORD GetEnvironmentVariableW(const WCHAR*,WCHAR*,DWORD);
IMP DWORD GetPrivateProfileStringW(const WCHAR*,const WCHAR*,const WCHAR*,WCHAR*,DWORD,const WCHAR*);
IMP BOOL WritePrivateProfileStringW(const WCHAR*,const WCHAR*,const WCHAR*,const WCHAR*);
IMP DWORD GetFileAttributesW(const WCHAR*);
IMP int MessageBoxW(HWND,const WCHAR*,const WCHAR*,UINT);
IMP HINSTANCE ShellExecuteW(HWND,const WCHAR*,const WCHAR*,const WCHAR*,const WCHAR*,int);
typedef struct { DWORD size; HWND owner; HINSTANCE instance; const WCHAR *filter; WCHAR *customFilter; DWORD maxCustom,filterIndex; WCHAR *file; DWORD maxFile; WCHAR *fileTitle; DWORD maxFileTitle; const WCHAR *initialDir,*title; DWORD flags; WORD fileOffset,fileExtension; const WCHAR *defaultExt; LPARAM customData; void *hook; const WCHAR *templateName; void *reserved; DWORD reserved2,flagsEx; } OPEN_FILE;
IMP BOOL GetOpenFileNameW(OPEN_FILE*);
static int wprefix(const WCHAR*s,const WCHAR*p){while(*p){WCHAR a=*s++,b=*p++;if(a>='A'&&a<='Z')a+=32;if(b>='A'&&b<='Z')b+=32;if(a!=b)return 0;}return 1;}
static int appendWide(WCHAR*dest,int cap,const WCHAR*src){int n=0;while(n<cap&&dest[n])n++;while(*src&&n<cap-1)dest[n++]=*src++;if(n>=cap)return 0;dest[n]=0;return !*src;}
static WCHAR launchIni[1024],launchTarget[1024];
static void initLaunchIni(void){DWORD n=GetEnvironmentVariableW(L"LOCALAPPDATA",launchIni,900);if(!n||n>=900){launchIni[0]=0;return;}if(!appendWide(launchIni,1024,L"\\PoE2-AutoPotion.ini"))launchIni[0]=0;}
/* User settings: four bounded numeric fields, saved alongside launcher settings. */

static const WCHAR *settingKeys[4]={L"LifeThreshold",L"LifeCooldownMs",L"ManaThreshold",L"ManaCooldownMs"};
static int parseSetting(const WCHAR *p,int lo,int hi,int *out){int n=0,digits=0;while(*p==' '||*p=='\t')p++;while(*p>='0'&&*p<='9'){if(n>60000)return 0;n=n*10+(*p++-'0');digits++;}while(*p==' '||*p=='\t')p++;if(*p||!digits||n<lo||n>hi)return 0;*out=n;return 1;}
static int getSetting(int i){return i%2?cooldowns[i/2]:thresholds[i/2];}
static void putSetting(int i,int v){if(i%2)cooldowns[i/2]=v;else thresholds[i/2]=v;}
static int validSetting(int i,const WCHAR *p,int *v){return parseSetting(p,i%2?0:1,i%2?60000:99,v);}
static void loadSettings(void){if(!launchIni[0])return;for(int i=0;i<4;i++){WCHAR b[32];int v;if(GetPrivateProfileStringW(L"Flasks",settingKeys[i],L"",b,32,launchIni)&&validSetting(i,b,&v))putSetting(i,v);}}
static int saveSettings(void){if(!launchIni[0])return 0;int ok=1;for(int i=0;i<4;i++){WCHAR b[24];wdecimal(b,getSetting(i));if(!WritePrivateProfileStringW(L"Flasks",settingKeys[i],b,launchIni))ok=0;}return ok;}
static void setField(int i,int v){char b[16];int p=15;b[p]=0;do{b[--p]=(char)('0'+v%10);v/=10;}while(v);SendMessageA(settingsEdit[i],0xC,0,(LPARAM)(b+p));}
static void fillSettings(void){for(int i=0;i<4;i++)if(settingsEdit[i])setField(i,getSetting(i));}
static int settingsCommand(int id){
 if(id==201){int v[4];for(int i=0;i<4;i++){WCHAR b[32];GetWindowTextW(settingsEdit[i],b,32);if(!validSetting(i,b,&v[i])){MessageBoxW(logWindow,L"Threshold must be 1 to 99 percent. Cooldown must be 0 to 60000 ms.",L"Invalid flask setting",0x30);return 1;}}
  for(int k=0;k<2;k++)if(v[2*k]!=thresholds[k]||v[2*k+1]!=cooldowns[k]){Orb*o=k?&mana:&life;cancelOne(k);reset(o);o->armed=1;o->last=0;}
  for(int i=0;i<4;i++)putSetting(i,v[i]);stamp();print("Flask settings updated: life ");num(thresholds[0]);print("% / ");num(cooldowns[0]);print(" ms; mana ");num(thresholds[1]);print("% / ");num(cooldowns[1]);line(" ms.");
  if(!saveSettings())MessageBoxW(logWindow,L"Settings applied for this session, but could not save to the INI file.",L"AutoPotion",0x30);selectTab(0);return 1;
 }if(id==202){fillSettings();selectTab(0);return 1;}if(id==203){setField(0,60);setField(1,0);setField(2,33);setField(3,1500);return 1;}return 0;
}
static HWND settingsControl(const WCHAR *cls,const WCHAR *text,DWORD style,DWORD ex,int x,int y,int w,int h,int id){HWND c=CreateWindowExW(ex,cls,text,style&~0x10000000UL,x,y+38,w,h,logWindow,(HANDLE)(U64)id,GetModuleHandleW(NULL),NULL);if(c){SendMessageA(c,0x30,(WPARAM)GetStockObject(17),1);settingsWidgets[settingsCount++]=c;}return c;}
static int initSettings(void){if(!logWindow)return 0;
 settingsControl(L"STATIC",L"Life flask (1 / X)",0x50000000,0,18,15,390,22,0);
 settingsControl(L"STATIC",L"Trigger (%)",0x50000000,0,18,43,160,22,0);
 settingsControl(L"STATIC",L"Cooldown (ms)",0x50000000,0,210,43,170,22,0);
 settingsEdit[0]=settingsControl(L"EDIT",L"",0x50012080,0x200,18,66,170,26,210);
 settingsEdit[1]=settingsControl(L"EDIT",L"",0x50012080,0x200,210,66,170,26,211);
 settingsControl(L"STATIC",L"Mana flask (2 / Y)",0x50000000,0,18,106,390,22,0);
 settingsControl(L"STATIC",L"Trigger (%)",0x50000000,0,18,134,160,22,0);
 settingsControl(L"STATIC",L"Cooldown (ms)",0x50000000,0,210,134,170,22,0);
 settingsEdit[2]=settingsControl(L"EDIT",L"",0x50012080,0x200,18,157,170,26,212);
 settingsEdit[3]=settingsControl(L"EDIT",L"",0x50012080,0x200,210,157,170,26,213);
 settingsControl(L"STATIC",L"0 = no timed cooldown. Rearms after recovery above the trigger.",0x50000000,0,18,198,396,37,0);
 HWND save=settingsControl(L"BUTTON",L"Save",0x50010001,0,18,244,110,30,201),cancel=settingsControl(L"BUTTON",L"Cancel",0x50010000,0,144,244,110,30,202),defaults=settingsControl(L"BUTTON",L"Defaults",0x50010000,0,270,244,110,30,203);
 for(int i=0;i<4;i++)if(!settingsEdit[i])return 0;if(!save||!cancel||!defaults)return 0;fillSettings();selectTab(0);return 1;
}
/* User-supplied PoeRedux GUI, bundled for private testing only. */
static HWND mapStatus;
static HANDLE mapProcess;static int mapConfigured;
/* 0: normal play, 1: consented game close pending, 2: editor/relaunch session. */
static int mapSession;
static U64 mapAbsentSince,mapLastCheck;
static void resetGameLifecycle(void);
IMP BOOL GetExitCodeProcess(HANDLE,DWORD*);
#include "singlefile.h"
static int gameProcessRunning(void);
static void launchPoE(void);
IMP LONG RegGetValueW(HANDLE,const WCHAR*,const WCHAR*,DWORD,DWORD*,void*,DWORD*);
IMP int MultiByteToWideChar(UINT,DWORD,const char*,int,WCHAR*,int);
IMP DWORD GetProcessId(HANDLE);
IMP DWORD GetWindowThreadProcessId(HWND,DWORD*);
IMP BOOL EnumWindows(BOOL (*)(HWND,LPARAM),LPARAM);
IMP BOOL PostMessageW(HWND,UINT,WPARAM,LPARAM);
static WCHAR detectedIndex[1024];
static int isFile(const WCHAR *p){DWORD a=GetFileAttributesW(p);return a!=0xffffffffUL&&!(a&16);}
static int tryGameDir(const WCHAR *dir){static WCHAR p[1024];p[0]=0;if(!appendWide(p,1024,dir)||!appendWide(p,1024,L"\\Bundles2\\_.index.bin")||!isFile(p))return 0;detectedIndex[0]=0;return appendWide(detectedIndex,1024,p);}
static int tryLibrary(const WCHAR *dir){static WCHAR p[1024];p[0]=0;if(!appendWide(p,1024,dir)||!appendWide(p,1024,L"\\steamapps\\common\\Path of Exile 2"))return 0;return tryGameDir(p);}
static int readSmall(const WCHAR *p,char *b,DWORD cap){HANDLE h=CreateFileW(p,0x80000000UL,7,NULL,3,0x80,NULL);if(h==BAD_HANDLE)return 0;long long n=0;int ok=GetFileSizeEx(h,&n)&&n>0&&n<cap&&exactRead(h,b,(DWORD)n);CloseHandle(h);if(!ok)return 0;b[n]=0;return (int)n;}
/* Valve VDF quotes and escapes: examine path values, not arbitrary text. */
static int nextVdf(const char **cursor,char *out,int cap){const char *p=*cursor;while(*p&&*p!='"'){if(p[0]=='/'&&p[1]=='/'){while(*p&&*p!='\n')p++;}else p++;}if(!*p){*cursor=p;return 0;}p++;int n=0;while(*p&&*p!='"'){char c=*p++;if(c=='\\'&&(*p=='\\'||*p=='"'))c=*p++;if(n<cap-1)out[n++]=c;}if(*p)p++;out[n]=0;*cursor=p;return 1;}
static int scanLibraries(const WCHAR *steam){if(tryLibrary(steam))return 1;static char vdf[262144];static WCHAR f[1024];f[0]=0;if(!appendWide(f,1024,steam)||!appendWide(f,1024,L"\\steamapps\\libraryfolders.vdf")||!readSmall(f,vdf,sizeof(vdf)))return 0;const char *p=vdf;static char token[2048];while(nextVdf(&p,token,sizeof(token))){if(token[0]=='p'&&token[1]=='a'&&token[2]=='t'&&token[3]=='h'&&!token[4]&&nextVdf(&p,token,sizeof(token))){static WCHAR lib[1024];if(MultiByteToWideChar(65001,8,token,-1,lib,1024)>0&&tryLibrary(lib))return 1;}}return 0;}
static int detectIndex(void){detectedIndex[0]=0;WCHAR root[1024];DWORD n=sizeof(root);HANDLE hkcu=(HANDLE)(U64)0xffffffff80000001ULL,hklm=(HANDLE)(U64)0xffffffff80000002ULL;
 if(!RegGetValueW(hkcu,L"Software\\Valve\\Steam",L"SteamPath",2,NULL,root,&n)&&scanLibraries(root))return 1;
 n=sizeof(root);if(!RegGetValueW(hklm,L"SOFTWARE\\WOW6432Node\\Valve\\Steam",L"InstallPath",2,NULL,root,&n)&&scanLibraries(root))return 1;
 const WCHAR *steamRoots[]={L"C:\\Program Files (x86)\\Steam",L"C:\\Program Files\\Steam",L"C:\\Steam",L"D:\\Steam",L"C:\\SteamLibrary",L"D:\\SteamLibrary",L"C:\\Games\\Steam",L"D:\\Games\\Steam",L"C:\\Games",L"D:\\Games",L"C:",L"D:"};
 for(unsigned i=0;i<sizeof(steamRoots)/sizeof(*steamRoots);i++)if(scanLibraries(steamRoots[i]))return 1;
 const WCHAR *gameDirs[]={L"D:\\Games\\Path of Exile 2",L"C:\\Games\\Path of Exile 2",L"D:\\Path of Exile 2",L"C:\\Path of Exile 2"};for(unsigned i=0;i<sizeof(gameDirs)/sizeof(*gameDirs);i++)if(tryGameDir(gameDirs[i]))return 1;return 0;
}
static void updateDetectedPath(void){int found=detectIndex();if(mapPathLabel)SendMessageW(mapPathLabel,0xC,0,(LPARAM)(found?detectedIndex:L"Not found. Use Browse in PoeRedux."));line(found?"PoE2 index detected (read-only check).":"PoE2 index not detected in Steam libraries or common C:/D: paths.");}
static int editorSettingsExist(void){WCHAR p[1024];DWORD n=GetEnvironmentVariableW(L"LOCALAPPDATA",p,1024);return n&&n<1024&&appendWide(p,1024,L"\\PoeRedux\\settings.json")&&isFile(p);}
static int markMapSeen(void){return launchIni[0]&&WritePrivateProfileStringW(L"MapGui36",L"FirstOpenHandled",L"1",launchIni);}
static BOOL closeMapWindow(HWND w,LPARAM target){DWORD pid=0;GetWindowThreadProcessId(w,&pid);if(pid==(DWORD)target)PostMessageW(w,0x10,0,0);return 1;}
static void closeOwnedMap(void){if(!mapProcess)return;DWORD pid=GetProcessId(mapProcess);if(pid&&WaitForSingleObject(mapProcess,0)==258){EnumWindows(closeMapWindow,(LPARAM)pid);line("Requested close of owned PoeRedux GUI.");}
 if(WaitForSingleObject(mapProcess,8000)==0){CloseHandle(mapProcess);mapProcess=NULL;cleanMapPayload();return;}
 line("PoeRedux did not close; not force terminating a potential game-file write.");MessageBoxW(NULL,L"AutoPotion is exiting. PoeRedux did not close automatically. Close it manually after any file operation finishes.",L"AutoPotion - editor shutdown",0x30);CloseHandle(mapProcess);mapProcess=NULL;
}
static HWND mapControl(const WCHAR *cls,const WCHAR *text,DWORD style,int x,int y,int w,int h,int id){
 /* WS_CHILD is mandatory: otherwise the parent and control ID are treated as owner/menu. */
 HWND c=CreateWindowExW(0,cls,text,(style|0x40000000UL)&~0x10000000UL,x,y+38,w,h,logWindow,(HANDLE)(U64)id,GetModuleHandleW(NULL),NULL);
 if(c){SendMessageA(c,0x30,(WPARAM)GetStockObject(17),1);mapWidgets[mapCount++]=c;}
 else{DWORD error=GetLastError();stamp();print("Map Tools control creation failed: ID ");num(id);print("; Win32 error ");num((int)error);line(".");}
 return c;
}
static void mapSay(const WCHAR *s){if(mapStatus)SendMessageW(mapStatus,0xC,0,(LPARAM)s);}
/* Only close a top-level game window belonging to an exact known Steam client.
   Never terminate processes or send close requests to arbitrary title matches. */
static int closeRequests;
static BOOL requestGameWindowClose(HWND w,LPARAM target){DWORD pid=0;GetWindowThreadProcessId(w,&pid);if(pid==(DWORD)target&&gameWindow(w)&&PostMessageW(w,0x10,0,0))closeRequests++;return 1;}
static int exactGameName(const WCHAR *name,const WCHAR *expected){return wprefix(name,expected)&&wprefix(expected,name);}
static int requestSteamGameClose(void){HANDLE snap=CreateToolhelp32Snapshot(2,0);if(snap==BAD_HANDLE)return 0;PROCESS_ENTRY e;e.size=sizeof(e);closeRequests=0;if(Process32FirstW(snap,&e)){do{if(exactGameName(e.exe,L"PathOfExile_x64Steam.exe")||exactGameName(e.exe,L"PathOfExileSteam.exe"))EnumWindows(requestGameWindowClose,(LPARAM)e.pid);}while(Process32NextW(snap,&e));}CloseHandle(snap);return closeRequests;}
/* Require a continuous second of confirmed process absence before opening the editor. */
static int mapCloseReady(int state,U64 now,U64 *absent){if(state!=0){*absent=0;return 0;}if(!*absent)*absent=now;return now-*absent>=1000;}
static int mapHoldsExit(int session,int editorOpen,int gameState){return session==1||(session==2&&(editorOpen||gameState<=0));}
static int initMap(void){if(!logWindow)return 0;
 WCHAR val[16];mapConfigured=1;
 if(launchIni[0]&&GetPrivateProfileStringW(L"MapGui36",L"FirstOpenHandled",L"0",val,16,launchIni)&&val[0]=='1')mapConfigured=0;
 if(editorSettingsExist())mapConfigured=0;
 if(launchIni[0]&&GetPrivateProfileStringW(L"MapGui34",L"BeforeLaunch",L"1",val,16,launchIni)&&val[0]=='0')mapConfigured=0;
 if(!mapConfigured)markMapSeen();
 HWND heading=mapControl(L"STATIC",L"Bundled PoeRedux 1.2.3 (GUI preview)",0,18,8,620,22,0);
 HWND description=mapControl(L"STATIC",L"Opens once on first setup, then only when requested. Configure patches manually in PoeRedux.",0,18,35,620,42,0);
 mapControl(L"STATIC",L"Detected PoE2 Steam index (read-only)",0,18,82,620,20,0);
 mapPathLabel=mapControl(L"EDIT",L"Searching...",0x00810880,18,105,620,25,0);
 HWND copy=mapControl(L"BUTTON",L"Copy path",0x10000,18,138,130,28,304);
 HWND scan=mapControl(L"BUTTON",L"Rescan",0x10000,158,138,110,28,305);
 HWND open=mapControl(L"BUTTON",L"Open PoeRedux...",0x10000,18,182,180,30,302);
 HWND play=mapControl(L"BUTTON",L"Launch Steam game",0x10000,208,182,180,30,303);
 mapStatus=mapControl(L"STATIC",L"Open PoeRedux to configure manually. If PoE2 is running, you can request a normal close, then relaunch after changes. Account and file risks apply.",0,18,228,620,68,0);
 updateDetectedPath();return heading&&description&&mapPathLabel&&copy&&scan&&open&&play&&mapStatus;
}
static int openMapGui(void){
 if(mapProcess){mapSay(L"PoeRedux is already open.");return 0;}
 if(gameProcessRunning()!=0){mapSay(L"Close the game before opening PoeRedux.");return 0;}
 static WCHAR exe[1024],cmd[1200];
 if(!extractMapPayload(exe)){line("Bundled PoeRedux missing or extraction failed.");mapSay(L"PoeRedux extraction failed; see logs.");return 0;}
 cmd[0]=0;if(!appendWide(cmd,1200,L"\"")||!appendWide(cmd,1200,exe)||!appendWide(cmd,1200,L"\"")){cleanMapPayload();return 0;}
 STARTINFO si={0};si.cb=sizeof(si);PROCINFO pi={0};if(!CreateProcessW(exe,cmd,NULL,NULL,0,0,NULL,mapRuntimeDir,&si,&pi)){cleanMapPayload();line("PoeRedux failed to start.");mapSay(L"PoeRedux failed to start.");return 0;}
 mapProcess=pi.process;CloseHandle(pi.thread);markMapSeen();mapConfigured=0;mapSession=2;resetGameLifecycle();mapSay(L"PoeRedux is open. Finish changes, close the editor, then relaunch PoE2 through Steam.");line("Bundled PoeRedux GUI opened; patch results are not verified by AutoPotion.");return 1;
}
static void requestMapSession(void){
 if(mapProcess){mapSay(L"PoeRedux is already open.");return;}
 if(mapSession==1){if(MessageBoxW(logWindow,L"Cancel the pending editor session? Normal game-exit shutdown will resume.",L"AutoPotion - cancel editor request",0x00040024)==6){mapSession=0;mapAbsentSince=0;mapSay(L"Editor request cancelled. Normal shutdown resumed.");line("Pending editor request cancelled.");}return;}
 int state=gameProcessRunning();if(state<0){mapSay(L"Cannot verify that PoE2 is closed. Try again.");return;}
 if(state==0){mapSession=2;resetGameLifecycle();openMapGui();return;}
 if(MessageBoxW(logWindow,L"PoE2 is running. Close it now to open PoeRedux? AutoPotion will stay open. Finish changes in PoeRedux, close the editor, then relaunch PoE2 through Steam.\n\nYes: request a normal game close. No: keep playing.",L"AutoPotion - close PoE2 for Map Tools",0x00040024)!=6)return;
 mapSession=1;mapAbsentSince=0;mapLastCheck=0;cancelPending();hideOverlay();
 if(requestSteamGameClose()){mapSay(L"Waiting for PoE2 to close. Confirm any exit dialog. Open PoeRedux again to cancel this request.");line("Requested normal Steam game close; AutoPotion will remain open.");}
 else{mapSay(L"Close PoE2 manually. AutoPotion will stay open and launch PoeRedux after exit. Open PoeRedux again to cancel.");line("No Steam game window accepted close request; waiting for manual exit.");}
}
static void pollMapSession(void){if(mapSession!=1)return;U64 now=GetTickCount64();if(mapLastCheck&&now-mapLastCheck<250)return;mapLastCheck=now;
 if(!mapCloseReady(gameProcessRunning(),now,&mapAbsentSince))return;
 mapSession=2;resetGameLifecycle();line("Game closed for editor session; automatic application exit suspended.");
 if(!openMapGui())mapSay(L"Editor could not open. Retry Open PoeRedux or launch Steam manually.");
}
static int mapCommand(int id){if(!mapReady)return 0;
 if(id==304){if(detectedIndex[0]){SendMessageW(mapPathLabel,0xB1,0,-1);SendMessageW(mapPathLabel,0x301,0,0);mapSay(L"Path copied. Paste into the PoeRedux Browse file dialog.");}else mapSay(L"No index detected. Rescan or browse manually.");return 1;}
 if(id==305){updateDetectedPath();mapSay(detectedIndex[0]?L"Index found. Copy the path if PoeRedux needs it.":L"Index not found. Browse manually.");return 1;}
 if(id==302){requestMapSession();return 1;}
 if(id==303){if(mapSession==1||mapProcess||gameProcessRunning()!=0){mapSay(L"Wait for the close request or cancel it; close PoeRedux and any running game before relaunch.");return 1;}launchPoE();return 1;}
 return 0;
}
static int mapBeforeLaunch(void){if(!mapReady||!mapConfigured)return 0;mapConfigured=0;if(!markMapSeen()){line("Could not persist first-open flag; skipping automatic editor launch.");return 0;}return openMapGui()?1:-1;}
/* Avoid launching a second client, including clients still loading. Conservative for PoE1. */
static int gameProcessRunning(void){HANDLE h=CreateToolhelp32Snapshot(2,0);if(h==BAD_HANDLE)return -1;PROCESS_ENTRY e;e.size=sizeof(e);if(!Process32FirstW(h,&e)){CloseHandle(h);return -1;}int found=0;do{if(wprefix(e.exe,L"PathOfExile")){found=1;break;}}while(Process32NextW(h,&e));DWORD err=found?0:GetLastError();CloseHandle(h);return found?1:err==18?0:-1;}
/* Observe the game before arming shutdown. A missing or failed snapshot alone
   cannot trigger shutdown during startup, or while switching windows. */
static int lifecycleStep(int state,int active,U64 now,int *seen,U64 *presentSince,U64 *absentSince){
 if(state<0){*absentSince=0;*presentSince=0;return 0;}
 if(state>0){*absentSince=0;if(!*presentSince)*presentSince=now;
   if(active||now-*presentSince>=30000)*seen=1;return 0;}
 *presentSince=0;if(!*seen)return 0;
 if(!*absentSince)*absentSince=now;
 return now-*absentSince>=5000;
}
static int lifecycleSeen;static U64 lifecycleChecked,lifecyclePresent,lifecycleAbsent;
static void resetGameLifecycle(void){lifecycleSeen=0;lifecycleChecked=lifecyclePresent=lifecycleAbsent=0;}
static int gameClosed(int active){U64 now=GetTickCount64();if(lifecycleChecked&&now-lifecycleChecked<1000)return 0;lifecycleChecked=now;int state=gameProcessRunning();
 if(mapHoldsExit(mapSession,mapProcess!=NULL,state))return 0;
 if(mapSession==2){mapSession=0;resetGameLifecycle();line("Game relaunched after editor session; normal automatic exit restored.");}
 int before=lifecycleSeen;int closed=lifecycleStep(state,active,now,&lifecycleSeen,&lifecyclePresent,&lifecycleAbsent);if(lifecycleSeen&&!before)line("Game lifecycle detected; automatic exit armed.");if(closed){stamp();line("PoE process closed; exiting and releasing virtual controller.");}return closed;}
static int chooseLaunchTarget(void){launchTarget[0]=0;int answer=MessageBoxW(NULL,L"Launch Path of Exile 2 through Steam?\n\nYes: Steam\nNo: Browse for the standalone game executable\nCancel: Do not launch automatically this session.",L"AutoPotion - first-time game launcher",0x00040023);if(answer==6){appendWide(launchTarget,1024,L"steam://rungameid/2694490");return 1;}if(answer!=7)return 0;OPEN_FILE of={0};of.size=sizeof(of);of.filter=L"Game executable (*.exe)\0*.exe\0\0";of.file=launchTarget;of.maxFile=1024;of.title=L"Select your Path of Exile 2 launcher executable";of.flags=0x00081808;of.defaultExt=L"exe";return GetOpenFileNameW(&of)!=0;}
static void launchPoE(void){int exists=gameProcessRunning();if(exists){line(exists>0?"Game process already running; automatic launch skipped.":"Unable to enumerate processes; launch skipped to avoid duplicate game.");return;}launchTarget[0]=0;appendWide(launchTarget,1024,L"steam://rungameid/2694490");int steam=wprefix(launchTarget,L"steam://rungameid/2694490");if(!steam&&(!launchTarget[0]||GetFileAttributesW(launchTarget)==0xffffffffUL)){if(!chooseLaunchTarget()){line("Game launch cancelled; monitoring continues.");return;}steam=wprefix(launchTarget,L"steam://rungameid/2694490");}if(gameProcessRunning()!=0){line("Game already open or process check unavailable; launch skipped.");return;}static WCHAR cwd[1024];const WCHAR*dir=NULL;if(!steam){int i=0,last=-1;while(launchTarget[i]&&i<1023){cwd[i]=launchTarget[i];if(cwd[i]=='\\'||cwd[i]=='/')last=i;i++;}if(last>=0){cwd[last+1]=0;dir=cwd;}}
 U64 result=(U64)ShellExecuteW(NULL,L"open",launchTarget,NULL,dir,1);if(result<=32){stamp();print("Game launch failed; ShellExecute code ");num((int)result);line(". Launch manually or delete the saved launcher INI to reselect.");MessageBoxW(NULL,L"Could not open the selected PoE2 launcher. Open PoE2 manually, or delete %LOCALAPPDATA%\\PoE2-AutoPotion.ini to choose again next time.",L"AutoPotion - launch failed",0x00040030);return;}if(launchIni[0]&&!WritePrivateProfileStringW(L"Launcher",L"Target",launchTarget,launchIni))line("Could not save launcher preference; selection may be requested next time.");stamp();line(steam?"PoE2 Steam launch requested.":"PoE2 standalone launch requested.");}

void mainCRTStartup(void){if(bridgeArg())return;HANDLE singleton=CreateMutexW(NULL,0,L"Local\\PoE2AutoPotion28");if(!singleton||GetLastError()==183)ExitProcess(0);SetProcessDPIAware();boot=GetTickCount64();if(!initOverlay())ExitProcess(1);initLogs();int wasActive=0,running=0;U64 lastSample=0;int previousFrames=-1,lastStableMode=0;initLaunchIni();loadSettings();settingsReady=initSettings();mapReady=initMap();if(!settingsReady)line("Settings controls unavailable; logs remain available.");if(!mapReady)line("Map Tools unavailable; logs remain available.");calibrationLast=boot;help();int launchPending=1;line("Keyboard input ready independently of controller. Controller helper starts on demand when controller HUD is detected.");while(1){
 pumpOverlay();refreshLogs(0); HWND fg=GetForegroundWindow();int active=gameWindow(fg);int quit=edge(0,0x7A),show=edge(1,0x79);if(quit)break;if(show){toggleLogs();fg=GetForegroundWindow();active=gameWindow(fg);}if(!active)hideOverlay();
 pollMapSession();if(gameClosed(active))break;
 if(active&&(fg!=game||!sameGeometry()||!mem)){resetVerify();invalidate();clearCalibration();game=fg;if(geometry(game,&area,&origin)&&setupCapture()){stamp();print("Game capture: ");num(area.right);print(" x ");num(area.bottom);line(" client pixels.");}else{line("Capture unavailable; retrying.");Sleep(250);}}
 if(!active&&wasActive){cancelPending();clearSamples();candidate=consecutive=0;line("AUTO PAUSED: game not focused.");}
 if(active&&!wasActive){clearSamples();candidate=consecutive=0;line("Game focused; verifying HUD.");}
 wasActive=active;
 if(helperProcess)pollHelper();
 if(mapProcess&&WaitForSingleObject(mapProcess,0)!=258){DWORD code=1;GetExitCodeProcess(mapProcess,&code);CloseHandle(mapProcess);mapProcess=NULL;cleanMapPayload();if(launchPending==2)launchPending=0;mapSay(L"PoeRedux closed. Changes are not verified. Relaunch PoE2 using Launch Steam game.");line("PoeRedux GUI closed; no patch success claim.");if(gameProcessRunning()==0){openPanel(2);if(code==0&&MessageBoxW(logWindow,L"PoeRedux has closed. Finish any pending changes before launching. Relaunch Path of Exile 2 through Steam now?",L"AutoPotion - relaunch Steam game",0x00040024)==6)launchPoE();}else if(code!=0){line("Editor exited with nonzero status; check changes before relaunching.");}}
 if(launchPending==1){int existing=gameProcessRunning();if(existing!=0){launchPending=0;if(existing>0){markMapSeen();mapConfigured=0;}line(existing>0?"Game already running; skipping auto launch.":"Process check unavailable; automatic launch skipped.");}else{int m=mapBeforeLaunch();launchPending=m==1?2:0;if(m==0)launchPoE();else if(m<0){line("Map editor could not open; automatic launch skipped.");openPanel(2);}}}
 int canRun=0;
 if(active&&!mapSession&&!mapProcess&&mem&&sameGeometry()&&capture()&&GetForegroundWindow()==game){
  int sc=100,detected=identify(&sc);if(detected&&detected==candidate&&ab(sc-hudScale)<=2&&layoutScore(detected,hudScale)>=60)sc=hudScale;if(!detected){calTrial=0;cancelPending();if(mode||running)line("HUD not recognized; input paused.");invalidate();frameOK[0]=frameOK[1]=0;orbPct[0]=orbPct[1]=-1;}
  else{if(detected!=candidate||sc!=hudScale){calTrial=0;cancelPending();candidate=detected;hudScale=sc;consecutive=1;clearSamples();}else if(consecutive<3)consecutive++;
   if(consecutive>=3){if(lastStableMode&&lastStableMode!=detected)resetVerify();lastStableMode=detected;if(mode!=detected||!life.ready||!mana.ready){if(mode!=detected){keyFault[0]=keyFault[1]=0;}mode=detected;life.b=calibratedBounds(mode,0,sc);mana.b=calibratedBounds(mode,1,sc);life.ready=mana.ready=1;clearSamples();stamp();line(mode==1?"KEYBOARD HUD detected (1 / 2).":"CONTROLLER HUD detected (X / Y). ");report(&life);report(&mana);}else{life.b=calibratedBounds(mode,0,sc);mana.b=calibratedBounds(mode,1,sc);}
    for(int k=0;k<2;k++){Orb*o=k?&mana:&life;orbScores[k]=rimScore(o->b);orbPct[k]=orbScores[k]>=42?estimate(o):-1;frameOK[k]=orbPct[k]>=0;orbBand[k]=frameOK[k]?band(o->b,100-thresholds[k],k):0;}
    if(mode==2)for(int k=0;k<2;k++)if(!frameOK[k])cancelOne(k);
    int mask=frameOK[0]|(frameOK[1]<<1);if(mask!=previousFrames){stamp();line(frameOK[0]?"Life orb rim and liquid boundary verified.":"Life orb rim or liquid boundary uncertain; life input paused.");line(frameOK[1]?"Mana orb rim and liquid boundary verified.":"Mana orb rim or liquid boundary uncertain; mana input paused.");previousFrames=mask;}

    
    if(mode==2&&!helperProcess&&(!bridgeAttempt||GetTickCount64()-bridgeAttempt>=10000)){
      bridgeAttempt=GetTickCount64();line("Controller HUD stable: starting optional ViGEm helper. Select virtual device in PoE2 if necessary.");
      if(!launchHelper()){line("Controller helper launch failed; controller input withheld until the bridge is available. Keyboard HUD remains supported.");closeHelper();xiFault=1;}
    }
    observeResponse();
    if(verifyState[0]!=1&&verifyState[1]!=1)calibrationStep();else calTrial=0;
    canRun=(mode==1||(nativeMode&&!xiFault&&ipc&&!LOAD(ipc->fault)))&&(frameOK[0]||frameOK[1])&&GetForegroundWindow()==game;
    if(canRun){if(!running)line("Monitoring: game foreground; see per-flask verification status.");check(&life);if(GetForegroundWindow()==game)check(&mana);}
   }else if(running)line("HUD transition: temporarily paused.");
  }
  if(GetTickCount64()-lastSample>=1500){lastSample=GetTickCount64();stamp();print("HUD edge confidence KBM/controller: ");num(hudScores[0]);print("/");num(hudScores[1]);print("; scale ");num(sc);print("%; life ");if(orbPct[0]<0)print("?");else num(orbPct[0]);print("%; mana ");if(orbPct[1]<0)print("?");else num(orbPct[1]);print("%; ");num(thresholds[0]);print("% life / ");num(thresholds[1]);print("% mana row colour count (of 13) ");num(orbBand[0]);print("/");num(orbBand[1]);print("; rim confidence L/M ");num(orbScores[0]);print("/");num(orbScores[1]);print("; output ");line(mode==2?(nativeMode?"merged XInput passthrough":"bridge unavailable"):mode==1?"keyboard":"waiting");if(mode==2&&ipc&&helperProcess){stamp();print("Bridge route source slot ");num(LOAD(ipc->source)+1);print(" -> virtual slot ");num(LOAD(ipc->target)+1);print("; ready ");num(LOAD(ipc->ready));print("; fault ");num(LOAD(ipc->fault));print("; last command/result ");num(LOAD(ipc->command));print("/");num(LOAD(ipc->result));U64 beat=LOAD(ipc->heartbeat),now=GetTickCount64();print("; helper heartbeat age ms ");num(beat&&now>=beat?(int)(now-beat):0);line("");}if(mode==2){stamp();print("Controller verification: life ");print(verifyLabel(0));print("; mana ");line(verifyLabel(1));}}
 }else{calTrial=0;cancelPending();clearSamples();candidate=consecutive=0;frameOK[0]=frameOK[1]=0;orbPct[0]=orbPct[1]=-1;if(active&&GetTickCount64()-lastSample>=1500){lastSample=GetTickCount64();stamp();line("Game active but screen capture unavailable.");}}
 running=canRun;updateOverlay(active,running);Sleep(100);
 }hideOverlay();closeOwnedMap();if(logWindow)DestroyWindow(logWindow);DestroyWindow(overlay);closeHelper();CloseHandle(singleton);releaseCapture();ExitProcess(0);}
