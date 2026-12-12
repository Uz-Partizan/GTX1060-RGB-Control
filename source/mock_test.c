#define UNIT_TEST
#define __declspec(x)
#define __stdcall
#define __cdecl
#include "GTX1060_RGB_v22.c"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static int reads,writes,scenario,mode_test,queries; static U32 test_rgb; static U8 device_byte; static U32 saved_rgb; static int unused_dummy;
HANDLE GetStdHandle(U32 a){return (void*)1;}
int WriteFile(HANDLE h,const void*p,U32 n,U32*w,void*o){*w=fwrite(p,1,n,stdout);return 1;}
static S32 mockSimple(void){return 0;}
static S32 mockEnum(void**g,S32*n){*n=1;g[0]=(void*)2;return 0;}
static S32 mockIds(void*g,U32*d,U32*s,U32*r,U32*e){*d=0x1C0210DE;*s=scenario==1?0x12341458:0x37421458;return 0;}
static S32 mockName(void*g,char*n){strcpy(n,"mock GTX 1060");return 0;}
static S32 mockError(S32 r,char*n){strcpy(n,r?"MOCK_ERROR":"MOCK_OK");return 0;}
static void check(void*g,I2CInfo*t,U32*u){if(scenario==1||g!=(void*)2||t->reg||t->reg_size||t->size!=1||t->port!=1||t->version!=0x30040||t->is_ddc||t->speed!=0xffff||t->port_set!=1||t->address!=0x90||*u)abort();}
static S32 mockRead(void*g,I2CInfo*t,U32*u){check(g,t,u);reads++;t->data[0]=scenario==3?1:scenario==9?0x99:scenario==10?0x98:scenario==11?device_byte:0;return (scenario==2||(scenario==5&&reads==2))?-1:0;}
static S32 mockWrite(void*g,I2CInfo*t,U32*u){check(g,t,u);if(mode_test==0||scenario==2||(mode_test==2&&((scenario==3&&(U8)test_rgb!=1)||(scenario==10&&(U8)test_rgb!=0x98)||(scenario==9&&(U8)test_rgb!=0x99)||(scenario==11&&device_byte!=0&&device_byte!=(U8)test_rgb)))||writes>=4||reads!=1)abort();U8 expect[]={0x40,(U8)(test_rgb>>16),(U8)(test_rgb>>8),(U8)test_rgb};if(mode_test==2){expect[0]=0xAA;expect[1]=expect[2]=expect[3]=0;}if(t->data[0]!=expect[writes])abort();writes++;if(scenario==11&&writes==4){device_byte=t->data[0];if(mode_test==2)saved_rgb=test_rgb;}if(scenario==6&&writes==1)t->size=0;return (scenario==4&&writes==2)||(scenario==7&&writes==4)?-1:0;}
static void* mockQuery(U32 n){switch(n){case 0x0150E828:case 0xD22BDD7E:return mockSimple;case 0xE5AC921F:return mockEnum;case 0x2DDFB66E:return mockIds;case 0x0CEEE8E9F:return mockName;case 0x6C2D048C:return mockError;case 0x4D7B0709:return mockRead;case 0x283AC65A:queries++;return scenario==8?0:mockWrite;default:abort();}}
HANDLE LoadLibraryExW(const U16*s,HANDLE h,U32 f){return (void*)1;}
void* GetProcAddress(HANDLE h,const char*s){return mockQuery;}
U32 GetLastError(void){return 0;}
int FreeLibrary(HANDLE h){return 1;}
void ExitProcess(U32 c){exit(c);}
const U16* GetCommandLineW(void){return 0;}
int main(int argc,char**argv){
 if(argc==2 && !strcmp(argv[1],"sequence")){
    U32 modes[]={1,1,1,2,1,1,2,1};
    U32 rgbs[]={0x999999,0x990000,0x000099,0x000099,0x123456,0x999999,0x999999,0x00ff00};
    scenario=11; device_byte=0;
    for(int i=0;i<8;i++){reads=writes=queries=0;report_len=0;mode_test=modes[i];test_rgb=rgbs[i];int r=run(mode_test,test_rgb);if(r||reads!=1||writes!=4||queries!=1)abort();printf("PASS sequence step %d mode=%d RGB=%06X readback=%02X\n",i+1,mode_test,test_rgb,device_byte);}
    if(saved_rgb!=0x999999)abort();
    reads=writes=queries=0;report_len=0;mode_test=2;test_rgb=0x123456;device_byte=0x98;if(run(2,test_rgb)!=6||writes||queries)abort();puts("PASS sequence mismatched save blocked");return 0;
 }
 if(argc!=4)return 1;
 mode_test=atoi(argv[1]);scenario=atoi(argv[2]);test_rgb=(U32)strtoul(argv[3],0,16);int r=run(mode_test,test_rgb);
 int ex=0,er=mode_test?1:3,ew=mode_test?4:0,eq=mode_test?1:0;
 if(scenario==1){ex=4;er=0;ew=0;eq=0;} if(scenario==2){ex=5;er=1;ew=0;eq=0;} if(mode_test==2&&((scenario==3&&(U8)test_rgb!=1)||(scenario==10&&(U8)test_rgb!=0x98)||(scenario==9&&(U8)test_rgb!=0x99))){ex=6;ew=0;eq=0;} if(scenario==4){ex=8;ew=2;} if(scenario==5){ex=5;er=2;} if(scenario==6){ex=8;ew=1;} if(scenario==7){ex=8;ew=4;} if(scenario==8){ex=7;ew=0;} if(mode_test>2){ex=9;er=ew=eq=0;}
 if(scaled(0xffffff,60)!=0x999999||scaled(0x123456,100)!=0x123456||scaled(0xffffff,0)!=0||scaled(0xff8000,50)!=0x804000)abort();
 if(r!=ex||reads!=er||writes!=ew||queries!=eq){fprintf(stderr,"Mismatch r=%d reads=%d writes=%d queries=%d\n",r,reads,writes,queries);abort();}
 if(mode_test==0 && !strstr(report,"no write attempted" ) && !strstr(report,"No write attempted") && scenario!=1)abort();
 printf("PASS mode=%d scenario=%d reads=%d writes=%d result=%d\n",mode_test,scenario,reads,writes,r);return 0;}
