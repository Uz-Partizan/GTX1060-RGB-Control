/* SPDX-License-Identifier: GPL-2.0-or-later
 * GTX1060 RGB Control. Protocol reference: OpenRGB, Adam Honse.
 * See NOTICE.md and LICENSE in the distribution. */
typedef unsigned int U32;
typedef int S32;
typedef unsigned char U8;
typedef unsigned short U16;
typedef void * HANDLE;
#define IMPORT __declspec(dllimport)
IMPORT HANDLE __stdcall GetStdHandle(U32);
IMPORT int __stdcall WriteFile(HANDLE,const void*,U32,U32*,void*);
IMPORT HANDLE __stdcall LoadLibraryExW(const U16*,HANDLE,U32);
IMPORT void * __stdcall GetProcAddress(HANDLE,const char*);
IMPORT U32 __stdcall GetLastError(void);
IMPORT const U16* __stdcall GetCommandLineW(void);
IMPORT int __stdcall FreeLibrary(HANDLE);
IMPORT __declspec(noreturn) void __stdcall ExitProcess(U32);

typedef void * (__cdecl *Query)(U32);
typedef S32 (__cdecl *Simple)(void);
typedef S32 (__cdecl *EnumGpu)(void**,S32*);
typedef S32 (__cdecl *PciIds)(void*,U32*,U32*,U32*,U32*);
typedef S32 (__cdecl *GetName)(void*,char*);
typedef S32 (__cdecl *ErrText)(S32,char*);
typedef struct {
    U32 version, display_mask;
    U8 is_ddc, address;
    U8 *reg;
    U32 reg_size;
    U8 *data;
    U32 size, speed, speed_khz;
    U8 port;
    U32 port_set;
} I2CInfo;
_Static_assert(sizeof(void*)==8,"x64 only");
_Static_assert(sizeof(I2CInfo)==64,"NV_I2C_INFO_V3 size");
_Static_assert(__builtin_offsetof(I2CInfo,reg)==16,"reg offset");
_Static_assert(__builtin_offsetof(I2CInfo,data)==32,"data offset");
_Static_assert(__builtin_offsetof(I2CInfo,port)==52,"port offset");
_Static_assert(__builtin_offsetof(I2CInfo,port_set)==56,"port_set offset");
typedef S32 (__cdecl *ReadEx)(void*,I2CInfo*,U32*);
static char report[16384];
static U32 report_len;
static void put(const char *s) {while(*s && report_len+1<sizeof(report)) report[report_len++]=*s++;report[report_len]=0;}
static void hex(U32 x,U32 digits){char s[9];const char *h="0123456789ABCDEF";U32 i;for(i=0;i<digits;i++)s[digits-1-i]=h[(x>>(i*4))&15];s[digits]=0;put(s);}
static void dec(S32 x){char s[12];U32 u,i=0; if(x<0){put("-");u=0u-(U32)x;}else u=(U32)x;do{s[i++]=(char)('0'+u%10);u/=10;}while(u);while(i){char a[2];a[0]=s[--i];a[1]=0;put(a);}}
static void status(S32 r,ErrText e){char b[64];U32 i;for(i=0;i<64;i++)b[i]=0;dec(r);if(e&&e(r,b)==0){b[63]=0;put(" (");put(b);put(")");}put("\r\n");}
static void clear(void*p,U32 n){volatile U8 *b=(volatile U8*)p;while(n--)*b++=0;}
/* Mode 0: read only; mode 1: color; mode 2: explicit controller save.
 * Save packet from OpenRGB GigabyteRGBFusionGPUController.cpp/.h (GPL-2.0-or-later).
 * No mode, fan, clock or firmware update commands. */
