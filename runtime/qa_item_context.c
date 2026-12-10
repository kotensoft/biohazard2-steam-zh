/* Exact Claire/Leon QA. Name draw only; no common atlas is replaced. */
typedef unsigned long U;
typedef unsigned char B;
typedef void* H;
typedef int I;
#define WIN __attribute__((stdcall))
#define IMP __declspec(dllimport)
typedef struct {U addr,base,initial,count,state,protect,kind;} Mem;
typedef struct {U id,n; B name[33],u[16],v[16];} Label;
#include "inventory-positions.h"
IMP U WIN VirtualQuery(const void*,Mem*,U);
IMP I WIN VirtualProtect(void*,U,U,U*);
IMP I WIN FlushInstructionCache(H,const void*,U);
IMP H WIN GetCurrentProcess(void);
IMP void WIN OutputDebugStringA(const char*);
typedef const B* (*Lookup)(U);
volatile U qa_item_live;
static U active_call, original_lookup;
extern I qa_name_atlas_available(void);
I qa_name_quad(U id,I x,I y,I w,I h,U u,U v){
 if(y!=349||w!=28||h!=28||x<31||(x-31)%28)return 0;
 U ix=(U)(x-31)/28;
 for(U n=0;n<sizeof labels/sizeof labels[0];++n){
  const Label*a=&labels[n];
  if(a->id+1==id&&ix<a->n&&a->u[ix]==u&&a->v[ix]==v)return 1;
 }
 return 0;
}
static const B* __attribute__((noinline)) relay(U id){
 if((U)__builtin_return_address(0)==active_call+5&&qa_name_atlas_available()){
  for(U i=0;i<sizeof labels/sizeof labels[0];++i)if(labels[i].id==(id&255)){
   qa_item_live=(id&255)+1;
   return labels[i].name;
  }
 }
 qa_item_live=0;
 return ((Lookup)original_lookup)(id);
}
void qa_item_marker(void){
 static I once;if(once++)return;
 static const B lead[]={0x8b,0xc3,0x83,0xe0,0x07,0x57,0xd1,0xe0,0x89,0x44,0x24,0x24,0x8b,0xc3,0xc1,0xe8,0x03,0x83,0xe0,0x06,0x51,0x89,0x44,0x24,0x14};
 static const B witness[]={0xe8,0xf5,0xfb,0xff,0xff,0x8b,0xf8,0x83,0xc4,0x04};
 static const U site[]={0x004c9ff6,0x004c9d56}, fn[]={0x004c9bf0,0x004c9950};
 Mem m;U old=0,unused=0;I role=-1;
 for(I r=0;r<2;++r){
  U a=site[r]-sizeof lead;
  if(!VirtualQuery((const void*)a,&m,sizeof m)||m.base!=0x00400000||
     m.state!=0x1000||a+sizeof lead+sizeof witness>m.addr+m.count)continue;
  I ok=1;const B*c=(const B*)a;
  for(U j=0;j<sizeof lead;++j)if(c[j]!=lead[j])ok=0;
  c=(const B*)site[r];
  for(U j=0;j<sizeof witness;++j)if(c[j]!=witness[j])ok=0;
  if(ok){if(role>=0)return;role=r;}
 }
 if(role<0)return;
 B *p=(B*)site[role];
 if(!VirtualProtect(p+1,4,0x40,&old))return;
 active_call=site[role];original_lookup=fn[role];
 U delta=(U)relay-(active_call+5);
 for(U j=0;j<4;++j)p[1+j]=(B)(delta>>(8*j));
 if(!FlushInstructionCache(GetCurrentProcess(),p+1,4)||!VirtualProtect(p+1,4,old,&unused)){
  for(U j=0;j<4;++j)p[1+j]=witness[1+j];
  FlushInstructionCache(GetCurrentProcess(),p+1,4);
  VirtualProtect(p+1,4,old,&unused);return;
 }
 OutputDebugStringA(role?"RE2-ITEM-QA exact Leon name selector active":"RE2-ITEM-QA exact Claire name selector active");
}