static U32 scaled(U32 rgb,U32 pct){return (((((rgb>>16)&255)*pct+50)/100)<<16)|(((((rgb>>8)&255)*pct+50)/100)<<8)|(((rgb&255)*pct+50)/100);}
static U32 run(U32 mode,U32 rgb){
    HANDLE lib; Query q; Simple init,unload; EnumGpu enumerate; PciIds pci; GetName name; ErrText err; ReadEx read,write;
    void *gpus[64];S32 count=0,r;U32 matches=0;void* target=0;
    static const U16 dll[]={ 'n','v','a','p','i','6','4','.','d','l','l',0 };
    put("GTX1060 RGB Control v2.2 / Windows x64\r\nExperimental, exact PCI target: 10DE:1C02 1458:3742\r\n");
    if(mode>2){put("Invalid operation; no I2C attempted.\r\n");return 9;}
    if(mode==2){put("Requested: EXPERIMENTAL PERSISTENT RGB SAVE. Last applied RGB: #");hex(rgb,6);put("\r\n");}
    else if(mode==1){put("Requested RGB: #");hex(rgb,6);put("\r\n");}else put("Requested: READ ONLY.\r\n");
    put("No mode, fan, clock or firmware update commands.\r\n");
    lib=LoadLibraryExW(dll,0,0x800); /* LOAD_LIBRARY_SEARCH_SYSTEM32 */
    if(!lib){put("Cannot load system nvapi64.dll. Win32 error: ");dec((S32)GetLastError());put("\r\n");return 2;}
    q=(Query)GetProcAddress(lib,"nvapi_QueryInterface");
    if(!q){put("NvAPI query entry missing.\r\n");FreeLibrary(lib);return 2;}
    init=(Simple)q(0x0150E828);unload=(Simple)q(0xD22BDD7E);enumerate=(EnumGpu)q(0xE5AC921F);
    pci=(PciIds)q(0x2DDFB66E);name=(GetName)q(0x0CEEE8E9F);err=(ErrText)q(0x6C2D048C);read=(ReadEx)q(0x4D7B0709);
    if(!init||!enumerate||!pci||!read){put("Required NvAPI function unavailable; no I2C attempted.\r\n");FreeLibrary(lib);return 2;}
    r=init();put("NvAPI Initialize: ");status(r,0);if(r!=0){FreeLibrary(lib);return 2;}
    clear(gpus,sizeof(gpus));r=enumerate(gpus,&count);put("EnumPhysicalGPUs: ");status(r,err);
    if(r!=0||count<1||count>64){put("GPU enumeration failed; no I2C attempted.\r\n");if(unload)unload();FreeLibrary(lib);return 3;}
    put("GPU count: ");dec(count);put("\r\n");
    for(S32 i=0;i<count;i++){
        U32 dev=0,sub=0,rev=0,ext=0;char nm[64];clear(nm,64);
        put("GPU ");dec(i);put(": ");if(name&&name(gpus[i],nm)==0){nm[63]=0;put(nm);}put("\r\n");
        r=pci(gpus[i],&dev,&sub,&rev,&ext);put(" PCI identifiers: ");status(r,err);
        if(r!=0)continue;
        put(" PCI ");hex(dev&0xffff,4);put(":");hex(dev>>16,4);put(" ");hex(sub&0xffff,4);put(":");hex(sub>>16,4);put(" REV ");hex(rev,8);put("\r\n");
        if(dev==0x1C0210DEu&&sub==0x37421458u){target=gpus[i];matches++;}
    }
    if(matches!=1){put("Exact target not unique or absent; no I2C attempted.\r\n");if(unload)unload();FreeLibrary(lib);return 4;}
    put("Exact target verified. GPU I2C port 1, non-DDC, address 0x48.\r\n");
    I2CInfo t; U32 unknown=0; U8 b[16];
    clear(&t,sizeof(t)); clear(b,sizeof(b));
    t.version=(3u<<16)|sizeof(t); t.address=0x90; t.data=b; t.size=1;
    t.speed=0xffff; t.port=1; t.port_set=1;
    r=read(target,&t,&unknown);
    put("Preflight read: ");status(r,err);put("Returned length: ");dec((S32)t.size);put("\r\n");
    U32 result=0;
    if(r!=0||t.size!=1){put("Read failed; no write attempted.\r\n");result=5;goto finish;}
    put("Read byte: 0x");hex(b[0],2);put("\r\n");
    if(mode==0){
        for(U32 sample=2;sample<=3;sample++){
            clear(&t,sizeof(t));clear(b,sizeof(b));unknown=0;
            t.version=(3u<<16)|sizeof(t);t.address=0x90;t.data=b;t.size=1;
            t.speed=0xffff;t.port=1;t.port_set=1;
            r=read(target,&t,&unknown);
            put("Read sample ");dec((S32)sample);put(": ");status(r,err);
            if(r!=0||t.size!=1){put("Read failed; stopped. No write attempted.\r\n");result=5;goto finish;}
            put("Read byte: 0x");hex(b[0],2);put("\r\n");
        }
        put("Read only complete; no write attempted. Values are not a controller signature.\r\n");goto finish;
    }
    /* The bare read is not a signature. The exact PCI target and address were
       verified on actual hardware with both color and persistent save packets.
       A successful read with any byte is sufficient for volatile RGB writes.
       For explicit persistence retain the conservative observed zero/last-byte
       check after a successful manual application in the same process. */
    if(mode==2 && b[0]!=0 && b[0]!=(U8)rgb){
        put("Safety stop: save read differs from zero and last RGB byte. No write attempted.\r\n");result=6;goto finish;
    }
    if(mode==1)put("Read value is informational, not a signature; exact verified target and successful read required.\r\n");
    else put("Save preflight: zero or last RGB byte; not a controller signature.\r\n");
    write=(ReadEx)q(0x283AC65A);
    if(!write){put("NvAPI write interface unavailable; no write attempted.\r\n");result=7;goto finish;}
    U8 packet[4]={0x40,(U8)(rgb>>16),(U8)(rgb>>8),(U8)rgb};
    if(mode==2){packet[0]=0xAA;packet[1]=packet[2]=packet[3]=0;}
    put(mode==2?"Experimental save packet AA 00 00 00; one SMBus byte per transaction.\r\n":"Experimental color packet only; one SMBus byte per transaction.\r\n");
    for(U32 i=0;i<4;i++){
        clear(&t,sizeof(t));clear(b,sizeof(b));unknown=0;b[0]=packet[i];
        t.version=(3u<<16)|sizeof(t);t.address=0x90;t.data=b;t.size=1;
        t.speed=0xffff;t.port=1;t.port_set=1;
        put("Write byte ");dec((S32)(i+1));put("/4: 0x");hex(b[0],2);put(" -> ");
        r=write(target,&t,&unknown);status(r,err);
        if(r!=0||t.size!=1){put("Transfer failed or length changed. Stopped, no retry. Packet may be partial.\r\n");result=8;goto finish;}
    }
    if(mode==2)put("Four save transfers accepted by NvAPI. Persistence NOT verified.\r\nDo not repeat automatically. Check color after reboot and power cycle with auto-apply disabled.\r\n");
    else put("Four transfers accepted by NvAPI. This is NOT proof the color changed.\r\nCheck logo visually and FAN STOP behavior. No explicit save requested.\r\n");
finish:
    if(unload)unload();FreeLibrary(lib);return result;
}

#ifndef UNIT_TEST
/* Native Win32 UI. No arguments are parsed; only explicit button clicks can request writes. */
typedef __INT64_TYPE__ I64;
typedef __UINT64_TYPE__ U64;
typedef I64 LRESULT;
typedef U64 WPARAM;
typedef I64 LPARAM;
typedef HANDLE HWND;
typedef LRESULT (__stdcall *WNDPROC)(HWND,U32,WPARAM,LPARAM);
typedef struct {U32 cbSize,style;WNDPROC proc;int clsExtra,wndExtra;HANDLE instance,icon,cursor,background;const U16 *menu,*name;HANDLE smallIcon;} WNDCLASSEXW;
typedef struct {long x,y;} POINT;
typedef struct {HWND hwnd;U32 message;WPARAM wParam;LPARAM lParam;U32 time;POINT pt;U32 lPrivate;} MSG;
IMPORT HANDLE __stdcall GetModuleHandleW(const U16*);
IMPORT U32 __stdcall GetEnvironmentVariableW(const U16*,U16*,U32);
IMPORT HANDLE __stdcall CreateFileW(const U16*,U32,U32,void*,U32,U32,HANDLE);
IMPORT int __stdcall CloseHandle(HANDLE);
IMPORT unsigned short __stdcall RegisterClassExW(const WNDCLASSEXW*);
IMPORT HWND __stdcall CreateWindowExW(U32,const U16*,const U16*,U32,int,int,int,int,HWND,HANDLE,HANDLE,void*);
IMPORT LRESULT __stdcall DefWindowProcW(HWND,U32,WPARAM,LPARAM);
IMPORT int __stdcall DestroyWindow(HWND);
IMPORT void __stdcall PostQuitMessage(int);
IMPORT int __stdcall ShowWindow(HWND,int);
IMPORT int __stdcall UpdateWindow(HWND);
IMPORT int __stdcall GetMessageW(MSG*,HWND,U32,U32);
IMPORT int __stdcall TranslateMessage(const MSG*);
IMPORT LRESULT __stdcall DispatchMessageW(const MSG*);
IMPORT LRESULT __stdcall SendMessageW(HWND,U32,WPARAM,LPARAM);
IMPORT int __stdcall SetWindowTextW(HWND,const U16*);
IMPORT int __stdcall SetWindowTextA(HWND,const char*);
IMPORT int __stdcall EnableWindow(HWND,int);
IMPORT int __stdcall MessageBoxW(HWND,const U16*,const U16*,U32);
IMPORT HANDLE __stdcall LoadCursorW(HANDLE,const U16*);
IMPORT HANDLE __stdcall GetStockObject(int);
IMPORT int __stdcall SetProcessDPIAware(void);
IMPORT U32 __stdcall GetModuleFileNameW(HANDLE,U16*,U32);
IMPORT U32 __stdcall GetPrivateProfileIntW(const U16*,const U16*,int,const U16*);
IMPORT U32 __stdcall GetPrivateProfileStringW(const U16*,const U16*,const U16*,U16*,U32,const U16*);
IMPORT int __stdcall WritePrivateProfileStringW(const U16*,const U16*,const U16*,const U16*);
IMPORT int __stdcall GetWindowTextW(HWND,U16*,int);
IMPORT HANDLE __stdcall CreateMutexW(void*,int,const U16*);
IMPORT void __stdcall Sleep(U32);
IMPORT long __stdcall RegOpenKeyExW(HANDLE,const U16*,U32,U32,HANDLE*);
IMPORT long __stdcall RegSetValueExW(HANDLE,const U16*,U32,U32,const U8*,U32);
IMPORT long __stdcall RegDeleteValueW(HANDLE,const U16*);
IMPORT long __stdcall RegCloseKey(HANDLE);
typedef struct {U32 size,icc;} ICC;
IMPORT int __stdcall InitCommonControlsEx(const ICC*);
typedef struct {U32 size; HWND owner; HANDLE inst; U32 rgb; U32 *custom; U32 flags; LPARAM data; void* hook; const U16 *templ;} CC;
IMPORT int __stdcall ChooseColorW(CC*);
typedef struct {long left,top,right,bottom;} RECT;
typedef struct {HANDLE dc;int erase;RECT rect;int restore,inc;U8 reserved[32];} PAINTSTRUCT;
typedef struct {U32 type,id,item,action,flags;HWND hwnd;HANDLE dc;RECT rect;U64 data;} DRAWITEM;
IMPORT HANDLE __stdcall CreateSolidBrush(U32);
IMPORT HANDLE __stdcall CreatePen(int,int,U32);
IMPORT HANDLE __stdcall SelectObject(HANDLE,HANDLE);
IMPORT int __stdcall DeleteObject(HANDLE);
IMPORT int __stdcall RoundRect(HANDLE,int,int,int,int,int,int);
IMPORT U32 __stdcall SetTextColor(HANDLE,U32);
IMPORT U32 __stdcall SetBkColor(HANDLE,U32);
IMPORT int __stdcall SetBkMode(HANDLE,int);
IMPORT HANDLE __stdcall CreateFontW(int,int,int,int,int,U32,U32,U32,U32,U32,U32,U32,U32,const U16*);
IMPORT int __stdcall FillRect(HANDLE,const RECT*,HANDLE);
IMPORT int __stdcall DrawTextW(HANDLE,const U16*,int,RECT*,U32);
IMPORT HANDLE __stdcall BeginPaint(HWND,PAINTSTRUCT*);
IMPORT int __stdcall EndPaint(HWND,const PAINTSTRUCT*);
IMPORT int __stdcall InvalidateRect(HWND,const RECT*,int);
IMPORT int __stdcall DrawFocusRect(HANDLE,const RECT*);
IMPORT HANDLE __stdcall LoadIconW(HANDLE,const U16*);
IMPORT int __stdcall IsDialogMessageW(HWND,MSG*);
IMPORT HWND __stdcall SetFocus(HWND);
IMPORT U16 __stdcall GetUserDefaultUILanguage(void);
static HANDLE instance,font,bigfont,swatchfont,logfont,bgbrush,editbrush;
static HWND root;
static int russian=1, settings_view=0;
static const U16* T(const U16*ru,const U16*en){return russian?ru:en;}
static U32 C(U32 rgb){return ((rgb&255)<<16)|(rgb&0xff00)|(rgb>>16);}
static void redraw(void){if(root)InvalidateRect(root,0,1);}

static HWND logbox,state,diag,apply,off,hexbox,track,level,save,autochk,choose,hw_save;
static U16 ini[1024],reportpath[1024];
static const U16 *title=L"GTX1060 RGB Control v2.2";
static const U16 *section=L"RGB";
static const U16 *runkey=L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
static const U16 *runname=L"GTX1060_RGB_Control";
static U32 current=0xffffff,last_rgb=0,last_saved_rgb=0;static int last_ok=0,locked=0,save_attempted=0,saved_ok=0;
static U32 custom[16];
static U32 len(const U16*s){U32 n=0;while(s[n])n++;return n;}
static void append(U16 *d,const U16*s){d+=len(d);while((*d++=*s++));}
static void hexw(U32 n,U16*s){const U16*h=L"0123456789ABCDEF";for(int i=5;i>=0;i--){s[i]=h[n&15];n>>=4;}s[6]=0;}
static void numw(U32 n,U16*s){U16 b[12];int i=0;do{b[i++]=L'0'+n%10;n/=10;}while(n);int j=0;while(i)s[j++]=b[--i];s[j]=0;}
static int parsehex(const U16*s,U32*r){U32 v=0;if(*s==L'#')s++;for(int i=0;i<6;i++){U32 c=*s++;if(c>=L'0'&&c<=L'9')c-=L'0';else if(c>=L'A'&&c<=L'F')c=c-L'A'+10;else if(c>=L'a'&&c<=L'f')c=c-L'a'+10;else return 0;v=(v<<4)|c;}if(*s)return 0;*r=v;return 1;}
static HWND child(HWND parent,const U16* cls,const U16* text,U32 style,int x,int y,int w,int h,int id){HWND c=CreateWindowExW(0,cls,text,0x50000000u|style,x,y,w,h,parent,(HANDLE)(U64)id,instance,0);if(c)SendMessageW(c,0x30,(WPARAM)font,1);return c;}
static int paths(void){U32 n=GetEnvironmentVariableW(L"USERPROFILE",ini,950);if(!n||n>=950)return 0;for(U32 i=0;i<=n;i++)reportpath[i]=ini[i];append(ini,L"\\GTX1060_RGB_profile.ini");append(reportpath,L"\\GTX1060_RGB_v22_report.txt");return 1;}
static int save_report(void){if(!reportpath[0])return 0;HANDLE f=CreateFileW(reportpath,0x40000000u,1,0,2,0x80,0);U32 w=0;if(f==(HANDLE)-1)return 0;int ok=WriteFile(f,report,report_len,&w,0)&&w==report_len;CloseHandle(f);return ok;}
static int registry(int enable){HANDLE k;long r=RegOpenKeyExW((HANDLE)(I64)(S32)0x80000001u,runkey,0,2,&k);if(r)return 0;if(enable){U16 cmd[1024];cmd[0]=L'"';U32 n=GetModuleFileNameW(0,cmd+1,960);if(!n||n>=960){RegCloseKey(k);return 0;}append(cmd,L"\" --apply-profile");r=RegSetValueExW(k,runname,0,1,(U8*)cmd,(len(cmd)+1)*2);}else{r=RegDeleteValueW(k,runname);if(r==2)r=0;}RegCloseKey(k);return r==0;}
static int load_profile(U32 *rgb,U32 *pct){U16 b[32];if(!ini[0])return 0;GetPrivateProfileStringW(section,L"Color",L"FFFFFF",b,32,ini);if(!parsehex(b,rgb))return 0;*pct=GetPrivateProfileIntW(section,L"Brightness",60,ini);return *pct<=100;}
static int auto_enabled(void){return ini[0]&&GetPrivateProfileIntW(section,L"Auto",0,ini)==1;}
static void set_color(U32 rgb){U16 b[7];current=rgb;hexw(rgb,b);SetWindowTextW(hexbox,b);redraw();}
static U32 pct(void){return (U32)SendMessageW(track,0x400,0,0);}
static void update_level(void){U16 b[16];numw(pct(),b);append(b,L" %");SetWindowTextW(level,b);redraw();}
static int selected(HWND h,U32 *rgb){U16 b[32];GetWindowTextW(hexbox,b,32);if(!parsehex(b,rgb)){MessageBoxW(h,T(L"Введите шесть шестнадцатеричных цифр, например FFFFFF.",L"Enter six hexadecimal digits, e.g. FFFFFF."),title,0x30);return 0;}current=*rgb;return 1;}
static U32 execute(U32 mode,U32 rgb){report_len=0;report[0]=0;U32 rc=run(mode,rgb);put("Process result: ");dec((S32)rc);put("\r\n");save_report();return rc;}
static void action(HWND h,U32 mode,int turnoff){U32 rgb=0;if(mode){if(locked)return;if(!turnoff){if(!selected(h,&rgb))return;rgb=scaled(rgb,pct());}}
EnableWindow(diag,0);EnableWindow(apply,0);EnableWindow(off,0);EnableWindow(hw_save,0);SetWindowTextW(state,T(L"Запрос к видеокарте...",L"Sending request..."));UpdateWindow(h);U32 rc=execute(mode,rgb);SetWindowTextA(logbox,report);EnableWindow(diag,1);
if(mode){last_ok=rc==0;last_rgb=rgb;if(rc==0){if(turnoff)set_color(0);if(saved_ok&&rgb!=last_saved_rgb)save_attempted=0;}if(rc==8)locked=1;}
EnableWindow(apply,!locked);EnableWindow(off,!locked);EnableWindow(hw_save,last_ok&&!locked&&!save_attempted&&(!saved_ok||last_rgb!=last_saved_rgb));SetWindowTextW(state,rc==0?(mode?T(L"Команда цвета принята.",L"Color command accepted."):T(L"Диагностика завершена. Записи не было.",L"Diagnostics complete. No writes.")):(rc==6?T(L"Неожиданный ответ: защитная остановка, записи не было.",L"Unexpected response. No write performed."):rc==8?T(L"Ошибка передачи: не повторять до перезагрузки ПК.",L"Transfer error. Restart PC before retrying."):T(L"Операция остановлена. Смотрите отчёт.",L"Operation stopped. See diagnostics.")));if(rc==8){if(ini[0])WritePrivateProfileStringW(section,L"Auto",L"0",ini);registry(0);SendMessageW(autochk,0xf1,0,0);}}
static void save_profile(HWND h){U32 rgb,p=pct();if(!selected(h,&rgb)||!ini[0])return;int aut=(SendMessageW(autochk,0xf0,0,0)==1);if(aut&&(locked||!last_ok||last_rgb!=scaled(rgb,p))){MessageBoxW(h,T(L"Для автоприменения сначала примените выбранный цвет вручную и проверьте его.",L"Apply and verify the color manually before enabling auto-apply."),title,0x30);return;}if(aut&&MessageBoxW(h,T(L"Цвет визуально правильный и FAN STOP работает? При входе Windows будет один раз применяться этот RGB-профиль. Если не уверены, нажмите Нет.",L"Color correct and FAN STOP working? Apply this profile once at Windows sign-in?"),title,0x134)!=6)return;
U16 b[16],q[16];hexw(rgb,b);numw(p,q);
/* Disable first, so an incomplete profile never enables a new startup action. */
if(!WritePrivateProfileStringW(section,L"Auto",L"0",ini)||!registry(0)){MessageBoxW(h,T(L"Не удалось отключить прежний автозапуск. Профиль не изменён.",L"Could not disable previous auto-start. Profile unchanged."),title,0x30);return;}
int ok=WritePrivateProfileStringW(section,L"Color",b,ini)&&WritePrivateProfileStringW(section,L"Brightness",q,ini);
if(ok&&aut){ok=registry(1)&&WritePrivateProfileStringW(section,L"Auto",L"1",ini);if(!ok)registry(0);}SetWindowTextW(state,ok?(aut?T(L"Профиль сохранён. Автоприменение включено.",L"Profile saved. Auto-apply enabled."):T(L"Профиль сохранён. Автоприменение выключено.",L"Profile saved. Auto-apply disabled.")):T(L"Не удалось полностью сохранить настройки.",L"Could not fully save settings."));if(!ok)MessageBoxW(h,T(L"Ошибка сохранения профиля или автозапуска.",L"Profile or auto-start error."),title,0x30);}
static void disable_auto(HWND h){(void)h;int a=ini[0]&&WritePrivateProfileStringW(section,L"Auto",L"0",ini);int b=registry(0);SendMessageW(autochk,0xf1,0,0);SetWindowTextW(state,a&&b?T(L"Автоприменение выключено.",L"Auto-apply disabled."):T(L"Не удалось полностью удалить автозапуск.",L"Could not fully remove auto-start."));}
static void save_hardware(HWND h){
    U32 rgb=0;
    if(locked||save_attempted||!last_ok||(saved_ok&&last_rgb==last_saved_rgb))return;
    if(!selected(h,&rgb)||scaled(rgb,pct())!=last_rgb){MessageBoxW(h,T(L"Сначала примените выбранный цвет и яркость вручную.",L"Apply the selected color and brightness first."),title,0x30);return;}
    if(MessageBoxW(h,T(L"Цвет правильный и FAN STOP работает? Сохранить цвет в памяти RGB-контроллера и отключить автозапуск? Сохраняйте только окончательный цвет.",L"Color correct and FAN STOP working? Save to RGB controller memory and disable Windows auto-apply? Save only the final color."),title,0x134)!=6)return;
    if(!ini[0]||!WritePrivateProfileStringW(section,L"Auto",L"0",ini)||!registry(0)){
        MessageBoxW(h,T(L"Не удалось отключить автозапуск. Команда сохранения не отправлена.",L"Could not disable auto-start. No save command sent."),title,0x30);return;
    }
    SendMessageW(autochk,0xf1,0,0);
    save_attempted=1; last_ok=0;
    EnableWindow(diag,0);EnableWindow(apply,0);EnableWindow(off,0);EnableWindow(hw_save,0);
    SetWindowTextW(state,T(L"Экспериментальное сохранение в контроллере...",L"Saving to RGB controller..."));UpdateWindow(h);
    U32 rc=execute(2,last_rgb);SetWindowTextA(logbox,report);
    /* A successful save does not prevent subsequent volatile RGB changes.
       A different successful manual color can be saved explicitly. A failed
       save still locks writes in this process; never retry a partial packet. */
    if(rc==0){saved_ok=1;last_saved_rgb=last_rgb;}else locked=1;
    EnableWindow(diag,1);EnableWindow(apply,!locked);EnableWindow(off,!locked);
    SetWindowTextW(state,rc==0?T(L"Сохранение принято. Проверьте после перезагрузки.",L"Save accepted. Verify after restart."):T(L"Сохранение не подтверждено. Не повторяйте до перезагрузки.",L"Save not confirmed. Restart PC before retrying."));
    MessageBoxW(h,rc==0?T(L"Сохранение принято. Для проверки перезагрузите ПК. Можно продолжить менять цвет.",L"Save accepted. Restart to verify. You can continue changing colors."):T(L"Операция остановлена. Проверьте отчёт. Не повторяйте запись до перезагрузки ПК.",L"Operation stopped. See report. Restart PC before retrying."),title,rc==0?0x40:0x30);
}
static const U32 palette[]={0xffffff,0xff0000,0x00ff00,0x0000ff,0x00ffff,0xffaa00,0xaa00ff,0xff55aa};
static const U16 *ru_colors[]={L"Белый",L"Красный",L"Зелёный",L"Синий",L"Голубой",L"Янтарный",L"Фиолетовый",L"Розовый"};
static const U16 *en_colors[]={L"White",L"Red",L"Green",L"Blue",L"Cyan",L"Amber",L"Purple",L"Pink"};
typedef struct {HWND h;const U16 *ru,*en;int page;} CONTROL;
static CONTROL controls[48];static int ncontrols;
static HWND ui(HWND h,const U16*cls,const U16*ru,const U16*en,U32 style,int x,int y,int w,int ht,int id,int page){
 HWND a=child(h,cls,T(ru,en),style,x,y,w,ht,id);if(a&&ncontrols<48){controls[ncontrols++]=(CONTROL){a,ru,en,page};}return a;
}
static HWND btn(HWND h,const U16*ru,const U16*en,int x,int y,int w,int ht,int id,int page){return ui(h,L"BUTTON",ru,en,0x1000B,x,y,w,ht,id,page);}
static void show_page(void){for(int i=0;i<ncontrols;i++)if(controls[i].page>=0)ShowWindow(controls[i].h,controls[i].page==settings_view?5:0);redraw();}
static void lang(void){russian=!russian;if(ini[0])WritePrivateProfileStringW(section,L"Language",russian?L"1":L"0",ini);for(int i=0;i<ncontrols;i++)if(controls[i].ru)SetWindowTextW(controls[i].h,T(controls[i].ru,controls[i].en));SetWindowTextW(state,locked?T(L"Ошибка. Перезагрузите ПК.",L"Error. Restart PC."):T(L"Готово",L"Ready"));redraw();}
/* Voluntary support: opens only the fixed public author URL on an explicit click. */
static void open_support(HWND h){
 HANDLE shell=LoadLibraryExW(L"shell32.dll",0,0x800);
 typedef HANDLE (__stdcall *ShellOpen)(HWND,const U16*,const U16*,const U16*,const U16*,int);
 ShellOpen open=shell?(ShellOpen)GetProcAddress(shell,"ShellExecuteW"):0;
 HANDLE r=open?open(h,L"open",L"https://boosty.to/partizan",0,0,1):0;
 if((U64)r<=32)MessageBoxW(h,T(L"Откройте в браузере: https://boosty.to/partizan",L"Open in your browser: https://boosty.to/partizan"),title,0x30);
 if(shell)FreeLibrary(shell);
}
static void rounded(HANDLE dc,RECT r,U32 bg,U32 edge,int radius){HANDLE b=CreateSolidBrush(C(bg)),p=CreatePen(0,1,C(edge));HANDLE ob=SelectObject(dc,b),op=SelectObject(dc,p);RoundRect(dc,r.left,r.top,r.right,r.bottom,radius,radius);SelectObject(dc,ob);SelectObject(dc,op);DeleteObject(b);DeleteObject(p);}
static void txt(HANDLE dc,RECT r,const U16*s,U32 color,HANDLE f,U32 flags){HANDLE old=SelectObject(dc,f);SetBkMode(dc,1);SetTextColor(dc,C(color));DrawTextW(dc,s,-1,&r,flags|0x800);SelectObject(dc,old);}
static int draw_button(DRAWITEM*d){RECT r=d->rect;U32 id=d->id,fill=0x293343,edge=0x364358,fg=0xe7edf7;int disabled=d->flags&4;
 if(id==122){fill=0x242832;edge=0x70515e;fg=0xf0a0b5;}else if(id==102){fill=0x376adb;edge=fill;}else if(id==108){fill=0x19795d;edge=fill;}
 if(id>=200&&id<208){U32 v=palette[id-200];fill=v;edge=current==v?0xffffff:0x4a5260;fg=(id==201||id==203||id==206)?0xffffff:0x080b10; if(id==201)fill=0xc71926;}
 if(disabled){fill=0x252b35;edge=0x333a47;fg=0x7d8898;}else if(d->flags&1){edge=0xffffff;}
 FillRect(d->dc,&r,bgbrush);r.left+=1;r.top+=1;r.right-=1;r.bottom-=1;rounded(d->dc,r,fill,edge,13);
 U16 label[96];GetWindowTextW(d->hwnd,label,96);txt(d->dc,r,label,fg,(id>=200&&id<208)?swatchfont:font,0x25);
 if((d->flags&0x10)&&!disabled){r.left+=4;r.top+=4;r.right-=4;r.bottom-=4;DrawFocusRect(d->dc,&r);}return 1;
}
static void paint(HWND h){PAINTSTRUCT ps;HANDLE dc=BeginPaint(h,&ps);if(!settings_view){
 RECT r={20,80,536,205};rounded(dc,r,0x1b222e,0x303e50,22);
 txt(dc,(RECT){35,90,520,113},T(L"ПРЕДПРОСМОТР",L"LIGHTING PREVIEW"),0x91a5bd,font,0);
 U32 v=scaled(current,pct()),glow=v; /* preview only; no hardware access */
 RECT pcb={50,115,507,123};rounded(dc,pcb,0x34443e,0x607369,3);
 RECT body={44,120,512,185};rounded(dc,body,0x202630,0x536173,10);
 rounded(dc,(RECT){48,124,508,128},0x3b4551,0x3b4551,3);
 rounded(dc,(RECT){49,178,507,182},0x151a22,0x151a22,3);
 U32 halo=scaled(v,25);
 txt(dc,(RECT){59,129,331,176},L"GIGABYTE",halo,bigfont,0x25);
 txt(dc,(RECT){61,131,333,178},L"GIGABYTE",halo,bigfont,0x25);
 for(int i=0;i<10;i++){RECT rib={450+i*5,130,452+i*5,174};rounded(dc,rib,0x46505d,0x46505d,1);}
 txt(dc,(RECT){60,130,332,177},L"GIGABYTE",glow,bigfont,0x25);
 txt(dc,(RECT){336,128,443,153},L"FAN",glow,font,0x25);
 txt(dc,(RECT){336,151,443,176},L"STOP",glow,font,0x25);
 }EndPaint(h,&ps);}
static LRESULT __stdcall window_proc(HWND h,U32 msg,WPARAM wp,LPARAM lp){switch(msg){case 1:{root=h;
 HWND hdr=ui(h,L"STATIC",L"GTX1060 RGB Control",L"GTX1060 RGB Control",0,20,12,355,34,0,-1);SendMessageW(hdr,0x30,(WPARAM)bigfont,1);
 ui(h,L"STATIC",L"Gigabyte GTX 1060 D5 3G  •  v2.2",L"Gigabyte GTX 1060 D5 3G  •  v2.2",0,21,48,515,25,0,-1);
 btn(h,L"RU  →  EN",L"EN  →  RU",426,14,110,32,109,-1);
 ui(h,L"STATIC",L"Цвет подсветки",L"Lighting color",0,20,218,300,24,0,0);
 for(int i=0;i<8;i++)btn(h,ru_colors[i],en_colors[i],20+(i%4)*130,246+(i/4)*39,126,34,200+i,0);
 ui(h,L"STATIC",L"HEX",L"HEX",0,20,330,42,24,0,0);
 hexbox=child(h,L"EDIT",L"FFFFFF",0x00810080,69,327,134,30,110);controls[ncontrols++]=(CONTROL){hexbox,0,0,0};SendMessageW(hexbox,0xc5,7,0);
 choose=btn(h,L"Палитра…",L"Color picker…",215,324,321,35,105,0);
 ui(h,L"STATIC",L"Яркость",L"Brightness",0,20,378,108,24,0,0);
 track=child(h,L"msctls_trackbar32",L"",0x10010,137,368,328,39,111);controls[ncontrols++]=(CONTROL){track,0,0,0};level=child(h,L"STATIC",L"60 %",0,475,378,61,25,0);controls[ncontrols++]=(CONTROL){level,0,0,0};SendMessageW(track,0x406,1,100<<16);SendMessageW(track,0x405,1,60);
 apply=btn(h,L"Применить",L"Apply",20,420,253,43,102,0);hw_save=btn(h,L"Сохранить в видеокарте",L"Save to GPU",283,420,253,43,108,0);EnableWindow(hw_save,0);
 off=btn(h,L"Выключить свет",L"Turn off",20,474,253,36,103,0);btn(h,L"Настройки",L"Settings",283,474,253,36,120,0);
 // Settings replaces main controls, never changes hardware by opening.
 ui(h,L"STATIC",L"Настройки и диагностика",L"Settings & diagnostics",0,20,86,400,26,0,1);
 autochk=child(h,L"BUTTON",L"",0x10003,20,122,24,25,112);controls[ncontrols++]=(CONTROL){autochk,0,0,1};
 ui(h,L"STATIC",L"Автоприменение при входе Windows",L"Apply at Windows sign-in",0,48,124,485,23,0,1);
 save=btn(h,L"Сохранить профиль",L"Save profile",20,159,253,36,106,1);btn(h,L"Откл. автозапуск",L"Disable auto-start",283,159,253,36,107,1);
 diag=btn(h,L"Диагностика",L"Diagnostics",20,207,253,36,101,1);btn(h,L"Назад",L"Back",283,207,253,36,121,1);
 logbox=child(h,L"EDIT",L"",0x00A10844,20,255,516,228,104);controls[ncontrols++]=(CONTROL){logbox,0,0,1};SendMessageW(logbox,0x30,(WPARAM)logfont,1);
 ui(h,L"STATIC",L"Отчёт: GTX1060_RGB_v22_report.txt",L"Report: GTX1060_RGB_v22_report.txt",0,20,489,516,23,0,1);
 state=child(h,L"STATIC",T(L"Готово",L"Ready"),0,20,522,516,36,0);
 ui(h,L"STATIC",L"Бесплатное ПО с открытым кодом",L"Free & open source",0,20,568,285,24,0,-1);
 btn(h,L"Поддержать автора",L"Support the author",315,560,221,35,122,-1);
 U32 c=0xffffff,p=60;if(!load_profile(&c,&p)){c=0xffffff;p=60;}set_color(c);SendMessageW(track,0x405,1,p);update_level();SendMessageW(autochk,0xf1,auto_enabled(),0);show_page();return 0;}
 case 0xF:paint(h);return 0;
 case 0x2B:return draw_button((DRAWITEM*)lp);
 case 0x133:case 0x138:case 0x135:{HANDLE dc=(HANDLE)wp;SetTextColor(dc,C(0xe1e8f2));if((HWND)lp==hexbox||(HWND)lp==logbox){SetBkColor(dc,C(0x242b37));return (LRESULT)editbrush;}SetBkColor(dc,C(0x11151d));return (LRESULT)bgbrush;}
 case 0x114:if((HWND)lp==track)update_level();return 0;
 case 0x111:{U32 id=wp&0xffff;if(id==110&&(wp>>16)==0x300){U16 b[32];U32 v;GetWindowTextW(hexbox,b,32);if(parsehex(b,&v)){current=v;redraw();for(int i=0;i<ncontrols;i++)if(controls[i].page==0)InvalidateRect(controls[i].h,0,1);}return 0;}
 if((wp>>16)==0){if(id>=200&&id<208){set_color(palette[id-200]);return 0;}switch(id){case 101:action(h,0,0);return 0;case 102:action(h,1,0);return 0;case 103:action(h,1,1);return 0;case 105:{U32 rgb;if(!selected(h,&rgb))return 0;CC cc;clear(&cc,sizeof(cc));cc.size=sizeof(cc);cc.owner=h;cc.rgb=C(rgb);cc.custom=custom;cc.flags=3;if(ChooseColorW(&cc))set_color(C(cc.rgb));return 0;}case 106:save_profile(h);return 0;case 107:disable_auto(h);return 0;case 108:save_hardware(h);return 0;case 109:lang();return 0;case 120:settings_view=1;show_page();SetFocus(diag);return 0;case 121:settings_view=0;show_page();SetFocus(hexbox);return 0;case 122:open_support(h);return 0;}}break;}
 case 2:PostQuitMessage(0);return 0;}return DefWindowProcW(h,msg,wp,lp);}
static int is_auto(void){const U16*s=GetCommandLineW();if(*s==L'"'){s++;while(*s&&*s!=L'"')s++;if(*s)s++;}else while(*s&&*s!=L' ')s++;while(*s==L' ')s++;const U16*t=L"--apply-profile";while(*s&&*s==*t){s++;t++;}while(*s==L' '||*s==L'\t')s++;return !*s&&!*t;}
void mainCRTStartup(void){HANDLE mutex=CreateMutexW(0,0,L"Local\\GTX1060_RGB_Control_v10");U32 e=GetLastError();if(!mutex||e==183)ExitProcess(13);paths();russian=ini[0]?GetPrivateProfileIntW(section,L"Language",(GetUserDefaultUILanguage()&0x3ff)==0x19,ini)==1:(GetUserDefaultUILanguage()&0x3ff)==0x19;if(is_auto()){U32 rgb,p; if(!auto_enabled()||!load_profile(&rgb,&p))ExitProcess(0);Sleep(5000);U32 rc=execute(1,scaled(rgb,p));if(rc){WritePrivateProfileStringW(section,L"Auto",L"0",ini);registry(0);}ExitProcess(rc);}ICC ic={sizeof(ICC),4};InitCommonControlsEx(&ic);
WNDCLASSEXW wc;clear(&wc,sizeof(wc));instance=GetModuleHandleW(0);font=CreateFontW(-16,0,0,0,400,0,0,0,1,0,0,5,0,L"Segoe UI");swatchfont=CreateFontW(-16,0,0,0,600,0,0,0,1,0,0,5,0,L"Segoe UI");bigfont=CreateFontW(-25,0,0,0,600,0,0,0,1,0,0,5,0,L"Segoe UI");logfont=CreateFontW(-13,0,0,0,400,0,0,0,1,0,0,5,0,L"Consolas");bgbrush=CreateSolidBrush(C(0x11151d));editbrush=CreateSolidBrush(C(0x242b37));wc.cbSize=sizeof(wc);wc.proc=window_proc;wc.instance=instance;wc.cursor=LoadCursorW(0,(const U16*)32512);wc.background=bgbrush;wc.icon=LoadIconW(instance,(const U16*)101);wc.smallIcon=wc.icon;wc.name=L"GTX1060RGB22Window";if(!RegisterClassExW(&wc))ExitProcess(10);HWND h=CreateWindowExW(0,wc.name,title,0x00CA0000u,(int)0x80000000u,(int)0x80000000u,576,650,0,0,instance,0);if(!h)ExitProcess(11);HANDLE dwm=LoadLibraryExW(L"dwmapi.dll",0,0x800);if(dwm){typedef long (__stdcall *DwmAttr)(HWND,U32,const void*,U32);DwmAttr attr=(DwmAttr)GetProcAddress(dwm,"DwmSetWindowAttribute");int on=1;if(attr&&attr(h,20,&on,4)!=0)attr(h,19,&on,4);FreeLibrary(dwm);}ShowWindow(h,5);UpdateWindow(h);MSG m;int r;while((r=GetMessageW(&m,0,0,0))>0){if(!IsDialogMessageW(h,&m)){TranslateMessage(&m);DispatchMessageW(&m);}}ExitProcess(r<0?12:0);}
#endif
