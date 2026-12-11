#if defined(RE2_NATIVE_DDRAW_TEST) || defined(RE2_WINDOWS_RELEASE_RUNTIME)
#define RE2_NATIVE_DDRAW_PATH
#endif
/* Independent Wine/D3D9 QA only: route-aware chapter 1, 2, 3, 4, and 6 banks.
 * Never installed in the actual game or user preview. */
typedef unsigned long U;
typedef int I;
typedef void *P;
#define WIN __attribute__((stdcall))
#define IMP __declspec(dllimport)
IMP P WIN LoadLibraryExW(const unsigned short *,P,U);
IMP P WIN GetProcAddress(P, const char *);
IMP P WIN CreateFileA(const char *,U,U,P,U,U,P);
IMP I WIN ReadFile(P,P,U,U*,P);
IMP I WIN CloseHandle(P);
#ifdef RE2_DESC_TRACE
IMP I WIN WriteFile(P,const void*,U,U*,P);
IMP U WIN GetEnvironmentVariableA(const char*,char*,U);

#endif
IMP U WIN GetTickCount(void);
IMP void WIN OutputDebugStringA(const char *);
typedef struct { P *vt; } Obj;
#ifdef RE2_DESC_TRACE
static void trace_flow(U,Obj*,U);
#endif
typedef struct { I pitch; unsigned char *bits; } Lock;
typedef struct { U format,type,usage,pool,multisample,quality,width,height; } Desc;
typedef I(WIN *Update)(Obj*,Obj*,Obj*);
typedef I(WIN *Create)(Obj*,U,U,P,U,P,Obj**);
typedef I(WIN *Bind)(Obj*,U,Obj*);
typedef I(WIN *Reset)(Obj*,P);
typedef I(WIN *MakeTexture)(Obj*,U,U,U,U,U,U,Obj**,P);
typedef I(WIN *Describe)(Obj*,U,Desc*);
typedef I(WIN *LockProc)(Obj*,U,Lock*,P,U);
typedef I(WIN *UnlockProc)(Obj*,U);
typedef U(WIN *U0)(Obj*);
static Create real_create;
static Update real_update;
static Reset real_reset;
static Bind real_bind;
IMP I WIN VirtualProtect(void*,U,U,U*);
/* Keep the platform's complete dispatch table. Never infer its size
 * from the documented public interface. Only replace the slots we own. */
typedef struct { U slot; P hook; } SlotHook;
static I set_hooks(P *vt,const SlotHook *hooks,U count) {
 U first=hooks[0].slot, last=first, old=0, ignored=0;
 for(U n=1;n<count;++n) {
  if(hooks[n].slot<first)first=hooks[n].slot;
  if(hooks[n].slot>last)last=hooks[n].slot;
 }
 U bytes=(last-first+1)*sizeof(P);
 if(!VirtualProtect(vt+first,bytes,0x04,&old))return 0;
 for(U i=0;i<count;++i)
  __atomic_store_n(&vt[hooks[i].slot],hooks[i].hook,__ATOMIC_RELEASE);
 if(!VirtualProtect(vt+first,bytes,old,&ignored))
  OutputDebugStringA("RE2: failed to restore vtable protection");
 return 1;
}
static Obj *owner, *anchor, *companion, *staging;
static void footer_flush_original(Obj*);
static void result_flush(Obj*,I);
static void costume_flush(Obj*);
#ifdef RE2_NATIVE_DDRAW_PATH
static void extreme_writer_flush(Obj*,I);
#endif
static void box_row_flush(Obj*);
static void inventory_alias_flush(Obj*);
static unsigned int flush_reason;
static P active_tex;

static Obj *box_panel_target;
static I box_frame, terminal_native_frame;
static const unsigned short box_samples[][2]={{94,4228},{344,6342},{608,7399},{612,7399},{854,5285},{873,5285},{1036,12684},{1123,10570},{1379,10570},{1395,4228},{1404,4228},{1406,4228},{1873,6342},{1901,6342},{1914,6342},{2084,25368},{2122,9513},{2168,9513},{2304,5285},{2350,5285},{2416,5285},{2839,7399},{2902,7399},{3116,8456},{3360,11627},{3665,24311},{3682,12716},{3905,9513},{3936,13741},{4125,9513},{4134,9513},{4138,9513},{4428,9513},{4641,12684},{4718,12684},{4732,12684},{4874,8456},{4918,8456},{4934,8456},{4962,14798},{4971,14798},{5174,8456},{5468,14798},{5480,14798},{5481,14798},{5639,9513},{5652,9513},{6003,9513},{6171,9513},{6182,9513},{6216,9513},{6420,7399},{6459,7399},{6520,7399},{6663,11627},{6680,11627},{6693,11627},{7039,8456},{7213,7399},{7282,7399},{7484,7399},{7548,7399},{7719,5285},{7948,9513},{8237,6342},{8275,6342},{8292,11627},{8711,4228},{8739,4228},{8965,8456},{8974,8456},{9070,8456},{9085,8456},{9573,2114},{10256,4228},{10337,8456},{10358,8456},{10798,2114},{10806,2114},{10832,9513},{11025,5285},{11037,5285},{11098,9513},{11620,7399},{11800,6342},{11840,11627},{11842,11627},{12066,6342},{12096,8456},{12300,9513},{12328,9513},{12572,5285},{12849,7399},{13065,7399},{13328,8456},{13568,11627},{13632,6342},{13681,6342},{13826,7399},{13868,7399},{14157,8456},{14341,9513},{14626,9513},{14853,12684},{14895,12684},{15369,4228},{16130,5285},{16393,8456},{16650,4228},{17177,2498},{17435,2498},{17920,17969},{18967,7399},{19729,7399},{20488,11627},{20764,9513},{21536,7399},{22049,10602},{23810,5285},{24326,5285},{24354,7399},{24605,13773},{25365,14798},{25622,2723},{25635,2723},{25857,5285},{26648,2659},{27168,7399},{28702,2498},{30492,7399},{30987,10570},{32542,12716},{33792,17969},{33807,8456},{34822,5285},{35074,5285},{36358,5285},{36881,8456},{38414,6342},{38415,7400},{39941,5285},{41740,6342},{44809,6342},{45837,7399},{48128,17969},{48654,6342},{48899,10237},{49410,10237},{52748,6341},{54535,3300},{55050,3171},{55823,10570},{56327,3300},{56577,9513},{57091,9513},{58127,1057},{58636,7431},{59152,7398},{59648,9512},{59651,8487},{59916,7399},{60172,7399},{60185,6374},{60672,9480},{60679,8456},{61189,8455},{61213,6342},{61218,1057},{61718,10570},{62240,9546},{62253,10537},{62292,9513},{62565,6342},{63037,9513},{63085,1057},{63278,9513},{63560,10570},{64011,7398},{64029,7431},{64058,8489},{64328,9545},{64335,10570},{64639,11627},{64773,6342},{64831,9513},{64856,11594},{64870,10570},{65114,11626},{65318,8488},{65335,9513},{65350,9545},{65356,9545}};
static I box_panel_upload(Obj*src){
 Desc d; Lock v;
 if(!src||((Describe)src->vt[17])(src,0,&d)<0||d.width!=256||d.height!=256||d.pool!=2||d.format!=21)return 0;
 if(((LockProc)src->vt[19])(src,0,&v,0,16)<0)return 0;
 I ok=v.bits&&v.pitch>=1024;
 for(U i=0;ok&&i<sizeof box_samples/sizeof box_samples[0];++i){
  U j=box_samples[i][0]; const unsigned char *p=v.bits+(j/256)*v.pitch+4*(j%256);
  U rgb=(p[2]>>3)|((p[1]>>3)<<5)|((p[0]>>3)<<10);
  if(rgb!=box_samples[i][1])ok=0;
 }
 ((UnlockProc)src->vt[20])(src,0);
 return ok;
}

static I first_chapter, active_chapter;
static unsigned char base[8][256*256*4], alternate[256*256*4];
static const I chapters[]={1,2,3,4,6};
#define CHAPTER_COUNT ((I)(sizeof chapters/sizeof chapters[0]))
static I ready, active=-1, desired, saw_bind, failed;
static U last_check;
static I exact_file(const char *name,void *out,U len) {
 U n=0;
 unsigned char extra;
 P f=CreateFileA(name,0x80000000UL,7,0,3,128,0);
 if(f==(P)-1)return 0;
 I ok=ReadFile(f,out,len,&n,0)&&n==len&&ReadFile(f,&extra,1,&n,0)&&n==0;
 CloseHandle(f);
 return ok;
}
/* Match exact normalized texels, not addresses or substrings. */
static I identify(Obj *surface) {
 Desc d; Lock v; I result=0;
 if(!surface || ((Describe)surface->vt[17])(surface,0,&d)<0 ||
 d.width!=256 || d.height!=256 || d.format!=21 || d.pool!=2 ||
 ((LockProc)surface->vt[19])(surface,0,&v,0,16)<0) return 0;
 if(v.pitch>=1024 && v.bits) for(I j=0;j<CHAPTER_COUNT;++j) {
  I ch=chapters[j], same=1;
  for(I y=0;same && y<256;++y)
   for(I x=0;x<1024;++x)
    if(v.bits[y*v.pitch+x]!=base[ch][y*1024+x]){same=0;break;}
  if(same){result=ch;break;}
 }
 ((UnlockProc)surface->vt[20])(surface,0);
 return result;
}
#ifdef RE2_WINDOWS_RELEASE_RUNTIME
static void native_room_clear(void);
#endif
static void reset_targets(void) {
#ifdef RE2_WINDOWS_RELEASE_RUNTIME
 native_room_clear();
#endif
 if(staging) ((U0)staging->vt[2])(staging);
 staging=0; failed=0; box_panel_target=0; box_frame=0;
 anchor=0;companion=0;first_chapter=0;active_chapter=0;active=-1;desired=0;saw_bind=0;last_check=0;
}
static I WIN qa_reset(Obj *self,P params) {
#ifdef RE2_NATIVE_DDRAW_PATH
 extreme_writer_flush(self,0);
#endif
 inventory_alias_flush(self);
 box_row_flush(self);
 if(self==owner)result_flush(self,0);
 costume_flush(self);
 footer_flush_original(self);
 if(self==owner) reset_targets();
#ifdef RE2_DESC_TRACE
 P *before=self->vt;
 P draw=before[83],present=before[17];
 trace_flow(9,self,0);
 I hr=real_reset(self,params);
 trace_flow(10,self,(before!=self->vt?1:0)|(draw!=self->vt[83]?2:0)|(present!=self->vt[17]?4:0)|(hr<0?8:0));
 return hr;
#else
 return real_reset(self,params);
#endif
}
static I valid_chapter(I ch){for(I i=0;i<CHAPTER_COUNT;++i) if(ch==chapters[i]) return 1; return 0;}
static I WIN qa_update(Obj *self,Obj *src,Obj *dst) {
#ifdef RE2_DESC_TRACE
 trace_flow(12,self,!!dst);
#endif
 inventory_alias_flush(self);
 box_row_flush(self);
 I ch=self==owner && ready && dst?identify(src):0;
 I panel=self==owner&&dst&&!ch&&box_panel_upload(src);
 I result=real_update(self,src,dst);
 if(self!=owner || !ready || result<0)return result;
 if(dst==box_panel_target&&!panel)box_panel_target=0;
 if(panel){box_panel_target=dst;OutputDebugStringA("RE2-BOX-NAMES native panel upload matched");}
 if(dst==companion) {
  /* If the game repurposes an old target, never patch that target again. */
  active=-1;
  if(ch!=active_chapter){companion=0;active_chapter=0;saw_bind=0;}
 }
 if(ch && ch==first_chapter && dst!=anchor) {
  char line[]="RE2-BANK chapter 0 pair recognized";
  line[17]='0'+ch;OutputDebugStringA(line);
  companion=dst;active_chapter=ch;active=-1;saw_bind=0;last_check=0;
  first_chapter=0;anchor=0;
 } else {
  first_chapter=ch;anchor=ch?dst:0;
 }
 return result;
}
static I room_font_owner(I key) {
 switch(key){
 case 0xa050: return 1;
 case 0xa051: return 1;
 case 0xa0c0: return 1;
 case 0xa0c1: return 1;
 case 0xa100: return 1;
 case 0xa101: return 1;
 case 0xb000: return 2;
 case 0xb001: return 2;
 case 0xb120: return 2;
 case 0xb121: return 2;
 case 0xb160: return 2;
 case 0xb161: return 2;
 case 0xc000: return 3;
 case 0xc001: return 3;
 case 0xc030: return 3;
 case 0xc031: return 3;
 case 0xc070: return 3;
 case 0xc071: return 3;
 case 0xc090: return 3;
 case 0xc091: return 3;
 case 0xd010: return 4;
 case 0xd011: return 4;
 case 0xd030: return 4;
 case 0xd031: return 4;
 case 0xd080: return 4;
 case 0xd081: return 4;
 case 0xf010: return 6;
 case 0xf011: return 6;
 case 0xf030: return 6;
 case 0xf031: return 6;
 case 0xf070: return 6;
 case 0xf071: return 6;
 case 0xf080: return 6;
 case 0xf081: return 6;
 case 0xf160: return 6;
 case 0xf161: return 6;
 case 0xf170: return 6;
 case 0xf171: return 6;
 default: return key>=0xa000 ? -1 : key>>12;
 }
}
static I encode_room(const char *tag) {
 I key=0;
 for(I i=0;i<4;++i){
  char c=tag[i];
  I digit=c>='0'&&c<='9'?c-'0':c>='a'&&c<='f'?c-'a'+10:-1;
  if(digit<0)return -1;
  key=key*16+digit;
 }
 if(key && (!valid_chapter(room_font_owner(key)) || (tag[3]!='0'&&tag[3]!='1')))return -1;
 return key;
}
static void failure(const char *message) {
 if(!failed) OutputDebugStringA(message);
 failed=1;
}
static I stage_bank(Obj *device,Obj *target,I idx) {
 Lock r;
 const unsigned char *source=base[active_chapter];
 if(idx) {
  char name[]="glyph-banks/room0000-font2.bgra";
  const char *digits="0123456789abcdef";
  name[25]=(char)('0'+active_chapter);
  for(I i=19,j=0;i>=16;--i,j+=4)name[i]=digits[(idx>>j)&15];
  if(!exact_file(name,alternate,sizeof alternate)) {
   failure("RE2-BANK fatal missing or malformed selected bank");
   return 0;
  }
  source=alternate;
 }
 if(!staging && (((MakeTexture)device->vt[23])(device,256,256,1,0,21,2,&staging,0)<0 || !staging))goto fail;
 if(((LockProc)staging->vt[19])(staging,0,&r,0,0)<0)goto fail;
 if(r.pitch<1024 || !r.bits) {((UnlockProc)staging->vt[20])(staging,0);goto fail;}
 for(I y=0;y<256;++y)for(I x=0;x<1024;++x)r.bits[y*r.pitch+x]=source[y*1024+x];
 if(((UnlockProc)staging->vt[20])(staging,0)<0 || real_update(device,staging,target)<0)goto fail;
 return 1;
 fail:
 failure("RE2-BANK fatal upload rejected");
 return 0;
}
#ifdef RE2_WINDOWS_RELEASE_RUNTIME
static I windows_room_current(void);
#endif
static I WIN qa_bind(Obj *self,U stage,Obj *texture) {
#ifdef RE2_DESC_TRACE
 trace_flow(13,self,(stage<<1)|!!texture);
#endif
 if(stage!=0||texture!=active_tex){inventory_alias_flush(self);box_row_flush(self);}

 if(self==owner&&stage==0)active_tex=texture;
 if(ready && !failed && self==owner && stage==0 && companion && texture==companion) {
  if(!saw_bind) {
   saw_bind=1;
   OutputDebugStringA("RE2-BANK chapter companion bound");
  }
  U now=GetTickCount();
  if(!last_check || now-last_check>=12) {
   last_check=now;
#ifdef RE2_WINDOWS_RELEASE_RUNTIME
   desired=windows_room_current();
#else
   char tag[4];
   desired=exact_file("qa-room.bank",tag,4)?encode_room(tag):-1;
   if(desired<0){failure("RE2-BANK fatal invalid room state");return real_bind(self,stage,texture);}
#endif
  }
  I key=desired && room_font_owner(desired)==active_chapter?desired:0;
  if(active!=key && stage_bank(self,texture,key)) {
   char line[]="RE2-BANK 0000 accepted";
   const char *digits="0123456789abcdef";
   active=key;
   for(I i=12,j=0;i>=9;--i,j+=4)line[i]=digits[(active>>j)&15];
   OutputDebugStringA(line);
  }
 }
 return real_bind(self,stage,texture);
}
/* Bounded D3D observations when the known native item-name function ran.
 * Every draw is forwarded, no texture or vertex is modified here. */
extern volatile U qa_item_live;
typedef I(WIN *DP)(Obj*,U,U,U);
typedef I(WIN *DIP)(Obj*,U,I,U,U,U,U);
typedef I(WIN *DPU)(Obj*,U,U,const void*,U);
typedef I(WIN *DIPU)(Obj*,U,U,U,U,const void*,U,const void*,U);
typedef I(WIN *Show)(Obj*,const void*,const void*,P,const void*);
typedef I(WIN *GetFVF)(Obj*,U*);
static DP raw_dp;static DIP raw_dip;static DPU raw_dpu;static DIPU raw_dipu;static Show raw_present;
static U single_seen[4];
static Obj *private_item_atlas;
static unsigned char item_bitmap[256*256*4],name_mask[256][32];
extern I qa_name_quad(U,I,I,I,I,U,U);
I qa_name_atlas_available(void){return private_item_atlas!=0&&!failed;}
static void prepare_name_atlas(Obj *d){
 Lock q;
 if(!exact_file("qa-inventory-name-only.bgra",item_bitmap,sizeof item_bitmap))return;
 for(U y=0;y<256;++y)for(U a=0;a<256;++a)
  if(item_bitmap[4*(y*256+a)+3])name_mask[y][a>>3]|=1<<(a&7);

 Obj *x=0;
 if(((MakeTexture)d->vt[23])(d,256,256,1,0,21,1,&x,0)<0||!x)return;
 if(((LockProc)x->vt[19])(x,0,&q,0,0)<0){((U0)x->vt[2])(x);return;}
 if(!q.bits||q.pitch<1024){((UnlockProc)x->vt[20])(x,0);((U0)x->vt[2])(x);return;}
 for(I y=0;y<256;++y)for(I i=0;i<1024;++i)q.bits[y*q.pitch+i]=item_bitmap[y*1024+i];
 if(((UnlockProc)x->vt[20])(x,0)<0){((U0)x->vt[2])(x);return;}
 private_item_atlas=x;OutputDebugStringA("RE2-ITEM-QA private item texture ready");
}
#ifdef RE2_DESC_TRACE
static void desc_trace(Obj*,U,U,U,U);
static void frame_geometry(Obj*,U,U,U,const void*,U,U);
#define TRACE_DESC(s,g,a,b,c) desc_trace(s,g,a,b,c)
#else
#define TRACE_DESC(s,g,a,b,c) ((void)0)
#endif
static I WIN traced_dp(Obj*s,U type,U start,U count){TRACE_DESC(s,1,type,count,start);
#ifdef RE2_DESC_TRACE
 frame_geometry(s,1,type,count,0,0,0);
#endif
 inventory_alias_flush(s);box_row_flush(s);costume_flush(s);footer_flush_original(s);return raw_dp(s,type,start,count);}
static I WIN traced_dip(Obj*s,U type,I b,U m,U v,U st,U n){TRACE_DESC(s,2,type,n,v);
#ifdef RE2_DESC_TRACE
 frame_geometry(s,2,type,n,0,0,0);
#endif
 inventory_alias_flush(s);box_row_flush(s);footer_flush_original(s);return raw_dip(s,type,b,m,v,st,n);}
static void item_hex(char *p,U val){for(I j=7;j>=0;--j){p[j]="0123456789abcdef"[val&15];val>>=4;}}
static U item_print;
typedef struct {U addr,base,initial,count,state,protect,kind;} Mem;
IMP U WIN VirtualQuery(const void*,Mem*,U);
static I desc_verified,desc_armed;
static U desc_pointer;
static Obj *desc_atlas[15];
static unsigned char traced_cells[10][40];
static const unsigned char exact[]={230,209,59,188,212,215,36,44,0,0,0,0,0,0,252,21,73,73,233,205,231,205,199,238,37,131,238,34,238,35,99,127,252,231,207,214,59,34,42,238,44,238,49,111,238,51,239,1,239,18,238,42,143,252,254,0};
static void check_desc(void){
 if(desc_armed)return;
 Mem mi;
 static const U code[]={0x004c91f8,0x004c8f58};
 static const U slot[]={0x009908d4,0x00990874};
 static const unsigned char signature[]={0x66,0x8b,0x04,0x4d,0x28,0xc0,0x53,0,0x05,0x48,0xad,0x53,0,0xa3,0,0x08,0x99,0,0x33,0xc0,0x5b,0xc3};
 U hits=0;
 for(U r=0;r<2;++r){
  U addr=code[r];
  if(!VirtualQuery((void*)addr,&mi,sizeof mi)||mi.base!=0x00400000||mi.state!=0x1000||addr+sizeof signature>mi.addr+mi.count)continue;
  const unsigned char *op=(const unsigned char*)addr;I ok=1;
  for(U i=0;i<sizeof signature;++i)if(op[i]!=(i==14?(r?0x74:0xd4):signature[i]))ok=0;
  if(ok){++hits;desc_pointer=slot[r];}
 }
 if(hits!=1){desc_pointer=0;return;}
 const U pointer=desc_pointer, text=0x0053aec7, index=0x0053c04e;
 if(!VirtualQuery((void*)pointer,&mi,sizeof mi)||mi.state!=0x1000||pointer+4>mi.addr+mi.count||(mi.protect&0x100)){OutputDebugStringA("RE2-DESC-QA pointer unavailable");return;}
 if(!VirtualQuery((void*)text,&mi,sizeof mi)||mi.base!=0x00400000||mi.state!=0x1000||
    text+sizeof exact>mi.addr+mi.count){OutputDebugStringA("RE2-DESC-QA text page unavailable");return;}
 if(!VirtualQuery((void*)index,&mi,sizeof mi)||mi.base!=0x00400000||mi.state!=0x1000||
    index+2>mi.addr+mi.count){OutputDebugStringA("RE2-DESC-QA index page unavailable");return;}
 char msg[]="RE2-DESC-QA index 13 offset 00000000";
 item_hex(msg+28,*(const unsigned short*)index);
 if(*(const unsigned short*)index!=0x017f)return;
 OutputDebugStringA(msg);
 for(U i=0;i<sizeof exact;++i)if(((const unsigned char*)text)[i]!=exact[i]){OutputDebugStringA("RE2-DESC-QA original description differs");return;}
 desc_verified=1;OutputDebugStringA("RE2-DESC-QA exact 56 original bytes confirmed");
}
IMP I WIN VirtualProtect(void*,U,U,U*);

#define DESC_BANKS 10
typedef struct {U id,index,offset,len,bank,pages; U page_offset[6]; unsigned char stock[256],zh[256],counts[3],uv[3][64][2];} DescRecord;
static const DescRecord desc_records[]={
#include "all-desc-records.inc"
};
static unsigned char seen_desc[sizeof desc_records/sizeof desc_records[0]];
static unsigned char ink_mask[DESC_BANKS][256][32];
static float ink_vertices[6*256][8];

static void arm_desc(Obj*d){
 U old=0,ignored=0;Lock q;Obj*x=0;Mem m,m2;
 const U base=0x0053ad48,index=0x0053c028;
 if(!desc_verified)return;
 U first=0xffff,last=0, num=sizeof desc_records/sizeof desc_records[0];
 if(!VirtualQuery((void*)base,&m,sizeof m)||m.base!=0x00400000||m.state!=0x1000||
    !VirtualQuery((void*)index,&m2,sizeof m2)||m2.base!=0x00400000||m2.state!=0x1000||
    index+0x74*2>m2.addr+m2.count)return;
 for(U i=0;i<num;++i){
  const DescRecord*r=&desc_records[i];
  if(r->index!=r->id+16||r->id>0x63||!r->len||r->len>256||r->bank>=DESC_BANKS||
     *(const unsigned short*)(index+2*r->index)!=r->offset||
     base+r->offset+r->len>m.addr+m.count)return;
  if(r->offset<first)first=r->offset;
  if(r->offset+r->len>last)last=r->offset+r->len;
  const unsigned char*p=(const unsigned char*)(base+r->offset);
  for(U j=0;j<r->len;++j)if(p[j]!=r->stock[j])return;
 }

 for(U k=0;k<DESC_BANKS;++k){
  char f[]="qa-desc-00.bgra";f[8]=(char)('0'+k/10);f[9]=(char)('0'+k%10);
  if(!exact_file(f,item_bitmap,sizeof item_bitmap))goto decline;
  for(U y=0;y<256;++y)for(U x=0;x<256;++x)
   if(item_bitmap[4*(y*256+x)+3])ink_mask[k][y][x>>3]|=1<<(x&7);

  x=0;
  if(((MakeTexture)d->vt[23])(d,256,256,1,0,21,1,&x,0)<0||!x)goto decline;
  desc_atlas[k]=x;
  if(((LockProc)x->vt[19])(x,0,&q,0,0)<0)goto decline;
  if(!q.bits||q.pitch<1024){((UnlockProc)x->vt[20])(x,0);goto decline;}
  for(U y=0;y<256;++y)for(U i=0;i<1024;++i)q.bits[y*q.pitch+i]=item_bitmap[y*1024+i];
  if(((UnlockProc)x->vt[20])(x,0)<0)goto decline;
 }
 if(!VirtualProtect((void*)(base+first),last-first,0x04,&old))goto decline;
 for(U i=0;i<num;++i){const DescRecord*r=&desc_records[i];unsigned char*t=(void*)(base+r->offset);
  for(U j=0;j<r->len;++j)t[j]=r->zh[j];
 }
 if(!VirtualProtect((void*)(base+first),last-first,old,&ignored)){
  for(U i=0;i<num;++i){const DescRecord*r=&desc_records[i];unsigned char*t=(void*)(base+r->offset);
   for(U j=0;j<r->len;++j)t[j]=r->stock[j];
  }
  VirtualProtect((void*)(base+first),last-first,old,&ignored);goto decline;
 }
 desc_armed=1;
 OutputDebugStringA("RE2-DESC-QA verified and enabled all 99 native records");return;
 decline:
 for(U k=0;k<DESC_BANKS;++k)if(desc_atlas[k]){((U0)desc_atlas[k]->vt[2])(desc_atlas[k]);desc_atlas[k]=0;}
 OutputDebugStringA("RE2-DESC-QA declined atlas or text-page initialization");

}
/* Clip only the private glyph to its source alpha mask.
 * All six old vertices must be from one uniformly mapped rectangle. */
static I draw_desc_masked(Obj*s,U type,U n,const void*mem,U stride,const unsigned char mask[256][32]){
 const float (*v)[8]=mem;
 float lx=v[0][0],ly=v[0][1],hx=lx,hy=ly;
 float tu=v[0][6],tv=v[0][7],uu=tu,vv=tv;
 for(U k=1;k<6;++k){
  if(v[k][0]<lx)lx=v[k][0];if(v[k][0]>hx)hx=v[k][0];
  if(v[k][1]<ly)ly=v[k][1];if(v[k][1]>hy)hy=v[k][1];
  if(v[k][6]<tu)tu=v[k][6];if(v[k][6]>uu)uu=v[k][6];
  if(v[k][7]<tv)tv=v[k][7];if(v[k][7]>vv)vv=v[k][7];
 }
 if(!(lx<hx&&ly<hy&&tu>=0.0f&&tv>=0.0f&&uu<=1.0f&&vv<=1.0f))
  return raw_dpu(s,type,n,mem,stride);
 float uw=(uu-tu)*256.0f,vw=(vv-tv)*256.0f;
 U cols=(U)(uw+0.5f),rows=(U)(vw+0.5f);
 U x0=(U)(tu*256.0f+0.01f),y0=(U)(tv*256.0f+0.01f);
 if(cols<12||cols>16||rows<12||rows>16||x0+cols>256||y0+rows>256||
    uw<(float)cols-0.08f||uw>(float)cols+0.08f||vw<(float)rows-0.08f||vw>(float)rows+0.08f)
  return raw_dpu(s,type,n,mem,stride);
 for(U k=0;k<6;++k){
  if((v[k][0]!=lx&&v[k][0]!=hx)||(v[k][1]!=ly&&v[k][1]!=hy)||
     v[k][6]!=(v[k][0]==lx?tu:uu)||v[k][7]!=(v[k][1]==ly?tv:vv))
   return raw_dpu(s,type,n,mem,stride);
 }
 U r=0;
 for(U j=0;j<rows;++j){
  U x=0;
  while(x<cols){
   U p=x0+x; const unsigned char *m=mask[y0+j];
   if(!(m[p>>3]&(1<<(p&7)))){++x;continue;}
   U l=x++;
   while(x<cols){p=x0+x;if(!(m[p>>3]&(1<<(p&7))))break;++x;}
   for(U k=0;k<6;++k){
    float ax=(float)(v[k][0]==lx?l:x)/(float)cols;
    float ay=(float)(v[k][1]==ly?j:j+1)/(float)rows;
    float *o=ink_vertices[r*6+k];
    for(U z=0;z<8;++z)((U*)o)[z]=((const U*)v[k])[z];
    o[0]=lx+(hx-lx)*ax; o[1]=ly+(hy-ly)*ay;
    o[6]=tu+(uu-tu)*ax; o[7]=tv+(vv-tv)*ay;
   }
   ++r;
  }
 }
 static I once;
 if(!once && r){OutputDebugStringA("RE2-DESC-MASK rendered from alpha geometry");once=1;}
 return r?raw_dpu(s,type,r*2,ink_vertices,stride):0;
}
#ifdef RE2_DESC_TRACE
/* Diagnostic builds only. Once per known item and stage; no original
 * strings, input, or save data. Unknown selectors take a separate budget. */
static void desc_trace(Obj *s,U stage,U a,U b,U c){
 static U flags[101];
 if(!desc_armed||!desc_pointer||s!=owner||stage>=31)return;
 U cur=*(volatile U*)desc_pointer, id=100;
 for(U i=0;i<sizeof desc_records/sizeof desc_records[0]&&id==100;++i){
  const DescRecord*z=&desc_records[i];
  for(U j=0;j<z->pages;++j)
   if(cur==0x0053ad48+z->offset+z->page_offset[j]){id=z->id;break;}
 }
 if((id>=100&&stage!=5)||id>100||flags[id]&(1UL<<stage))return;
 flags[id]|=1UL<<stage;
 char line[]="RE2-DESC id=00000000 stage=00000000 a=00000000 b=00000000 c=00000000\r\n";
 item_hex(line+12,id);item_hex(line+27,stage);
 item_hex(line+38,a);item_hex(line+49,b);item_hex(line+60,c);
 P f=CreateFileA("re2-text-trace.log",4,3,0,4,0x80,0);
 if(f!=(P)-1){U written=0;WriteFile(f,line,sizeof(line)-1,&written,0);CloseHandle(f);}
}
/* Power-of-two call counts to diagnose device lifetime without relying on native timers. */
static U frame_capture,frame_records;
static P frame_file;
static void capture_next_frame(void){}
static void trace_flow(U kind,Obj*s,U val){
 static U calls[32];
 if(kind>=16)return;
 U same=s==owner;
 U count=++calls[2*kind+same];
 if(count>262144||(count&(count-1)))return;
 char line[]="flow k=00000000 own=00000000 count=00000000 a=00000000\r\n";
 item_hex(line+7,kind);item_hex(line+20,same);item_hex(line+35,count);item_hex(line+46,val);
 char path[512];
 static const char tail[]="\\RE2-zh-VM-QA\\flow-08.log";
 U len=GetEnvironmentVariableA("LOCALAPPDATA",path,sizeof path);
 if(!len||len+sizeof tail>sizeof path)return;
 for(U i=0;i<sizeof tail;++i)path[len+i]=tail[i];
 P f=CreateFileA(path,4,3,0,4,0x80,0);
 if(f!=(P)-1){U n=0;WriteFile(f,line,sizeof(line)-1,&n,0);CloseHandle(f);}
}
static void frame_geometry(Obj*s,U call,U type,U n,const void*mem,U stride,U count){
 trace_flow(call,s,(type<<16)|n);
 if(s!=owner)return;
 if(!frame_file)return;
 U fvf=0;
 ((GetFVF)s->vt[90])(s,&fvf);
 U cur=desc_armed&&desc_pointer?*(volatile U*)desc_pointer:0;
 U values[]={frame_capture,call,type,n,stride,fvf,cur,qa_item_live,active_tex?1:0,0,0,0,0};
 if(mem&&count&&stride==32){
  float minx=1e6f,miny=1e6f,maxx=-1e6f,maxy=-1e6f;
  float minu=100,minv=100,maxu=-100,maxv=-100;
  for(U i=0;i<count&&i<6;++i){
   const float*p=(const float*)((const unsigned char*)mem+stride*i);
   if(!(p[0]>-10000&&p[0]<10000&&p[1]>-10000&&p[1]<10000&&p[6]>-2&&p[6]<3&&p[7]>-2&&p[7]<3))return;
   if(p[0]<minx)minx=p[0];if(p[0]>maxx)maxx=p[0];if(p[1]<miny)miny=p[1];if(p[1]>maxy)maxy=p[1];
   if(p[6]<minu)minu=p[6];if(p[6]>maxu)maxu=p[6];if(p[7]<minv)minv=p[7];if(p[7]>maxv)maxv=p[7];
  }
  values[9]=((U)((I)(minx*4)&0xffff)<<16)|((I)(miny*4)&0xffff);
  values[10]=((U)((I)((maxx-minx)*4)&0xffff)<<16)|((I)((maxy-miny)*4)&0xffff);
  values[11]=((U)((I)(minu*1024)&0xffff)<<16)|((I)(minv*1024)&0xffff);
  values[12]=((U)((I)((maxu-minu)*1024)&0xffff)<<16)|((I)((maxv-minv)*1024)&0xffff);
 }
 char line[13*9+2];
 for(U i=0;i<13;++i){item_hex(line+9*i,values[i]);line[9*i+8]=' ';}
 line[117]='\r';line[118]='\n';
 U written=0;WriteFile(frame_file,line,sizeof line,&written,0);
 if(++frame_records>=256){CloseHandle(frame_file);frame_file=0;}
}
#endif
static I desc_draw(Obj*s,U type,U n,const void*mem,U stride,I *result){
 TRACE_DESC(s,5,type,n,stride);
 if(!desc_armed||!mem||!active_tex||s!=owner||type!=4||n!=2||stride!=32){TRACE_DESC(s,6,type,n,stride);return 0;}
 U cur=*(volatile U*)desc_pointer,i=0;
 const DescRecord*r=0;
 for(;i<sizeof desc_records/sizeof desc_records[0]&&!r;++i){
  const DescRecord*z=&desc_records[i];
  for(U j=0;j<z->pages;++j)if(cur==0x0053ad48+z->offset+z->page_offset[j]){r=z;break;}
 }
 if(r)--i;
 if(!r)return 0;
 I lx=999,ly=999,hx=-999,hy=-999;
 for(U i=0;i<6;++i){
  const float *v=(const float*)((const unsigned char*)mem+i*stride);
  if(!(v[0]>-5000.0f&&v[0]<5000.0f&&v[1]>-5000.0f&&v[1]<5000.0f))return 0;
  I x=(I)v[0],y=(I)v[1];if(x<lx)lx=x;if(x>hx)hx=x;if(y<ly)ly=y;if(y>hy)hy=y;
 }
 if(lx<25||lx>=420||hx-lx!=28||hy-ly!=28){TRACE_DESC(s,7,lx,hx-lx,hy-ly);return 0;}
 I row=ly==349?0:ly==381?1:ly==413?2:-1;
 if(row<0){TRACE_DESC(s,8,ly,lx,hy);return 0;}
 const float *v=(const float*)mem;
 if(!(v[6]>=0.0f&&v[6]<1.0f&&v[7]>=0.0f&&v[7]<1.0f))return 0;
 U u=(U)(v[6]*256),w=(U)(v[7]*256);
 I seen=0;
 for(U k=0;k<r->counts[row];++k)if(r->uv[row][k][0]==u&&r->uv[row][k][1]==w)seen=1;
 if(!seen){TRACE_DESC(s,9,row,u,w);return 0;}
 Obj *orig=(Obj*)active_tex;U fvf=0;Desc size;
 if(((GetFVF)s->vt[90])(s,&fvf)<0||(fvf&0x00e)!=4||
    ((U0)orig->vt[10])(orig)!=3||((Describe)orig->vt[17])(orig,0,&size)<0||
    size.width!=256||size.height!=256){TRACE_DESC(s,10,fvf,0,0);return 0;}
 TRACE_DESC(s,11,row,u,w);
 if(real_bind(s,0,desc_atlas[r->bank])<0){failure("RE2-BANK fatal private description bind");return 0;}
 *result=draw_desc_masked(s,type,n,mem,stride,ink_mask[r->bank]);
 if(real_bind(s,0,orig)<0)failure("RE2-BANK fatal restore after private description");
 if(!(seen_desc[i]&(1U<<row))){
  seen_desc[i]|=(1U<<row);
  char line[]="RE2-DESC-QA shown 00000000 row 00000000";
  item_hex(line+18,r->id);item_hex(line+31,row+1);OutputDebugStringA(line);
 }
 return 1;
}
static const unsigned char no_ribbon_before[]={0xfc,0x00,0x00,0x00,0x00,0xef,0x76,0x58,0xb6,0xa8,0xeb,0xcd,0xa8,0xb6,0x3b,0x8f,0xfd,0x00,0x00,0x00,0xf9,0x01,0xa8,0xd4,0xae,0xce,0xe8,0xd4,0xf9,0x00,0x85,0x57,0x80,0x94,0xfc,0x00,0x00,0xef,0x6a,0xef,0x77,0xef,0x78,0xef,0x79,0x83,0xb4,0x3b,0xe6,0x92,0x5d,0x7f,0x6f,0x8f,0x85,0xfe,0x00};
static const unsigned char no_ribbon_after[]={0xfc,0x00,0x00,0x00,0x00,0xf0,0x05,0xf0,0x09,0xf0,0x12,0xf0,0x11,0xf0,0x0d,0xf0,0x14,0xf0,0x04,0xfd,0x00,0x00,0xf0,0x13,0xf0,0x06,0xf9,0x01,0xf0,0x0c,0xf0,0x10,0xf9,0x00,0xf0,0x1b,0xfc,0x00,0xf0,0x0f,0xf0,0x18,0xf0,0x0b,0xf0,0x1a,0xf0,0x0e,0xf0,0x15,0xf0,0x04,0x00,0x00,0x00,0xfe,0x00};
static const unsigned char has_ribbon_before[]={0x00,0x00,0x00,0xef,0x76,0x58,0xb6,0xa8,0xeb,0xcd,0xa8,0xb6,0x3b,0x8f,0xfc,0x00,0x00,0x00,0xef,0x6a,0xef,0x77,0xef,0x78,0xef,0x79,0x83,0xb4,0x3b,0xe6,0x92,0x5d,0x75,0x63,0xfd,0x00,0xf9,0x01,0xa8,0xd4,0xae,0xce,0xe8,0xd4,0xf9,0x00,0x83,0xee,0x22,0x58,0x75,0x63,0x5c,0x1b,0xfc,0xfb,0x00,0xfe,0x00};
static const unsigned char has_ribbon_after[]={0x00,0x00,0xf0,0x05,0xf0,0x09,0xf0,0x12,0xf0,0x11,0xf0,0x0d,0xf0,0x14,0xf0,0x04,0xfc,0x00,0x00,0xf0,0x08,0xf0,0x0b,0xf0,0x16,0xf0,0x0e,0xf0,0x15,0xf0,0x04,0xfd,0x00,0xf9,0x01,0xf0,0x0c,0xf0,0x10,0xf9,0x00,0xf0,0x1b,0xf0,0x19,0xf0,0x07,0xf0,0x17,0xf0,0x0a,0xf0,0x1c,0x00,0xfc,0xfb,0x00,0xfe,0x00};
static const unsigned char write_uv[][2]={{56,196},{70,196},{84,196},{98,196},{112,196},{126,196},{140,196},{154,196},{168,196},{182,196},{196,196},{210,196},{224,196},{238,196},{0,210},{14,210},{28,210},{42,210},{56,210},{70,210},{84,210},{98,210},{112,210},{126,210},{140,210},{154,210},{168,210},{182,210}};

/* Independent Leon native typewriter pilot. No stock files are touched.
 * Load a private texture and patch two guarded fixed-size message records only. */
static Obj *write_atlas;
static I write_enabled,write_attempted,write_logged;
static unsigned char write_buffer[256*256*4],writer_mask[256][32];
static const U writer_src=0x0053a670, writer_choice=0x0053a6a9, writer_end=0x0053a6e4;
static U writer_current;
static I writer_readable(U address,U n, U image){
 Mem m;
 return VirtualQuery((void*)address,&m,sizeof m) && (!image||m.base==image) && m.state==0x1000 &&
  (m.protect&255)>=2 && (m.protect&255)!=0x10 && !(m.protect&0x100) && address+n<=m.addr+m.count;
}
static I writer_equal(U p,const unsigned char *d,U n){
 for(U i=0;i<n;++i)if(((volatile const unsigned char*)p)[i]!=d[i])return 0;
 return 1;
}
static void try_typewriter(Obj*s){
 if(write_attempted || !active_chapter || !valid_chapter(active_chapter))return;
 write_attempted=1;
 static const unsigned char xref[]={0x0c,0x55,0x48,0xa9,0x53,0x00,0x81,0xc1,0x70,0xa6,0x53,0x00,0x89,0x0d,0x74,0x08,0x99,0x00,0x5b,0xc3};
 static const unsigned char claire_xref[]={0x0c,0x55,0x48,0xa9,0x53,0x00,0x81,0xc1,0x70,0xa6,0x53,0x00,0x89,0x0d,0xd4,0x08,0x99,0x00,0x5b,0xc3};
 I le=writer_readable(0x004c8eba,sizeof xref,0x00400000)&&writer_equal(0x004c8eba,xref,sizeof xref);
 I cl=writer_readable(0x004c915a,sizeof claire_xref,0x00400000)&&writer_equal(0x004c915a,claire_xref,sizeof claire_xref);
 if(le==cl){OutputDebugStringA("RE2-WRITER no unique actor signature");return;}
 writer_current=le?0x00990874:0x009908d4;
 if(!writer_readable(writer_src,writer_end-writer_src,0x00400000)||
    !writer_equal(writer_src,no_ribbon_before,sizeof no_ribbon_before)||
    !writer_equal(writer_choice,has_ribbon_before,sizeof has_ribbon_before)||
    !writer_readable(writer_current,4,0)){
  OutputDebugStringA("RE2-WRITER original signature not verified");return;
 }
 if(!exact_file("private-typewriter.bgra",write_buffer,sizeof write_buffer))return;
 for(U y=0;y<256;++y)for(U a=0;a<256;++a)
  if(write_buffer[4*(y*256+a)+3])writer_mask[y][a>>3]|=1<<(a&7);

 Obj*x=0;Lock d;U old=0,dummy;
 if(((MakeTexture)s->vt[23])(s,256,256,1,0,21,1,&x,0)<0||!x)return;
 if(((LockProc)x->vt[19])(x,0,&d,0,0)<0)goto failed;
 if(!d.bits||d.pitch<1024){((UnlockProc)x->vt[20])(x,0);goto failed;}
 for(U y=0;y<256;++y)for(U z=0;z<1024;++z)d.bits[y*d.pitch+z]=write_buffer[y*1024+z];
 if(((UnlockProc)x->vt[20])(x,0)<0)goto failed;
 if(!VirtualProtect((void*)writer_src,writer_end-writer_src,4,&old))goto failed;
 for(U i=0;i<sizeof no_ribbon_after;++i)((volatile unsigned char*)writer_src)[i]=no_ribbon_after[i];
 for(U i=0;i<sizeof has_ribbon_after;++i)((volatile unsigned char*)writer_choice)[i]=has_ribbon_after[i];
 if(!VirtualProtect((void*)writer_src,writer_end-writer_src,old,&dummy)){
  for(U i=0;i<sizeof no_ribbon_before;++i)((volatile unsigned char*)writer_src)[i]=no_ribbon_before[i];
  for(U i=0;i<sizeof has_ribbon_before;++i)((volatile unsigned char*)writer_choice)[i]=has_ribbon_before[i];
  VirtualProtect((void*)writer_src,writer_end-writer_src,old,&dummy);
  goto failed;
 }
 write_atlas=x;write_enabled=1;OutputDebugStringA(cl?"RE2-WRITER Claire exact prompt records active":"RE2-WRITER Leon exact prompt records active");return;
 failed: ((U0)x->vt[2])(x);
}


static I lock_text_attempted, lock_text_enabled;
static const unsigned char spade_before[]={0xfc,0x00,0x00,0x00,0x00,0xac,0xd6,0x85,0x5c,0x5c,0xa6,0x69,0x58,0x7f,0xfd,0x00,0x00,0xac,0xd6,0xf0,0x47,0x6f,0xee,0x20,0x6c,0xb3,0xec,0x3b,0xe3,0x6f,0xc5,0x3b,0xae,0x85,0xfc,0x00,0xee,0x32,0x75,0x80,0x69,0x58,0x7f,0xfe,0x00};
static const unsigned char spade_after[]={0xfc,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0xf0,0x1d,0xf0,0x1e,0xf0,0x1f,0xfd,0x00,0xfc,0x00,0x00,0x00,0x00,0xf0,0x1e,0xf0,0x20,0xf0,0x21,0xf0,0x22,0xf0,0x23,0xf0,0x1f,0xf0,0x24,0xf0,0x25,0xf0,0x26,0xf0,0x27,0xfe,0x00,0x00,0x00};
static const unsigned char diamond_before[]={0xfc,0x00,0x00,0x00,0x00,0xac,0xd6,0x85,0x5c,0x5c,0xa6,0x69,0x58,0x7f,0xfd,0x00,0x00,0xac,0xd6,0xf0,0x47,0x6f,0xee,0x20,0x6c,0xdf,0xa8,0xca,0x6f,0xc5,0x3b,0xae,0x85,0xfc,0x00,0xee,0x32,0x75,0x80,0x69,0x58,0x7f,0xfe,0x00};
static const unsigned char diamond_after[]={0xfc,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0xf0,0x1d,0xf0,0x1e,0xf0,0x1f,0xfd,0x00,0xfc,0x00,0x00,0x00,0x00,0xf0,0x1e,0xf0,0x20,0xf0,0x21,0xf0,0x22,0xf0,0x23,0xf0,0x1f,0xf0,0x22,0xf0,0x28,0xf0,0x26,0xf0,0x27,0xfe,0x00,0x00};
static const unsigned char heart_before[]={0xfc,0x00,0x00,0x00,0x00,0xac,0xd6,0x85,0x5c,0x5c,0xa6,0x69,0x58,0x7f,0xfd,0x00,0x00,0xac,0xd6,0xf0,0x47,0x6f,0xee,0x20,0x6c,0xc0,0x3b,0xba,0x6f,0xc5,0x3b,0xae,0x85,0xfc,0x00,0xee,0x32,0x75,0x80,0x69,0x58,0x7f,0xfe,0x00};
static const unsigned char heart_after[]={0xfc,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0xf0,0x1d,0xf0,0x1e,0xf0,0x1f,0xfd,0x00,0xfc,0x00,0x00,0x00,0x00,0xf0,0x1e,0xf0,0x20,0xf0,0x21,0xf0,0x22,0xf0,0x23,0xf0,0x1f,0xf0,0x29,0xf0,0x25,0xf0,0x26,0xf0,0x27,0xfe,0x00,0x00};
static const unsigned char club_before[]={0xfc,0x00,0x00,0x00,0x00,0xac,0xd6,0x85,0x5c,0x5c,0xa6,0x69,0x58,0x7f,0xfd,0x00,0x00,0xac,0xd6,0xf0,0x47,0x6f,0xee,0x20,0x6c,0xae,0xcd,0xe6,0x6f,0xc5,0x3b,0xae,0x85,0xfc,0x00,0xee,0x32,0x75,0x80,0x69,0x58,0x7f,0xfe,0x00};
static const unsigned char club_after[]={0xfc,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0xf0,0x1d,0xf0,0x1e,0xf0,0x1f,0xfd,0x00,0xfc,0x00,0x00,0x00,0x00,0xf0,0x1e,0xf0,0x20,0xf0,0x21,0xf0,0x22,0xf0,0x23,0xf0,0x1f,0xf0,0x2a,0xf0,0x2b,0xf0,0x26,0xf0,0x27,0xfe,0x00,0x00};

static struct native_suit { U address, n; const unsigned char *before, *after; } native_suits[]={{0x0053a7cd,sizeof(spade_before),spade_before,spade_after}, {0x0053a7fa,sizeof(diamond_before),diamond_before,diamond_after}, {0x0053a826,sizeof(heart_before),heart_before,heart_after}, {0x0053a852,sizeof(club_before),club_before,club_after}};
static unsigned char suit_on[4];
static const U reverse_lock_addr=0x0053a7a9;
static I reverse_lock_active;
static const unsigned char reverse_before[]={0xfc,0x00,0x00,0xef,0x60,0x60,0x59,0x5c,0x7d,0xac,0xd6,0x85,0x5c,0x5c,0xa6,0x69,0x58,0x7f,0xfe,0x00};
static const unsigned char reverse_after[]={0xfc,0x00,0x00,0x00,0xf0,0x1d,0xf0,0x2c,0xf0,0x2d,0xf0,0x05,0xf0,0x2e,0xf0,0x1e,0xf0,0x1f,0xfe,0x00};
static const unsigned char desk_before0[]={0xfc,0x00,0x00,0x00,0xef,0x57,0x6c,0xac,0xd6,0x85,0x5c,0x5c,0xa6,0x69,0x58,0x7f,0xfe,0x00},desk_after0[]={0xfc,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0xf0,0x2f,0xf0,0x30,0xf0,0x1e,0xf0,0x1f,0xfe,0x00};
static const unsigned char desk_before1[]={0xfc,0x00,0x00,0x00,0xef,0x57,0x6c,0xac,0xd6,0x85,0x5c,0x5c,0xa6,0x69,0x58,0x7f,0xfd,0x00},desk_after1[]={0xfc,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0xf0,0x2f,0xf0,0x30,0xf0,0x1e,0xf0,0x1f,0xfd,0x00};
static const struct native_suit desk_records[]={{0x0053a6e4,sizeof desk_before0,desk_before0,desk_after0},{0x0053a6f6,sizeof desk_before1,desk_before1,desk_after1}};
static unsigned char desk_ok[2];
static void try_desk_lock(void){
 for(U i=0;i<2;++i){
  const struct native_suit *s=&desk_records[i];U old,dummy;
  if(!writer_readable(s->address,s->n,0x00400000)||
     !writer_equal(s->address,s->before,s->n)||
     !VirtualProtect((void*)s->address,s->n,4,&old))continue;
  for(U k=0;k<s->n;++k)((volatile unsigned char*)s->address)[k]=s->after[k];
  if(!VirtualProtect((void*)s->address,s->n,old,&dummy)){
   for(U k=0;k<s->n;++k)((volatile unsigned char*)s->address)[k]=s->before[k];
   VirtualProtect((void*)s->address,s->n,old,&dummy);continue;
  }
  desk_ok[i]=1;
 }
}
static void try_reverse_lock(void){
 U old,dummy;
 if(!writer_readable(reverse_lock_addr,sizeof reverse_before,0x00400000)||
    !writer_equal(reverse_lock_addr,reverse_before,sizeof reverse_before)||
    !VirtualProtect((void*)reverse_lock_addr,sizeof reverse_before,4,&old))return;
 for(U i=0;i<sizeof reverse_after;++i)((volatile unsigned char*)reverse_lock_addr)[i]=reverse_after[i];
 if(!VirtualProtect((void*)reverse_lock_addr,sizeof reverse_before,old,&dummy)){
  for(U i=0;i<sizeof reverse_before;++i)((volatile unsigned char*)reverse_lock_addr)[i]=reverse_before[i];
  VirtualProtect((void*)reverse_lock_addr,sizeof reverse_before,old,&dummy);return;
 }
 reverse_lock_active=1;OutputDebugStringA("RE2-LOCK reverse-side native signature localized");
}
static void try_suit_hints(void){
 for(U k=0;k<4;k++){
  struct native_suit *s=&native_suits[k]; U old,dummy,i;
  if(!writer_readable(s->address,s->n,0x00400000)||
     !writer_equal(s->address,s->before,s->n)||
     !VirtualProtect((void*)s->address,s->n,4,&old))continue;
  for(i=0;i<s->n;++i)((volatile unsigned char*)s->address)[i]=s->after[i];
  if(!VirtualProtect((void*)s->address,s->n,old,&dummy)){
   for(i=0;i<s->n;++i)((volatile unsigned char*)s->address)[i]=s->before[i];
   VirtualProtect((void*)s->address,s->n,old,&dummy);continue;
  }
  suit_on[k]=1;
 }
 OutputDebugStringA(suit_on[0]&&suit_on[1]&&suit_on[2]&&suit_on[3]?
  "RE2-LOCK four exact suit records localized":"RE2-LOCK some suit record signatures unverified");
}

static const U lock_text_src=0x0053a936;
static const unsigned char lock_text_before[]={0xfc,0,0,0,0,0xac,0xd6,0x85,0x5c,0x5c,0xa6,0x69,0x58,0x7f,0xfe,0};
static const unsigned char lock_text_after[]={0xfc,0,0,0,0,0,0,0,0xf0,0x1d,0xf0,0x1e,0xf0,0x1f,0xfe,0};
static const unsigned char text_jp_0[]={0x83,0xfc,0xc2,0xee,0x04,0xa8,0xcf,0x6c,0x6a,0x8b,0x75,0x62,0x66,0xfe,0x00}, text_zh_0[]={0x00,0xfc,0xf0,0x31,0xf0,0x32,0xf0,0x15,0x00,0x00,0x00,0x00,0x00,0xfe,0x00};
static const unsigned char text_jp_1[]={0x09,0xe3,0xa7,0xd1,0xee,0x0c,0xae,0xb1,0x3b,0xe5,0xb3,0x0a,0xfe,0x00}, text_zh_1[]={0x09,0xf0,0x1d,0xf0,0x1e,0xf0,0x33,0xf0,0x34,0x0a,0xfe,0x00,0x00,0x00};
static const unsigned char text_jp_2[]={0x09,0xc4,0x3b,0xcf,0x6f,0xe3,0xa7,0xfe,0x00}, text_zh_2[]={0x09,0xf0,0x35,0xf0,0x36,0xf0,0x1d,0xfe,0x00};
static const unsigned char text_jp_3[]={0xd1,0xee,0x0c,0xae,0xef,0x5e,0xf0,0x45,0x0a,0xfe,0x00}, text_zh_3[]={0xf0,0x31,0xf0,0x1e,0xf0,0x39,0x00,0x00,0x0a,0xfe,0x00};
static const unsigned char term_orig_0[]={0x09,0xc4,0x3b,0xcf,0x6f,0xe3,0xa7,0xfe,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00}, term_local_0[]={0x09,0xef,0xb6,0xef,0xb7,0xef,0xb8,0xef,0xb9,0xef,0xba,0xef,0xbb,0xef,0xbc,0x0a,0xfe,0x00};
static const unsigned char term_orig_1[]={0xd1,0xee,0x0c,0xae,0xef,0x5b,0x0a,0xfe,0x00}, term_local_1[]={0x00,0x00,0x00,0x00,0x00,0x00,0x00,0xfe,0x00};
static const unsigned char term_orig_2[]={0x09,0xac,0x3b,0xe3,0xad,0x3b,0x92,0xe3,0xa7,0x6f,0xfe,0x00,0x00,0x00,0x00,0x00}, term_local_2[]={0x09,0xef,0xc0,0xef,0xc1,0xef,0xc2,0xef,0xbd,0xef,0xc3,0xef,0xbc,0x0a,0xfe,0x00};
static const unsigned char term_orig_3[]={0xd1,0xee,0x0c,0xae,0x83,0xef,0x5e,0xf0,0x45,0x92,0x5d,0x75,0x63,0x0a,0xfe,0x00}, term_local_3[]={0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0xfe,0x00};
static const unsigned char term_orig_4[]={0x09,0xac,0x3b,0xe3,0xb7,0xee,0x07,0xee,0x0c,0xae,0xef,0x5b,0x3c,0x3c,0x3c,0x0a,0xfe,0x00}, term_local_4[]={0x09,0xef,0xc6,0xef,0xc7,0xef,0xc8,0xef,0xc9,0xef,0xc0,0xef,0xc1,0xef,0xc2,0x0a,0xfe,0x00};
static const unsigned char term_orig_5[]={0x00,0x09,0xd1,0xee,0x0c,0xae,0x85,0xef,0x5e,0xf0,0x45,0x61,0x80,0x75,0x62,0x66,0x0a,0xfe,0x00}, term_local_5[]={0x00,0x09,0xef,0xb9,0xef,0xbc,0xef,0xba,0xef,0xc3,0xef,0xca,0x0a,0xfe,0x00,0x00,0x00,0x00,0x00};
static const struct native_suit new_text_records[]={{0x0053ae1d,sizeof text_jp_0,text_jp_0,text_zh_0},{0x0053ea74,sizeof text_jp_1,text_jp_1,text_zh_1},{0x0053ea83,sizeof text_jp_2,text_jp_2,text_zh_2},{0x0053ea98,sizeof text_jp_3,text_jp_3,text_zh_3},{0x0053eaa4,sizeof term_orig_0,term_orig_0,term_local_0},{0x0053eaba,sizeof term_orig_1,term_orig_1,term_local_1},{0x0053eac6,sizeof term_orig_2,term_orig_2,term_local_2},{0x0053ead6,sizeof term_orig_3,term_orig_3,term_local_3},{0x0053eae9,sizeof term_orig_4,term_orig_4,term_local_4},{0x0053eafc,sizeof term_orig_5,term_orig_5,term_local_5}};

static unsigned char nearby_localized[sizeof new_text_records/sizeof new_text_records[0]];
static void try_nearby_localized(void){
 for(U i=0;i<sizeof new_text_records/sizeof new_text_records[0];++i){
  const struct native_suit *r=&new_text_records[i];U old,ignored;
  if(!writer_readable(r->address,r->n,0x00400000)||!writer_equal(r->address,r->before,r->n)||!VirtualProtect((void*)r->address,r->n,4,&old))continue;
  for(U j=0;j<r->n;++j)((volatile unsigned char*)r->address)[j]=r->after[j];
  if(!VirtualProtect((void*)r->address,r->n,old,&ignored)){
   for(U j=0;j<r->n;++j)((volatile unsigned char*)r->address)[j]=r->before[j];
   VirtualProtect((void*)r->address,r->n,old,&ignored);continue;
  }
  nearby_localized[i]=1;
  OutputDebugStringA(i==0?"RE2-ARCHIVE exact suffix localized":"RE2-CONSOLE exact caption localized");
 }
}

static void try_lock_text(void){
 if(lock_text_attempted||!write_enabled)return;
 lock_text_attempted=1;
 U old,dummy,i;
 if(!writer_readable(lock_text_src,sizeof lock_text_before,0x00400000)||
    !writer_equal(lock_text_src,lock_text_before,sizeof lock_text_before)||
    !VirtualProtect((void*)lock_text_src,sizeof lock_text_before,4,&old))return;
 for(i=0;i<sizeof lock_text_after;++i)((volatile unsigned char*)lock_text_src)[i]=lock_text_after[i];
 if(!VirtualProtect((void*)lock_text_src,sizeof lock_text_before,old,&dummy)){
  for(i=0;i<sizeof lock_text_before;++i)((volatile unsigned char*)lock_text_src)[i]=lock_text_before[i];
  VirtualProtect((void*)lock_text_src,sizeof lock_text_before,old,&dummy);return;
 }
 lock_text_enabled=1;try_suit_hints();try_reverse_lock();try_desk_lock();try_nearby_localized();
 OutputDebugStringA("RE2-LOCK exact original record localized");
}

struct ArchiveTitle { U id, address, orig_len, glyph_count; unsigned char orig[32], name[41], uv[20][2]; };
#include "document-title-render.inc"
static const struct ArchiveTitle *archive_name;
static Obj* archive_atlas;
static unsigned char archive_pixels[256*256*4],archive_mask[256][32];
static I archive_atlas_ready(Obj*s){
 if(archive_atlas)return 1;
 if(!exact_file("private-document-names.bgra",archive_pixels,sizeof archive_pixels))return 0;
 Obj*tex=0;Lock l;
 if(((MakeTexture)s->vt[23])(s,256,256,1,0,21,1,&tex,0)<0||!tex)return 0;
 if(((LockProc)tex->vt[19])(tex,0,&l,0,0)<0){((U0)tex->vt[2])(tex);return 0;}
 if(!l.bits||l.pitch<1024){((UnlockProc)tex->vt[20])(tex,0);((U0)tex->vt[2])(tex);return 0;}
 for(U y=0;y<256;++y){
  for(U x=0;x<1024;++x)l.bits[y*l.pitch+x]=archive_pixels[y*1024+x];
  for(U x=0;x<256;++x)if(archive_pixels[4*(y*256+x)+3])archive_mask[y][x>>3]|=1U<<(x&7);
 }
 if(((UnlockProc)tex->vt[20])(tex,0)<0){((U0)tex->vt[2])(tex);return 0;}
 archive_atlas=tex;return 1;
}

static void terminal_shift_quad(float out[6][8],const void *mem,I shift_x,I shift_y){
 const U(*src)[8]=mem;
 for(U k=0;k<6;++k){
  for(U j=0;j<8;++j)((U*)out[k])[j]=src[k][j];
  out[k][0]+=shift_x;out[k][1]+=shift_y;
 }
}

struct term_choice_cell { unsigned short x; unsigned char u,v,glyph,new_x_div2; };
static const struct term_choice_cell choice_green[]={
 {67,196,196,3,132},{95,126,182,4,146},{123,70,70,5,160},{151,140,154,6,174},
 {179,70,70,7,188},{207,154,196,255,0},{235,154,154,255,0},{263,70,70,255,0}
};
static const struct term_choice_cell choice_white[]={
 {291,70,126,0,90},{319,224,224,1,104},{347,224,84,2,118},{375,126,112,8,202},
 {403,126,98,9,216},{431,28,98,255,0},{459,126,42,255,0}
};
static const struct term_choice_cell choice_buttons[]={
 {375,238,56,10,0},{403,154,70,255,0},{431,98,84,255,0},
 {515,84,56,11,0},{543,42,84,255,0}
};
static const struct term_choice_cell* choice_cell(const struct term_choice_cell *cells,U count,I x,U u,U v){
 for(U k=0;k<count;++k)if(cells[k].x==x&&cells[k].u==u&&cells[k].v==v)return &cells[k];
 return 0;
}
/* Exact Leon terminal interaction. Never mutate the shared item-use record or game choices. */
static I terminal_choice_draw(Obj*s,U type,U n,const void *mem,U stride,U curr,U u,U v,I *rv){
 static const unsigned char native[]={0xf9,1,0xf8,0,0xf9,0,0x83,0xee,0x22,0x58,0x75,0x63,0x5c,0x1b,0xfc,0xfb,0,0xfe,0};
 static U active_at;static I active;static U observed;
 if(desired!=0x2000||curr!=0x0053a756||!nearby_localized[9]){active=0;return 0;}
 const float*p=mem;I x=(I)p[0],y=(I)p[1];U col=((const U*)mem)[4];
 const struct term_choice_cell*r=0;U now=GetTickCount();
 if(col==0xff00c80a&&y==369){
  r=choice_cell(choice_green,sizeof choice_green/sizeof choice_green[0],x,u,v);
  if(r){
   if(!writer_readable(curr,sizeof native,0x00400000)||!writer_equal(curr,native,sizeof native)){active=0;return 0;}
  }else{active=0;return 0;}
 }else if(col==0xffffffff&&active&&now-active_at<=125){
  if(y==369)r=choice_cell(choice_white,sizeof choice_white/sizeof choice_white[0],x,u,v);
  /* Preserve original Yes and No. */
 }
 if(!r)return 0;
 Obj *old=(Obj*)active_tex;U fvf=0;Desc sz;
 if(((GetFVF)s->vt[90])(s,&fvf)<0||(fvf&0x00e)!=4||
    ((U0)old->vt[10])(old)!=3||((Describe)old->vt[17])(old,0,&sz)<0||sz.width!=256||sz.height!=256)return 0;
 if(col==0xff00c80a){active=1;active_at=now;}
 if(r->glyph==255){*rv=0;return 1;}
 float q[6][8];
 terminal_shift_quad(q,mem,y==369?(I)r->new_x_div2*2-x:0,0);
 for(U k=0;k<6;++k){
  q[k][6]+=(float)((I)r->glyph*14-(I)u)/256.0f;
  q[k][7]+=(float)(168-(I)v)/256.0f;
 }
 if(real_bind(s,0,write_atlas)<0)return 0;
 *rv=draw_desc_masked(s,type,n,q,stride,writer_mask);
 if(real_bind(s,0,old)<0)failure("RE2-BANK fatal restore after terminal choice glyph");
 U bit=1U<<r->glyph;
 if(!(observed&bit)){observed|=bit;char log[]="RE2-TERM-LOCALIZED choice glyph 00000000";item_hex(log+32,r->glyph);OutputDebugStringA(log);}
 return 1;
}

static I writer_draw(Obj*s,U type,U n,const void *mem,U stride,I *rv){
 if(!write_enabled||!active_tex||s!=owner||!mem||type!=4||n!=2||stride!=32||!writer_readable(writer_current,4,0))return 0;
 U curr=*(volatile U*)writer_current;
 I lock_active=lock_text_enabled&&curr>=lock_text_src&&curr<lock_text_src+sizeof lock_text_before;
 I diamond_active=0;for(U k=0;k<4;k++)if(suit_on[k]&&curr>=native_suits[k].address&&curr<native_suits[k].address+native_suits[k].n)diamond_active=1;
 I reverse=reverse_lock_active&&curr>=reverse_lock_addr&&curr<reverse_lock_addr+sizeof reverse_before;
 I desk=0;for(U k=0;k<2;++k)if(desk_ok[k]&&curr>=desk_records[k].address&&curr<desk_records[k].address+desk_records[k].n)desk=1;
 I scoped_text=0;
 for(U i=0;i<sizeof new_text_records/sizeof new_text_records[0];++i){
  const struct native_suit*r=&new_text_records[i];
  if(nearby_localized[i]&&((i==0&&curr==0x0053ae15U)||(curr>=r->address&&curr<r->address+r->n)))scoped_text=1;
 }
 I term=terminal_native_frame&&nearby_localized[1]&&(desired==0x2000||desired==0x2001)&&curr==0x0090dfc0;
 I term_released=terminal_native_frame&&nearby_localized[9]&&(desired==0x2000||desired==0x2001)&&curr==0x0053a756;
 lock_active|=diamond_active||reverse||desk||scoped_text||term||term_released;
 if((curr<writer_src||curr>=writer_end)&&!lock_active)return 0;
 const float *p=mem;
 if(!(p[6]>=0.0f&&p[6]<1.0f&&p[7]>=0.0f&&p[7]<1.0f))return 0;
 U u=(U)(p[6]*256.0f),v=(U)(p[7]*256.0f);
 if(term_released&&terminal_choice_draw(s,type,n,mem,stride,curr,u,v,rv))return 1;
 I own=0, shift_x=0,shift_y=0,terminal_quote=0;
 for(U k=0;k<sizeof write_uv/sizeof write_uv[0];++k)
  if(write_uv[k][0]==u&&write_uv[k][1]==v){own=1;break;}
 if(diamond_active){
  if(u==196&&v==210)own=1;
  if(u==210&&v==210)own=1;
  if(u==224&&v==210)own=1;
  if(u==238&&v==210)own=1;
  if(u==0&&v==224)own=1;
  if(u==14&&v==224)own=1;
  if(u==28&&v==224)own=1;
  if(u==42&&v==224)own=1;
  if(u==56&&v==224)own=1;
  if(u==70&&v==224)own=1;
  if(u==84&&v==224)own=1;
  if(u==98&&v==224)own=1;
  static I seen;if(!seen&&own){seen=1;OutputDebugStringA("RE2-LOCK suit record rendered");}
 }
 if(desk){
  if(u==154&&v==224)own=1;
  if(u==168&&v==224)own=1;
  static I shown;if(own&&!shown){shown=1;OutputDebugStringA("RE2-LOCK desk Chinese drawn");}
 }
 if(term){
  own=0;I x=(I)p[0],y=(I)p[1];
  /* Native startup room record shares the terminal message pointer.
     Its newly centered coordinates and atlas cells identify it exactly;
     leave it in the room font and keep its original branch controls. */
  if(y==369&&((const U*)mem)[4]==0xffffffff&&
    ((x==207&&u==154&&v==70)||(x==235&&u==14&&v==140)||
    (x==263&&u==238&&v==126)||(x==291&&u==98&&v==238)||
    (x==319&&u==56&&v==140)||(x==347&&u==0&&v==140)||
    (x==375&&u==126&&v==42)))return 0;
  static U terminal_stage_at=0,terminal_stage=0;
  U now=GetTickCount();
  if(y==369&&((const U*)mem)[4]==0xffffffff){
   if(x==123&&u==28&&v==140&&nearby_localized[4]){terminal_stage=1;terminal_stage_at=now;}
   if(x==179&&u==168&&v==140&&nearby_localized[6]){terminal_stage=2;terminal_stage_at=now;}
  }
  if(y==369&&((const U*)mem)[4]==0xffffffff){
   if(nearby_localized[4]&&v==140&&((x==123&&u==28)||(x==151&&u==42)||(x==179&&u==56)||(x==207&&u==70)||(x==235&&u==84)||(x==263&&u==98)||(x==291&&u==112)))shift_x=98;
   if(nearby_localized[6]&&v==140&&((x==179&&u==168)||(x==207&&u==182)||(x==235&&u==196)||(x==263&&u==126)||(x==291&&u==210)||(x==319&&u==112)))shift_x=54;
   if(terminal_stage&&now-terminal_stage_at<=125&&v==28){
    if(terminal_stage==1&&((x==95&&u==126)||(x==319&&u==140))){shift_x=98;terminal_quote=1;}
    if(terminal_stage==2&&((x==151&&u==126)||(x==347&&u==140))){shift_x=54;terminal_quote=1;}
   }
   if(shift_x)shift_y=32;
  }
  /* Suppress only the proven duplicate quads, following the matching
     private record's distinctive first glyph within this room. */
  if(terminal_stage&&now-terminal_stage_at<=125&&y==401&&((const U*)mem)[4]==0xffffffff){
   I extra=terminal_stage==1?
    ((x==67&&u==84&&v==140)||(x==95&&u==98&&v==140)||
     (x==123&&u==112&&v==140)||(x==151&&u==140&&v==28)):
    ((x==67&&u==112&&v==168)||(x==95&&u==140&&v==28));
   if(extra){
    static U noted;
    if(!(noted&(1U<<terminal_stage))){noted|=1U<<terminal_stage;OutputDebugStringA(terminal_stage==1?"RE2-TERM-LOCALIZED duplicate lock row suppressed":"RE2-TERM-LOCALIZED duplicate guide row suppressed");}
    *rv=0;return 1;
   }
  }
  if(y==401&&((const U*)mem)[4]==0xffffffff&&((x==207&&u==154&&v==210)||(x==235&&u==168&&v==210)||(x==263&&u==210&&v==224)||(x==291&&u==224&&v==224)))own=1;

  if(((const U*)mem)[4]==0xffffffff){
   static const unsigned short revisit[][7]={
    {123,369,238,224,249,70,140},
    {151,369,0,238,277,112,140},
    {179,369,154,210,305,84,140},
    {403,401,182,224,333,210,140},
    {431,401,168,210,361,56,154},
    {459,401,42,238,0,0,0},
    {543,401,140,28,389,140,28}
   };
   static U revisit_at;
   for(U k=0;k<sizeof revisit/sizeof revisit[0];++k){
    const unsigned short*r=revisit[k];
    if(x==r[0]&&y==r[1]&&u==r[2]&&v==r[3]){
     revisit_at=now;
     if(k==5){*rv=0;return 1;}
     float q[6][8];terminal_shift_quad(q,mem,r[4]-x,401-y);
     Obj *nativetex=(Obj*)active_tex;U fvf=0;Desc size;
     if(((GetFVF)s->vt[90])(s,&fvf)<0||(fvf&0x00e)!=4||
      ((Describe)nativetex->vt[17])(nativetex,0,&size)<0||size.width!=256||size.height!=256)return 0;
     if(k==6){*rv=raw_dpu(s,type,n,q,stride);return 1;}
     if(real_bind(s,0,write_atlas)<0)return 0;
     for(U g=0;g<6;++g){q[g][6]+=((I)r[5]-(I)u)/256.0f;q[g][7]+=((I)r[6]-(I)v)/256.0f;}
     *rv=draw_desc_masked(s,type,n,q,stride,writer_mask);
     if(real_bind(s,0,nativetex)<0)failure("RE2-BANK fatal terminal repeat restore");
     static I noted;if(!noted){noted=1;OutputDebugStringA("RE2-TERM repeated visit caption repaired");}
     return 1;
    }
   }
   if(revisit_at&&now-revisit_at<100&&x==95&&y==369&&u==126&&v==28){
    float q[6][8];terminal_shift_quad(q,mem,126,32);*rv=raw_dpu(s,type,n,q,stride);return 1;
   }
  }
  static I term_seen;if(own&&!term_seen){term_seen=1;OutputDebugStringA("RE2-CONSOLE guarded terminal name draw");}
  if(!own&&(y==369||y==401)&&((const U*)mem)[4]==0xffffffff&&((u==28&&v==140)||(u==42&&v==140)||(u==56&&v==140)||(u==70&&v==140)||(u==84&&v==140)||(u==98&&v==140)||(u==112&&v==140)||(u==126&&v==140)||(u==140&&v==140)||(u==154&&v==140)||(u==168&&v==140)||(u==182&&v==140)||(u==196&&v==140)||(u==210&&v==140)||(u==224&&v==140)||(u==238&&v==140)||(u==0&&v==154)||(u==14&&v==154)||(u==28&&v==154)||(u==42&&v==154)||(u==56&&v==154)))own=1;
  static I terminal_seen;if(own&&y==369&&!terminal_seen){terminal_seen=1;OutputDebugStringA("RE2-TERM-LOCALIZED state caption drawn");}
  if(!own&&!terminal_quote)return 0;
 }

 if(term_released){
  I x=(I)p[0],y=(I)p[1];
  own=y==401&&((const U*)mem)[4]==0xffffffff&&
   ((x==151&&u==70&&v==140)||(x==179&&u==112&&v==140)||(x==207&&u==84&&v==140)||
    (x==235&&u==210&&v==140)||(x==263&&u==56&&v==154));
  static U release_at;U now=GetTickCount();
  if(own){release_at=now;shift_x=100;}
  if(!own&&release_at&&now-release_at<=125&&y==401&&v==28&&((const U*)mem)[4]==0xffffffff&&((x==123&&u==126)||(x==291&&u==140))){
   terminal_quote=1;shift_x=100;
  }
  if(!own&&!terminal_quote)return 0;
  static I released_seen;if(!released_seen){released_seen=1;OutputDebugStringA("RE2-TERM-LOCALIZED guarded released status drawn");}
 }
 I archive_ink=0;
 if(scoped_text&&curr==0x0053ae15&&archive_name&&((const U*)mem)[4]==0xff00c80a){
  for(U k=0;k<archive_name->glyph_count;++k)
   if(u==archive_name->uv[k][0]&&v==archive_name->uv[k][1]){archive_ink=1;break;}
  own=archive_ink;
 }
 if(scoped_text&&((const U*)mem)[4]!=0xff00c80a){
  if(u==0&&v==238)own=1;
  if(u==42&&v==210)own=1;
  if(u==42&&v==238)own=1;
  if(u==154&&v==210)own=1;
  if(u==168&&v==210)own=1;
  if(u==182&&v==224)own=1;
  if(u==196&&v==224)own=1;
  if(u==210&&v==224)own=1;
  if(u==224&&v==224)own=1;
  if(u==238&&v==224)own=1;
  static I seen;if(own&&!seen){seen=1;OutputDebugStringA("RE2-LOCAL-TEXT private caption drawn");}
 }
 if(reverse){
  if(u==112&&v==224)own=1;
  if(u==126&&v==224)own=1;
  if(u==140&&v==224)own=1;
  static I shown;if(own&&!shown){shown=1;OutputDebugStringA("RE2-LOCK reverse-side Chinese drawn");}
 }
 if(!own&&!terminal_quote)return 0;
 static I visible;
 Obj *old=(Obj*)active_tex;U fvf=0;Desc sz;
 if(((GetFVF)s->vt[90])(s,&fvf)<0||(fvf&0x00e)!=4||
    ((U0)old->vt[10])(old)!=3||((Describe)old->vt[17])(old,0,&sz)<0||sz.width!=256||sz.height!=256)return 0;
 float shifted[6][8];
 if(shift_x||shift_y){terminal_shift_quad(shifted,mem,shift_x,shift_y);mem=shifted;}
 if(terminal_quote){*rv=raw_dpu(s,type,n,mem,stride);return 1;}
 if(archive_ink&&!archive_atlas_ready(s))return 0;
 if(real_bind(s,0,archive_ink?archive_atlas:write_atlas)<0)return 0;
 *rv=draw_desc_masked(s,type,n,mem,stride,archive_ink?archive_mask:writer_mask);
 if(archive_ink){
  static unsigned char shown[25];
  U j=archive_name->id-0x68;
  if(!shown[j]){shown[j]=1;char log[]="RE2-ARCHIVE native green title drawn 00000000";item_hex(log+37,archive_name->id);OutputDebugStringA(log);}
 }
 if(real_bind(s,0,old)<0)failure("RE2-BANK fatal restore after private typewriter glyph");
 static I lock_visible;
 if(lock_active&&!lock_visible){lock_visible=1;OutputDebugStringA("RE2-LOCK native draw using private glyphs");}
 if(!lock_active&&!visible){visible=1;OutputDebugStringA("RE2-WRITER private glyph draw matched native pointer");}
 return 1;
}
static I draw_name_mask(Obj*s,U type,const void*mem,U stride){
 static I logged;
 if(!logged){logged=1;OutputDebugStringA("RE2-NAME-MASK private item name pass");}
 if(type==4)return draw_desc_masked(s,4,2,mem,stride,name_mask);
 U v[6][8];
 static const unsigned char indices[2][6]={{0,1,2,2,1,3},{0,1,2,0,2,3}};
 const U (*old)[8]=mem;
 for(U k=0;k<6;++k)for(U i=0;i<8;++i)v[k][i]=old[indices[type-5][k]][i];
 return draw_desc_masked(s,4,2,v,stride,name_mask);
}

/* The D3D adapter submits the box's text after native name selection,
 * so the inventory producer ID is no longer live. Match a complete row's
 * exact translated UV sequence; no individual glyph is accepted by itself. */
typedef struct { U u,v; float quad[6][8]; } BoxNameGlyph;
static BoxNameGlyph box_row[16];
static U box_row_used;
static I box_row_next,box_row_y;
static Obj *box_row_tex;
static I box_row_catalog(U count,const BoxNameGlyph *glyphs,const unsigned char **out_u,const unsigned char **out_v);
static I box_name_font(Obj*s,Obj*previous){
 U fvf=0; Desc d;
 return ((GetFVF)s->vt[90])(s,&fvf)>=0&&(fvf&0x00e)==4&&
  ((U0)previous->vt[10])(previous)==3&&((Describe)previous->vt[17])(previous,0,&d)>=0&&
  d.width==256&&d.height==256;
}
static void box_row_flush(Obj*s){
 if(s!=owner)return;
 for(U i=0;i<box_row_used;i++)raw_dpu(s,4,2,box_row[i].quad,32);
 box_row_used=0;
}
static I box_row_capture(Obj*s,U type,U n,const void *mem,U stride,I *result){
 if(s!=owner)return 0;
 if(box_panel_target&&active_tex==box_panel_target){
  box_row_flush(s);box_frame=1;return 0;
 }
 if(!box_frame||!active_tex||!private_item_atlas||!mem||type!=4||n!=2||stride!=32){
  box_row_flush(s);return 0;
 }
 const float(*p)[8]=mem;
 /* Same screen-coordinate envelope as the verified 0.6.2 box draw.
  * The native D3D adapter uses fractional pixel origins. */
 I ix=999,iy=999,X=-999,Y=-999;
 for(U j=0;j<6;j++){
  if(!(p[j][0]>=0&&p[j][0]<480&&p[j][1]>=0&&p[j][1]<480)){
   box_row_flush(s);return 0;
  }
  I px=p[j][0],py=p[j][1];
  if(px<ix)ix=px;if(px>X)X=px;if(py<iy)iy=py;if(py>Y)Y=py;
 }
 /* Measured bounds include rows clipped by the native panel art. */
 I left=iy==349?31:(iy>=45&&iy<=285?27:-1);
 if(!(left>0&&ix>=left&&ix<=left+15*28&&X-ix==28&&Y-iy==28&&(ix-left)%28==0)){
  box_row_flush(s);return 0;
 }
 float u=p[0][6],v=p[0][7];
 if(!(u>=0&&u<1&&v>=0&&v<1)){box_row_flush(s);return 0;}
 U iu=(U)(u*256),iv=(U)(v*256);
 if(iu+14>256||iv+14>256){box_row_flush(s);return 0;}
 for(U j=0;j<6;j++){
  I px=p[j][0],py=p[j][1];
  if((px!=ix&&px!=X)||(py!=iy&&py!=Y)||
     !(p[j][6]>=0&&p[j][6]<=1&&p[j][7]>=0&&p[j][7]<=1)||
     (U)(p[j][6]*256)!=iu+(px==ix?0:14)||(U)(p[j][7]*256)!=iv+(py==iy?0:14)){
   box_row_flush(s);return 0;
  }
 }
 if(box_row_used&&(box_row_y!=iy||box_row_next!=ix||box_row_tex!=active_tex))
  box_row_flush(s);
 if(!box_row_used){
  box_row_y=iy;box_row_tex=(Obj*)active_tex;
 }
 BoxNameGlyph *g=&box_row[box_row_used++];
 g->u=iu;g->v=iv;
 for(U j=0;j<6;j++)for(U k=0;k<8;k++)((U*)g->quad[j])[k]=((const U*)p[j])[k];
 box_row_next=ix-28;
 *result=0;
 if(ix!=left)return 1;
 const unsigned char *alt_u=0,*alt_v=0;
 I len=box_row_catalog(box_row_used,box_row,&alt_u,&alt_v);
 if(!len||!box_name_font(s,box_row_tex)||
    real_bind(s,0,private_item_atlas)<0){
  box_row_flush(s);return 1;
 }
 /* Preserve native order, geometry, tint and depth. For the longer
  * alternate name, borrow its leftmost quads for the same item. */
 for(U j=box_row_used-(U)len;j<box_row_used;j++){
  float (*q)[8]=box_row[j].quad;
  if(alt_u){
   U k=box_row_used-j-1;
   for(U t=0;t<6;t++){
    q[t][6]=(float)(alt_u[k]+(q[t][0]==q[0][0]?0:14))/256;
    q[t][7]=(float)(alt_v[k]+(q[t][1]==q[0][1]?0:14))/256;
   }
  }
  I rv=draw_name_mask(s,4,q,32);
  if(rv<0)*result=rv;
 }
 box_row_used=0;
 if(real_bind(s,0,box_row_tex)<0)failure("RE2-BANK fatal restore after box row");
 static U seen;
 U bit=left==31?4:(iy<85||iy>245||(iy-85)%40?2:1);
 if(!(seen&bit)){
  seen|=bit;OutputDebugStringA(bit==4?"RE2-BOX-NAMES footer font restored":bit==1?
   "RE2-BOX-NAMES list font restored":"RE2-BOX-NAMES scrolling list font restored");
 }
 if(alt_u){
  U altbit=bit<<3;
  if(!(seen&altbit)){
   seen|=altbit;OutputDebugStringA(bit==4?"RE2-BOX-NAMES red alias footer localized":bit==1?
    "RE2-BOX-NAMES red alias list localized":"RE2-BOX-NAMES red alias localized during scrolling");
  }
 }
 if(left==27&&(iy<85||iy>245)&&!(seen&64)){
  seen|=64;OutputDebugStringA("RE2-BOX-NAMES native viewport edge glyph restored");
 }
 return 1;
}

/* Isolated native pickup: preserve controls, choice, picture, colors and dynamic name. */
static Obj *pickup_atlas;
static I pickup_attempted;
static unsigned char pickup_ram[256*256*4], pickup_mask[256][32];
static const U pickup_confirm_src=0x0053ad48, pickup_acquire_src=0x0053add1;
static const unsigned char pickup_confirm_before[]={0x03,0xf9,0x01,0xf8,0x00,0xf9,0x00,0x04,0xfc,
 0x83,0xef,0x61,0x7e,0x75,0x63,0x5c,0x1b,0xfc,0xf5,0xf5,0xf5,0xf5,0xf5,0xf5,0xfb,0x80,0xfe,0x00};
static const unsigned char pickup_acquire_before[]={0x03,0xf9,0x01,0xf8,0x00,0xf9,0x00,0x04,0x83,0xfc,
 0xef,0x61,0x7e,0x75,0x62,0x66,0xfe,0x00};
static const unsigned char pickup_confirm_after[]={0xf0,0x24,0xf0,0x25,0xf0,0x26,0x1b,0x00};
static const unsigned char pickup_acquire_after[]={0x00,0xfc,0xf0,0x27,0xf0,0x28,0xf0,0x29};
static const unsigned char pickup_uv[6][2]={{0,224},{14,224},{28,224},{42,224},{56,224},{70,224}};
static void try_pickup(Obj*s){
 if(pickup_attempted||!writer_current||!active_chapter)return;
 pickup_attempted=1;
 if(!writer_readable(pickup_confirm_src,sizeof pickup_confirm_before,0x00400000)||
    !writer_readable(pickup_acquire_src,sizeof pickup_acquire_before,0x00400000)||
    !writer_equal(pickup_confirm_src,pickup_confirm_before,sizeof pickup_confirm_before)||
    !writer_equal(pickup_acquire_src,pickup_acquire_before,sizeof pickup_acquire_before)||
    !exact_file("private-pickup.bgra",pickup_ram,sizeof pickup_ram))return;
 static const unsigned short empty_box_ink[]={0,192,8190,8190,6438,3900,3100,2044,2040,192,192,8190,8188,0};
 for(U y=0;y<14;++y)for(U x=0;x<14;++x)if(empty_box_ink[y]&(1U<<x)){
  unsigned char*g=pickup_ram+4*(256*y+x);g[0]=g[1]=g[2]=g[3]=255;
 }
 for(U y=0;y<256;++y)for(U x=0;x<256;++x)
  if(pickup_ram[4*(256*y+x)+3])pickup_mask[y][x>>3]|=1<<(x&7);
 Lock p;Obj*a=0;U old,dummy;
 if(((MakeTexture)s->vt[23])(s,256,256,1,0,21,1,&a,0)<0||!a)return;
 if(((LockProc)a->vt[19])(a,0,&p,0,0)<0)goto failed;
 if(p.pitch<1024||!p.bits){((UnlockProc)a->vt[20])(a,0);goto failed;}
 for(U y=0;y<256;++y)for(U x=0;x<1024;++x)p.bits[y*p.pitch+x]=pickup_ram[y*1024+x];
 if(((UnlockProc)a->vt[20])(a,0)<0)goto failed;
 U span=(pickup_acquire_src+sizeof pickup_acquire_before)-pickup_confirm_src;
 if((pickup_confirm_src>>12)!=((pickup_acquire_src+sizeof pickup_acquire_before-1)>>12)||
    !VirtualProtect((void*)pickup_confirm_src,span,4,&old))goto failed;
 for(U i=0;i<sizeof pickup_confirm_after;++i)((volatile unsigned char*)pickup_confirm_src)[9+i]=pickup_confirm_after[i];
 for(U i=0;i<sizeof pickup_acquire_after;++i)((volatile unsigned char*)pickup_acquire_src)[8+i]=pickup_acquire_after[i];
 if(!VirtualProtect((void*)pickup_confirm_src,span,old,&dummy)){
  for(U i=0;i<sizeof pickup_confirm_after;++i)((volatile unsigned char*)pickup_confirm_src)[9+i]=pickup_confirm_before[9+i];
  for(U i=0;i<sizeof pickup_acquire_after;++i)((volatile unsigned char*)pickup_acquire_src)[8+i]=pickup_acquire_before[8+i];
  VirtualProtect((void*)pickup_confirm_src,span,old,&dummy);
  goto failed;
 }
 pickup_atlas=a;OutputDebugStringA("RE2-PICK exact Chinese text records active");return;
 failed: ((U0)a->vt[2])(a);
}
/* Exact native item question in its own record. Leaves the native cursor,
   branch handling and selection region alone. Same glyphs as the console. */

/* Reserved native chest rows. Match stock coordinates, white color and
   all per-character texture dimensions; never modify the item or slot data. */
static I box_empty_draw(Obj*s,U type,U n,const void *mem,U stride,I*rv){
 static const unsigned char glyphs[6][3]={{23,28,84},{45,42,84},{77,210,70},{91,112,84},{107,154,70},{131,14,84}};
 if(!box_frame||!pickup_atlas||s!=owner||!active_tex||!mem||type!=4||n!=2||stride!=32||((const U*)mem)[4]!=0xffffffff)return 0;
 const float(*p)[8]=mem;
 if(p[0][0]<23||p[0][0]>=132||p[0][1]<85||p[0][1]>=246||p[0][6]<0||p[0][6]>=1||p[0][7]<0||p[0][7]>=1)return 0;
 U x=(U)p[0][0],y=(U)p[0][1];
 if((y-85)%40)return 0;
 U u=(U)(p[0][6]*256+.01f),v=(U)(p[0][7]*256+.01f);
 U k=0;while(k<6&&(glyphs[k][0]!=x||glyphs[k][1]!=u||glyphs[k][2]!=v))++k;
 if(k==6)return 0;
 if(p[1][0]-p[0][0]<27||p[1][0]-p[0][0]>29||p[2][1]-p[0][1]<27||p[2][1]-p[0][1]>29||
    (U)(p[1][6]*256+.01f)!=u+14||(U)(p[2][7]*256+.01f)!=v+14)return 0;
 Obj *old=(Obj*)active_tex;U fvf=0;Desc d;
 if(((GetFVF)s->vt[90])(s,&fvf)<0||(fvf&0x00e)!=4||((U0)old->vt[10])(old)!=3||
    ((Describe)old->vt[17])(old,0,&d)<0||d.width!=256||d.height!=256)return 0;
 if(k){*rv=0;return 1;}
 if(real_bind(s,0,pickup_atlas)<0)return 0;
 float q[6][8];terminal_shift_quad(q,mem,4,0);
 for(U j=0;j<6;++j){q[j][6]-=u/256.0f;q[j][7]-=v/256.0f;}
 *rv=draw_desc_masked(s,type,n,q,stride,pickup_mask);
 if(real_bind(s,0,old)<0)failure("RE2-BANK fatal restore after chest empty glyph");
 static I once;if(!once++){OutputDebugStringA("RE2-BOX empty slot Chinese");once=1;}
 return 1;
}
static I pickup_choice_draw(Obj*s,U type,U n,const void*mem,U stride,I*rv){
 static const struct term_choice_cell cells[]={
 {199,238,56,10,0},{227,154,70,255,0},{255,98,84,255,0},{339,84,56,11,0},{367,42,84,255,0}
 };
 if(!write_atlas||!pickup_atlas||s!=owner||!active_tex||!mem||type!=4||n!=2||stride!=32||
    !writer_readable(writer_current,4,0)||*(volatile U*)writer_current!=pickup_confirm_src)return 0;
 const float(*p)[8]=mem;
 if(p[0][1]<412||p[0][1]>=442||((const U*)mem)[4]!=0xffffffff||p[0][6]<0||p[0][6]>=1||p[0][7]<0||p[0][7]>=1)return 0;
 float x=700,y=500,X=-1,Y=-1,u=2,v=2,Ux=-1,Vy=-1;
 for(U j=0;j<6;++j){
  if(p[j][0]<x)x=p[j][0];if(p[j][0]>X)X=p[j][0];
  if(p[j][1]<y)y=p[j][1];if(p[j][1]>Y)Y=p[j][1];
  if(p[j][6]<u)u=p[j][6];if(p[j][6]>Ux)Ux=p[j][6];
  if(p[j][7]<v)v=p[j][7];if(p[j][7]>Vy)Vy=p[j][7];
 }
 if((U)y!=413||(U)(Y-y+.01f)!=28||(U)(X-x+.01f)!=28||
    (U)((Ux-u)*256+.01f)!=14||(U)((Vy-v)*256+.01f)!=14)return 0;
 const struct term_choice_cell *t=choice_cell(cells,sizeof cells/sizeof cells[0],(I)x,(U)(u*256+.01f),(U)(v*256+.01f));
 if(!t)return 0;
 Obj*old=(Obj*)active_tex; U fvf=0; Desc size;
 if(((GetFVF)s->vt[90])(s,&fvf)<0||(fvf&0x00e)!=4||((U0)old->vt[10])(old)!=3||
   ((Describe)old->vt[17])(old,0,&size)<0||size.width!=256||size.height!=256)return 0;
 if(t->glyph==255){*rv=0;return 1;}
 if(real_bind(s,0,write_atlas)<0)return 0;
 float q[6][8];terminal_shift_quad(q,mem,3,0);
 for(U j=0;j<6;++j){q[j][6]+=((I)t->glyph*14-(I)t->u)/256.0f;q[j][7]+=(168-(I)t->v)/256.0f;}
 *rv=draw_desc_masked(s,type,n,q,stride,writer_mask);
 if(real_bind(s,0,old)<0)failure("RE2-BANK fatal restore after localized pickup choice");
 static U seen; U bit=1U<<t->glyph;
 if(!(seen&bit)){seen|=bit;OutputDebugStringA(t->glyph==10?"RE2-PICK choice yes Chinese":"RE2-PICK choice no Chinese");}
 return 1;
}
static I pickup_draw(Obj*s,U type,U n,const void*mem,U stride,I *rv){
 if(!pickup_atlas||s!=owner||!active_tex||!mem||type!=4||n!=2||stride!=32||!writer_readable(writer_current,4,0))return 0;
 const float *p=mem;
 if(!(p[6]>=0&&p[6]<1&&p[7]>=0&&p[7]<1))return 0;
 U u=(U)(p[6]*256),v=(U)(p[7]*256),hit=6;
 for(U i=0;i<6;++i)if(pickup_uv[i][0]==u&&pickup_uv[i][1]==v){hit=i;break;}
 if(hit==6)return 0;
 I x0=999,y0=999,x1=-999,y1=-999;
 for(U j=0;j<6;++j){
  const float*p=(const float*)((const unsigned char*)mem+j*stride);
  if(!(p[0]>=0&&p[0]<500&&p[1]>=0&&p[1]<500))return 0;
  I x=(I)p[0],y=(I)p[1];if(x<x0)x0=x;if(x>x1)x1=x;if(y<y0)y0=y;if(y>y1)y1=y;
 }
 if(x0<24||x0>120||y0!=381||x1-x0!=28||y1-y0!=28||((const U*)mem)[4]!=0xffffffff)return 0;
 U ptr=*(volatile U*)writer_current,start=hit<3?pickup_confirm_src:pickup_acquire_src;
 U len=hit<3?sizeof pickup_confirm_before:sizeof pickup_acquire_before;
 static U seen;
 if(!(seen&(1U<<(hit+8)))){
  seen|=1U<<(hit+8);
  char l[]="RE2-PICK Chinese quad ptr 00000000";item_hex(l+26,ptr);OutputDebugStringA(l);
 }
 if(ptr<start||ptr>=start+len)return 0;
 Obj *old=(Obj*)active_tex;U fvf=0;Desc sz;
 if(((GetFVF)s->vt[90])(s,&fvf)<0||(fvf&0x00e)!=4||
    ((U0)old->vt[10])(old)!=3||((Describe)old->vt[17])(old,0,&sz)<0||sz.width!=256||sz.height!=256)return 0;
 if(real_bind(s,0,pickup_atlas)<0)return 0;
 *rv=draw_desc_masked(s,type,n,mem,stride,pickup_mask);
 if(real_bind(s,0,old)<0)failure("RE2-BANK fatal restore after private pickup glyph");
 U bit=hit<3?1:2;
 if(!(seen&bit)){seen|=bit;OutputDebugStringA(hit<3?"RE2-PICK Chinese confirm drawn":"RE2-PICK Chinese acquired drawn");}
 return 1;
}
/* Isolated native dynamic pickup name, exact dual-actor F8 callsites. */
typedef unsigned char B;
typedef struct {U id,n;B name[33],u[16],v[16];} Label;
#include "pickup-inventory-labels.inc"
/* Alias tag 6 is the native identified name for item 0x33. Match the
 * complete stock run and verify this exact executable is currently
 * selecting that alternate string for this item. */
static I box_red_alias_active(void){
 static const unsigned char lead[]={0x56,0x8b,0x74,0x24,0x08,0x81,0xe6,0xff,0x00,0x00,0x00,0x33,0xc0,0x57,0x8a,0x04,0xf5};
 static const unsigned char jp[]={0xe4,0x3b,0xdb,0xd4,0xc0,0x3b,0xba,0xf7};
 const U text=0x00539db1;
 U fn=writer_current==0x00990874?0x004c9950:writer_current==0x009908d4?0x004c9bf0:0;
 if(!fn||!writer_readable(fn,0x51,0x00400000)||!writer_equal(fn,lead,sizeof lead)||
    !writer_readable(text,sizeof jp,0x00400000)||!writer_equal(text,jp,sizeof jp))return 0;
 const unsigned char *p=(const void*)fn;
 U tag=*(const U*)(p+sizeof lead)+0x33*8;
 if(!writer_readable(tag,1,0x00400000)||*(const unsigned char*)tag!=6)return 0;
 typedef const unsigned char *(*Lookup)(U);
 return (U)((Lookup)fn)(0x33)==text;
}
static I box_row_catalog(U count,const BoxNameGlyph *glyphs,
 const unsigned char **out_u,const unsigned char **out_v){
 static const unsigned char red_jp_u[]={168,70,42,196,168,70,84},red_jp_v[]={196,70,196,182,168,70,168};
 if(count==sizeof red_jp_u){
  U j=0;
  while(j<count&&red_jp_u[j]==glyphs[count-j-1].u&&red_jp_v[j]==glyphs[count-j-1].v)++j;
  if(j==count){
   if(!box_red_alias_active())return 0;
   for(U i=0;i<sizeof labels/sizeof labels[0];i++)if(labels[i].id==0x33){
    *out_u=labels[i].u;*out_v=labels[i].v;return labels[i].n;
   }
   return 0;
  }
 }
 for(U i=0;i<sizeof labels/sizeof labels[0];++i){
  const Label *name=&labels[i];
  if(count!=name->n)continue;
  U j=0;
  while(j<count&&name->u[j]==glyphs[count-j-1].u&&name->v[j]==glyphs[count-j-1].v)++j;
  if(j==count)return count;
 }
 return 0;
}


/* After red item 0x33 is identified, the native inventory also submits its
 * seven-glyph stock alias after the ordinary item-ID scope has expired.
 * Accept only that exact, right-to-left standalone ITEM footer line. */
static float inventory_alias_quad[7][6][8];
static U inventory_alias_n;
static Obj *inventory_alias_tex;
static void inventory_alias_flush(Obj*s){
 if(s!=owner)return;
 for(U j=0;j<inventory_alias_n;++j)raw_dpu(s,4,2,inventory_alias_quad[j],32);
 inventory_alias_n=0;
}
static I inventory_alias_glyph(const float p[6][8],U index){
 static const unsigned char u[]={84,70,168,196,42,70,168};
 static const unsigned char v[]={168,70,168,182,196,70,196};
 I left=199-28*(I)index,right=left+28;
 if(!(p[0][0]>=left&&p[0][0]<left+1&&p[0][1]>=349&&p[0][1]<350))return 0;
 for(U k=0;k<6;k++){
  float x=p[k][0],y=p[k][1];
  I is_right=(x>=right&&x<right+1),is_bottom=(y>=377&&y<378);
  if((!is_right&&!(x>=left&&x<left+1))||(!is_bottom&&!(y>=349&&y<350))||
     ((const U*)p[k])[4]!=0xffffffffU||
     !(p[k][6]>=0&&p[k][6]<=1&&p[k][7]>=0&&p[k][7]<=1)||
     (U)(p[k][6]*256)!=u[index]+(is_right?14:0)||
     (U)(p[k][7]*256)!=v[index]+(is_bottom?14:0))return 0;
 }
 return 1;
}
static I inventory_alias_capture(Obj*s,U type,U n,const void*mem,U stride,I *rv){
 if(s!=owner)return 0;
 if(box_frame||qa_item_live||!private_item_atlas||!active_tex||active_tex==box_panel_target||
    !mem||type!=4||n!=2||stride!=32){
  inventory_alias_flush(s);return 0;
 }
 const float (*p)[8]=mem;
 if(inventory_alias_n&&(active_tex!=inventory_alias_tex||!inventory_alias_glyph(p,inventory_alias_n)))
  inventory_alias_flush(s);
 if(!inventory_alias_n){
  if(!inventory_alias_glyph(p,0)||!box_name_font(s,(Obj*)active_tex))return 0;
  inventory_alias_tex=(Obj*)active_tex;
 }
 float (*dst)[8]=inventory_alias_quad[inventory_alias_n++];
 for(U k=0;k<6;++k)for(U j=0;j<8;++j)((U*)dst[k])[j]=((const U*)p[k])[j];
 *rv=0;
 if(inventory_alias_n<7)return 1;
 const Label*name=0;
 for(U j=0;j<sizeof labels/sizeof labels[0];++j)
  if(labels[j].id==0x33&&labels[j].n==3){name=&labels[j];break;}
 if(!name||!box_red_alias_active()||real_bind(s,0,private_item_atlas)<0){
  inventory_alias_flush(s);return 1;
 }
 for(U j=4;j<7;++j){
  float (*q)[8]=inventory_alias_quad[j];
  U k=6-j;
  for(U h=0;h<6;++h){
   q[h][6]=(float)(name->u[k]+(q[h][0]==q[0][0]?0:14))/256;
   q[h][7]=(float)(name->v[k]+(q[h][1]==q[0][1]?0:14))/256;
  }
  I result=draw_name_mask(s,4,q,32);
  if(result<0)*rv=result;
 }
 inventory_alias_n=0;
 if(real_bind(s,0,inventory_alias_tex)<0)failure("RE2-BANK fatal restore after inventory alias");
 static I seen;
 if(!seen){seen=1;OutputDebugStringA("RE2-ITEM red alias footer localized");}
 return 1;
}

IMP I WIN FlushInstructionCache(P,const void*,U);
IMP P WIN GetCurrentProcess(void);
typedef const B* (*PickupLookup)(U);
static U pickup_live_id;
static U pickup_lookup_site[2],pickup_lookup_target;
static unsigned int pickup_name_sites;
static I pickup_context(void){
 if(!writer_current||!writer_readable(writer_current,4,0))return 0;
 U p=*(volatile U*)writer_current;
 return p==pickup_confirm_src||p==pickup_acquire_src;
}
static const B*key_alias(U,U);
static const B* __attribute__((noinline)) pickup_name_relay(U raw){
 U caller=(U)__builtin_return_address(0);
 if(((caller==pickup_lookup_site[0]+5&&(pickup_name_sites&1))||(caller==pickup_lookup_site[1]+5&&(pickup_name_sites&2)))&&
 writer_readable(writer_current,4,0)){
  const B *small=key_alias(raw,*(volatile U*)writer_current);
  if(small)return small;
 }

 if(writer_current&&writer_readable(writer_current,4,0)&&*(volatile U*)writer_current==0x0053ae15U&&
    ((caller==pickup_lookup_site[0]+5&&(pickup_name_sites&1))||(caller==pickup_lookup_site[1]+5&&(pickup_name_sites&2)))){

  const B* original=((PickupLookup)pickup_lookup_target)(raw);
  archive_name=0;
  if(raw>=0x68&&raw<=0x80){
   const struct ArchiveTitle *q=&archive_titles[raw-0x68];
   if(raw==q->id&&(U)original==q->address&&writer_readable(q->address,q->orig_len,0x00400000)&&writer_equal(q->address,q->orig,q->orig_len)&&archive_atlas_ready(owner)){
    archive_name=q;
    return q->name;
   }
  }
  return original;
 }
 if(((caller==pickup_lookup_site[0]+5&&(pickup_name_sites&1))||
     (caller==pickup_lookup_site[1]+5&&(pickup_name_sites&2)))&&
    pickup_context()&&raw>=1&&raw<=99&&qa_name_atlas_available()){
  for(U i=0;i<sizeof labels/sizeof labels[0];++i)if(labels[i].id==(raw&255)){
   pickup_live_id=(raw&255)+1;
   static unsigned int seen;
   U bit=caller==pickup_lookup_site[0]+5?1:2;
   if(!(seen&bit)){seen|=bit;OutputDebugStringA(bit==1?"RE2-PICK green name exact status caller":"RE2-PICK green name exact choice caller");}
   return labels[i].name;
  }
 }
 return ((PickupLookup)pickup_lookup_target)(raw);
}
static void try_pickup_name(void){
 static I tried;
 if(tried||!pickup_atlas||!private_item_atlas||(writer_current!=0x00990874&&writer_current!=0x009908d4))return;
 tried=1;
 U shift=writer_current==0x009908d4?0x2a0:0;
 pickup_lookup_site[0]=0x004c9207+shift;
 pickup_lookup_site[1]=0x004c9b55+shift;
 pickup_lookup_target=0x004c9950+shift;
 static const B signatures[2][28]={{255,255,255,51,192,138,135,143,59,0,0,80,232,68,7,0,0,131,196,4,139,240,233,46,255,255,255,139},{1,0,0,51,192,138,131,143,59,0,0,80,232,246,253,255,255,131,196,4,139,248,233,63,1,0,0,139}};
 for(U i=0;i<2;++i){
  U a=pickup_lookup_site[i];U prev=0,dummy;
  if(!writer_readable(a-12,28,0x00400000)||!writer_equal(a-12,signatures[i],28))continue;
  B*p=(B*)a;
  if(!VirtualProtect(p+1,4,0x40,&prev))continue;
  U dst=(U)pickup_name_relay-(a+5);
  for(U j=0;j<4;++j)p[1+j]=(B)(dst>>(8*j));
  if(!FlushInstructionCache(GetCurrentProcess(),p+1,4)||!VirtualProtect(p+1,4,prev,&dummy)){
   for(U j=0;j<4;++j)p[1+j]=signatures[i][13+j];
   FlushInstructionCache(GetCurrentProcess(),p+1,4);
   VirtualProtect(p+1,4,prev,&dummy);
   continue;
  }
  pickup_name_sites|=1U<<i;
 }
 if(pickup_name_sites)OutputDebugStringA(shift?"RE2-PICK Claire exact name lookup armed":"RE2-PICK Leon exact name lookup armed");
}
static I pickup_name_draw(Obj*s,U type,U n,const void*mem,U stride,I *rv){
 if(!pickup_live_id||!pickup_context()||!private_item_atlas||!active_tex||s!=owner||!mem||type!=4||n!=2||stride!=32||
    ((const U*)mem)[4]!=0xff00c80a)return 0;
 I x0=999,y0=999,x1=-999,y1=-999;
 for(U j=0;j<6;++j){
  const float *p=(const float*)((const unsigned char*)mem+j*stride);
  if(!(p[0]>=0&&p[0]<500&&p[1]>=0&&p[1]<500))return 0;
  I x=(I)p[0],y=(I)p[1];if(x<x0)x0=x;if(y<y0)y0=y;if(x>x1)x1=x;if(y>y1)y1=y;
 }
 const float*p=(const float*)mem;
 if(x0<43||y0!=349||x1-x0!=28||y1-y0!=28||!(p[6]>=0&&p[6]<1&&p[7]>=0&&p[7]<1)||
    !qa_name_quad(pickup_live_id,x0-43+31,y0,28,28,(U)(p[6]*256),(U)(p[7]*256)))return 0;
 Obj*old=(Obj*)active_tex;U fvf=0;Desc d;
 if(((GetFVF)s->vt[90])(s,&fvf)<0||(fvf&0x00e)!=4||((U0)old->vt[10])(old)!=3||
    ((Describe)old->vt[17])(old,0,&d)<0||d.width!=256||d.height!=256||real_bind(s,0,private_item_atlas)<0)return 0;
 *rv=draw_name_mask(s,type,mem,stride);
 if(real_bind(s,0,old)<0)failure("RE2-BANK fatal restore after private pickup name");
 static unsigned char shown[100];
 U id=pickup_live_id-1;
 if(id<=99&&!shown[id]){
  shown[id]=1;
  char l[]="RE2-PICK green private item 00000000";item_hex(l+28,id);OutputDebugStringA(l);
 }
 return 1;
}


extern volatile U qa_save_screen_frame;
extern volatile U qa_clear_screen_frame;
extern volatile I qa_save_ui_actor;
typedef struct {U n,m;unsigned short jp[9];unsigned char zh[10];} BodyPlace;
#include "footer-body-rows.inc"
static Obj *footer_atlas;
static unsigned char footer_mask[256][32];
static I footer_attempted;
static I init_footer_atlas(Obj*s){
 if(footer_atlas)return 1;
 if(footer_attempted++)return 0;
 Obj*tex=0;Lock l;
 if(((MakeTexture)s->vt[23])(s,256,256,1,0,21,1,&tex,0)<0||!tex)return 0;
 if(((LockProc)tex->vt[19])(tex,0,&l,0,0)<0){((U0)tex->vt[2])(tex);return 0;}
 if(!l.bits||l.pitch<1024){((UnlockProc)tex->vt[20])(tex,0);((U0)tex->vt[2])(tex);return 0;}
 for(U y=0;y<256;++y)for(U b=0;b<1024;++b)l.bits[y*l.pitch+b]=0;
 for(U i=0;i<sizeof footer_pretty/sizeof footer_pretty[0];++i){
  U x0=(i%16)*16,y0=(i/16)*16;
  for(U y=0;y<14;++y)for(U x=0;x<14;++x)if(footer_pretty[i][14*y+x]){
   U ax=x0+x,ay=y0+y;footer_mask[ay][ax>>3]|=1U<<(ax&7);
   unsigned char *z=l.bits+ay*l.pitch+4*ax;
   z[0]=z[1]=z[2]=footer_pretty[i][14*y+x];z[3]=0xff;
  }
 }
 if(((UnlockProc)tex->vt[20])(tex,0)<0){((U0)tex->vt[2])(tex);return 0;}
 footer_atlas=tex;return 1;
}

typedef struct {U i,tile,color;Obj *texture;float q[6][8];} FooterRun;
static FooterRun footer_pending[18];
static U footer_used;
static Obj*footer_pending_texture;
static U footer_texture_switches;
static U footer_role, footer_clear, footer_leon_plain;
#ifdef RE2_NATIVE_DDRAW_PATH
static I footer_claire_extreme;
#endif
static const U footer_colors[]={0xffbe0046,0xff00c80a};
static U memo[4];
static void footer_diag(U kind,U one,U two){
 if(memo[kind]++>=6)return;
 char msg[100]="RE2-FOOTER-DIAG ";U j=sizeof("RE2-FOOTER-DIAG ")-1;
 const U d[]={kind,one,two};
 for(U k=0;k<3;++k){item_hex(msg+j,d[k]);j+=8;msg[j++]=' ';}
 msg[j]=0;OutputDebugStringA(msg);
}
static void footer_finish_batch(void){
 for(U i=0;i<footer_used;++i){
  Obj*tex=footer_pending[i].texture;
  ((U0)tex->vt[2])(tex);
 }
 footer_used=0;footer_texture_switches=0;
}
static void footer_flush_original(Obj*s){
 if(!footer_used||s!=owner)return;
 footer_diag(0,footer_used,flush_reason);
 Obj*restore=(Obj*)active_tex,*last=restore;
 for(U i=0;i<footer_used;++i){
  FooterRun*r=&footer_pending[i];
  if(r->texture!=last){
   if(real_bind(s,0,r->texture)<0){failure("RE2-BANK fatal restore original footer draw");break;}
   last=r->texture;
  }
  raw_dpu(s,4,2,r->q,32);
 }
 if(last!=restore&&real_bind(s,0,restore)<0)failure("RE2-BANK fatal restore after original footer");
 footer_finish_batch();
}
static I footer_context(void){
 I role=qa_save_ui_actor;
 if(!qa_save_screen_frame||!(role==0||role==1))return 0;
 U idx=role?0x00991cd4:0x00991d34;
 if(!writer_readable(idx,4,0x00400000))return 0;
 U slot=*(volatile unsigned char*)idx;if(slot>=10)return 0;
 U at=(role?0x00676174:0x006761e4)+slot*0x104;
 if(!writer_readable(at,32,0x00400000))return 0;
 static const unsigned char actors[2][6]={{0x83,0x4e,0x83,0x8c,0x83,0x41},{0x83,0x8c,0x83,0x49,0x83,0x93}};
 return writer_equal(at,actors[role],6);
}
static I footer_assemble(Obj*s){
#ifdef RE2_NATIVE_DDRAW_PATH
 const U role=footer_role;
 const I claire_extreme=footer_claire_extreme;
 const U actor_n=claire_extreme?4:footer_clear==1?4:footer_clear==2||footer_leon_plain?3:(role?4:3);
#else
 const U role=footer_role,actor_n=footer_clear==1?4:footer_clear==2||footer_leon_plain?3:(role?4:3);
#endif
 unsigned short line[18];for(U i=0;i<18;++i)line[i]=0xffff;
 const U n=footer_pending[0].i+1;
 const FooterRun* colored=&footer_pending[footer_used-1],*white=0;
 static const U clear_color[2]={0xffbe0046,0xff1e64ff};
 const I shown_role=footer_clear?(colored->color==clear_color[0]?0:colored->color==clear_color[1]?1:-1):(I)role;
 if(shown_role<0||shown_role>1)return 0;
#ifdef RE2_NATIVE_DDRAW_PATH
 const U color=footer_clear?clear_color[shown_role]:footer_leon_plain?clear_color[1]:claire_extreme?0xff00c80a:footer_colors[role];
#else
 const U color=footer_clear?clear_color[shown_role]:footer_leon_plain?clear_color[1]:footer_colors[role];
#endif
 for(U j=0;j<footer_used;++j){
  const FooterRun*g=&footer_pending[j];line[g->i]=g->tile;
  if(g->i>=actor_n){if(g->color!=0xffffffff)return 0;if(!white)white=g;}
  else if(g->color!=color)return 0;
 }
 if(!white||n<=actor_n+4||n>actor_n+13)return 0;
 if(footer_clear==1){
  /* True native route-2 record. */
  static const unsigned short exact[2][16]={
   {0x9aa8,0xb68c,0x9a46,0x38e0,0x461c,0,0,0x461c,0x9ae0,0xa862,0xb670,0x9a7e,0xffff,0x1cc4,0x541c,0x468c},
   {0xb68c,0x9a7e,0xb6c4,0x38e0,0x461c,0,0,0x461c,0x9ae0,0xa862,0xb670,0x9a7e,0xffff,0x1cc4,0x541c,0x468c}
  };
  if(n!=16||footer_used!=15)return 0;
  for(U j=0;j<n;++j)if(j!=5&&j!=6&&line[j]!=exact[shown_role][j])return 0;
 }else if(footer_clear==2){
  /* True native route-1 record, captured independently for both actors. */
  static const unsigned short exact[2][15]={
   {0x9aa8,0xb68c,0x9a46,0x461c,0,0,0x461c,0x9ae0,0xa862,0xb670,0x9a7e,0xffff,0x1cb6,0x5462,0x5470},
   {0xb68c,0x9a7e,0xb6c4,0x461c,0,0,0x461c,0x9ae0,0xa862,0xb670,0x9a7e,0xffff,0x1cb6,0x5462,0x5470}
  };
  if(n!=15||footer_used!=14)return 0;
  for(U j=0;j<n;++j)if(j!=4&&j!=5&&line[j]!=exact[shown_role][j])return 0;
#ifdef RE2_NATIVE_DDRAW_PATH
 }else if(claire_extreme){
  static const unsigned short exact[]={0x9aa8,0xb68c,0x9a46,0x1cb6,0x461c,0,0,0x461c,
    0x621c,0x622a,0x6238,0xb62a,0xa870,0xa81c,0x4646,0x1c2a};
  if(n!=16||footer_used!=16)return 0;
  for(U j=0;j<n;++j)if(j!=5&&j!=6&&line[j]!=exact[j])return 0;
#endif
 }else for(U j=0;j<actor_n;++j)if(line[j]!=footer_src_roles[role][j])return 0;
 if(line[actor_n]!=footer_slash||line[actor_n+3]!=footer_slash)return 0;
 U digits[2]={10,10};
 for(U j=0;j<2;++j){for(U k=0;k<10;++k)if(line[actor_n+1+j]==footer_src_nums[k]){digits[j]=k;break;}if(digits[j]>=10)return 0;}
 const BodyPlace*place=0;const U skip=actor_n+4;
 for(U j=0;j<sizeof footer_places/sizeof footer_places[0];++j){
  const BodyPlace*t=&footer_places[j];
  if(t->n!=n-skip)continue;
  I eq=1;for(U k=0;k<t->n;++k)if(t->jp[k]!=line[skip+k])eq=0;
  if(eq){if(place)return 0;place=t;}
 }
 if((!place&&!footer_clear)||!init_footer_atlas(s))return 0;
 unsigned char glyph[18];U z=0;
 for(U j=0;j<(footer_clear?(shown_role?2:3):footer_leon_plain?2:4)&&footer_dst_roles[shown_role][j];++j)glyph[z++]=footer_dst_roles[shown_role][j];
 const unsigned char* clear_dst=footer_clear==2?footer_first_dst:footer_clear_dst;
 if(footer_clear)glyph[z++]=clear_dst[0];
#ifdef RE2_NATIVE_DDRAW_PATH
 if(claire_extreme)glyph[z++]=footer_dst_nums[1];
#endif
 const U color_count=z;
 glyph[z++]=footer_dst_slash;glyph[z++]=footer_dst_nums[digits[0]];glyph[z++]=footer_dst_nums[digits[1]];glyph[z++]=footer_dst_slash;
 if(footer_clear){for(U j=1;j<sizeof footer_clear_dst;++j)glyph[z++]=clear_dst[j];}
 else for(U j=0;j<place->m;++j)glyph[z++]=place->zh[j];
 if(real_bind(s,0,footer_atlas)<0)return 0;
 float first=(640.0f-28.0f*z)/2.0f-1.0f;
 for(U i=0;i<z;++i){
  if(!glyph[i])continue;
  U id=glyph[i]-1;
  float ax=(id%16)*16.0f,ay=(id/16)*16.0f,ox=first+i*28.0f;
  const FooterRun*src=i<color_count?colored:white;
  float minx=1000,maxy=-1;
  for(U k=0;k<6;++k){if(src->q[k][0]<minx)minx=src->q[k][0];if(src->q[k][1]>maxy)maxy=src->q[k][1];}
  float q[6][8];for(U k=0;k<6;++k){
   for(U j=0;j<8;++j)((U*)q[k])[j]=((const U*)src->q[k])[j];
   I right=src->q[k][0]>minx,low=src->q[k][1]==maxy;
   q[k][0]=ox+(right?28:0);q[k][6]=(ax+(right?14:0))/256.0f;q[k][7]=(ay+(low?14:0))/256.0f;
  }
  draw_desc_masked(s,4,2,q,32,footer_mask);
 }
 if(real_bind(s,0,(Obj*)active_tex)<0)failure("RE2-BANK fatal restore after localized native footer");
 if(footer_clear){static U shown; U bit=1U<<(shown_role+2*(footer_clear-1));if(!(shown&bit)){shown|=bit;OutputDebugStringA(footer_clear==2?(shown_role?"RE2-CLEAR exact Leon A footer Chinese":"RE2-CLEAR exact Claire A footer Chinese"):(shown_role?"RE2-CLEAR exact Leon B footer Chinese":"RE2-CLEAR exact Claire B footer Chinese"));}footer_finish_batch();return 1;}
 static U seen[2];U id=place-footer_places;
 if(!(seen[role]&(1U<<id))){
  seen[role]|=1U<<id;
  char msg[90]="RE2-FOOTER-COMPOSED ";U j=sizeof("RE2-FOOTER-COMPOSED ")-1;
  item_hex(msg+j,role);j+=8;msg[j++]=' ';item_hex(msg+j,id);j+=8;msg[j++]=' ';item_hex(msg+j,digits[0]*10+digits[1]);j+=8;msg[j]=0;
  OutputDebugStringA(msg);
 }
 footer_finish_batch();return 1;
}
static I footer_capture(Obj*s,U type,U n,const void*mem,U stride){
 if(!active_tex||s!=owner||!mem||type!=4||n!=2||stride!=32)return 0;
 const float(*p)[8]=mem;float x=999,y=999,X=-1,Y=-1,u=2,v=2;
 for(U i=0;i<6;++i){
  if(!(p[i][0]>=0&&p[i][0]<640&&p[i][1]>=430&&p[i][1]<460&&p[i][6]>=0&&p[i][6]<=1&&p[i][7]>=0&&p[i][7]<=1))return 0;
  if(p[i][0]<x)x=p[i][0];if(p[i][0]>X)X=p[i][0];if(p[i][1]<y)y=p[i][1];if(p[i][1]>Y)Y=p[i][1];
  if(p[i][6]<u)u=p[i][6];if(p[i][7]<v)v=p[i][7];
 }
 const U role=(U)qa_save_ui_actor;
 if(role>1)return 0;
#ifdef RE2_NATIVE_DDRAW_PATH
 const U col=((const U*)p[0])[4], tile=(U)(u*256)+256*(U)(v*256);
 I claire_extreme=0;
 claire_extreme=!role&&(qa_save_screen_frame||qa_clear_screen_frame)&&
    ((footer_used&&footer_claire_extreme)||((I)x==515&&tile==0x1c2a&&col==0xffffffff));
 I width=(I)X-(I)x;
 if((I)y!=431||(I)Y!=459||(width!=28&&!(claire_extreme&&width==27)))return 0;
#else
 if((I)y!=431||(I)Y!=459||(I)X-(I)x!=28)return 0;
 const U col=((const U*)p[0])[4], tile=(U)(u*256)+256*(U)(v*256);
#endif
 /* Only batch a known clear-record terminal glyph in a recognized clear UI. */
 I clear=0;
 if(qa_clear_screen_frame){
  if(footer_used&&footer_clear)clear=footer_clear;
  else if(col==0xffffffff){
   if((I)x==515&&tile==0x468c)clear=1;
   else if((I)x==501&&tile==0x5470)clear=2;
  }
 }
 I leon_plain=!clear&&role==1&&(I)x>=109&&((I)x-109)%28==0;
#ifdef RE2_NATIVE_DDRAW_PATH
 I origin=clear==2||leon_plain?109:(role||clear||claire_extreme)?95:109, diff=(I)x-origin;
#else
 I origin=clear==2||leon_plain?109:(role||clear)?95:109, diff=(I)x-origin;
#endif
 if(diff<0||diff%28||diff/28>=18)return 0;
 U i=(U)(diff/28);
#ifdef RE2_NATIVE_DDRAW_PATH
 I context=clear||claire_extreme?1:footer_context();footer_diag(1,i,context);if(!context)return 0;
#else
 I context=clear?1:footer_context();footer_diag(1,i,context);if(!context)return 0;
#endif
#ifdef RE2_NATIVE_DDRAW_PATH
 if(!(col==0xffffffff||(clear?(col==0xffbe0046||col==0xff1e64ff):col==(leon_plain?0xff1e64ff:claire_extreme?0xff00c80a:footer_colors[role]))))return 0;
#else
 if(!(col==0xffffffff||(clear?(col==0xffbe0046||col==0xff1e64ff):col==(leon_plain?0xff1e64ff:footer_colors[role]))))return 0;
#endif
 Obj*tex=(Obj*)active_tex;
 if(footer_used&&(footer_role!=role||footer_clear!=(U)clear||footer_leon_plain!=(U)leon_plain||i>=footer_pending[footer_used-1].i||
    (tex!=footer_pending_texture&&footer_texture_switches>=3))){flush_reason=5;footer_flush_original(s);}
 if(!footer_used||tex!=footer_pending_texture){
  if(!footer_used&&i<9)return 0;
  Desc d;U fvf=0;
  if(((GetFVF)s->vt[90])(s,&fvf)<0||(fvf&0x00e)!=4||
   ((U0)tex->vt[10])(tex)!=3||((Describe)tex->vt[17])(tex,0,&d)<0||d.width!=256||d.height!=256)return 0;
  footer_role=role;footer_clear=(U)clear;footer_leon_plain=(U)leon_plain;
#ifdef RE2_NATIVE_DDRAW_PATH
  footer_claire_extreme=claire_extreme;
#endif
  if(footer_used)++footer_texture_switches;
  footer_pending_texture=tex;
 }
 FooterRun*z=&footer_pending[footer_used++];z->i=i;z->tile=(U)(u*256)+256*(U)(v*256);z->color=col;z->texture=tex;
 ((U0)tex->vt[1])(tex);
 for(U k=0;k<6;++k)for(U j=0;j<8;++j)((U*)z->q[k])[j]=((const U*)p[k])[j];
 if(i==0){footer_diag(2,footer_used,role);flush_reason=4;if(!footer_assemble(s))footer_flush_original(s);}
 return 1;
}
#include "costume.inc"

/* Native results: require all four original label glyph runs on a single
   256x256 texture in the same frame. Ratings, names and clocks are not captured. */
struct result_sig {unsigned short x;unsigned char w,u,v,U,V;};
static const struct result_sig result_source[][17]={
 {{119,25,29,0,42,14},{145,28,168,0,182,14},{173,26,154,0,167,14},{199,28,84,0,98,14},{227,26,197,0,210,14},{253,26,0,0,13,14},{279,24,225,0,237,14},{303,26,238,0,251,14},{329,22,127,0,138,14},{351,26,0,0,13,14},{377,24,225,0,237,14},{401,12,102,0,108,14},{413,28,168,0,182,14},{441,26,154,0,167,14},{467,20,212,0,222,14},{487,16,213,14,221,28},{503,16,213,14,221,28}},
 {{59,26,197,0,210,14},{85,26,0,0,13,14},{111,25,154,0,167,14},{137,26,112,0,125,14},{163,12,102,0,108,14},{175,26,154,0,167,14},{201,28,84,0,98,14}},
 {{59,26,29,0,42,14},{85,22,127,0,138,14},{107,21,58,0,69,14},{129,26,0,0,13,14},{155,26,197,0,210,14},{181,16,241,32,249,46},{197,28,84,0,98,14},{225,26,0,0,13,14},{251,28,140,0,154,14},{279,22,58,0,69,14}},
 {{59,24,225,0,237,14},{83,28,168,0,182,14},{111,23,225,0,237,14},{135,26,0,0,13,14},{161,22,127,0,138,14},{183,16,241,32,249,46},{199,24,225,0,237,14},{223,12,102,0,108,14},{235,28,140,0,154,14},{263,22,58,0,69,14}},
 {{59,26,154,0,167,14},{85,26,238,0,251,14},{111,27,140,0,154,14},{139,26,15,0,28,14},{165,22,58,0,69,14},{187,26,197,0,210,14},{213,16,241,32,249,46},{229,28,168,0,182,14},{257,22,71,0,82,14},{279,16,241,32,249,46},{295,20,212,0,222,14},{315,26,0,0,13,14},{341,28,0,14,14,28},{369,22,58,0,69,14},{391,20,212,0,222,14}},
 {{197,28,14,14,28,28},{225,22,58,0,69,14},{247,26,0,0,13,14},{273,22,183,0,194,14},{295,28,168,0,182,14},{323,26,154,0,167,14},{349,16,241,32,249,46},{365,28,84,0,98,14},{393,22,58,0,69,14},{415,24,225,0,237,14}},
 {{141,26,29,0,42,14},{167,24,113,32,125,46},{191,22,58,0,69,14},{213,26,29,0,42,14},{239,26,112,0,125,14},{265,16,241,32,249,46},{281,12,102,0,108,14},{293,24,225,0,237,14},{317,22,58,0,69,14},{339,28,140,0,154,14},{367,16,241,32,249,46},{383,26,15,0,28,14},{409,28,168,0,182,14},{437,28,28,14,42,28},{465,16,213,14,221,28},{481,16,213,14,221,28}},
};
static const U result_y[]={49,151,215,279,343,59,399}, result_n[]={17,7,10,10,15,10,16}, result_cn_n[]={5,2,4,3,4,4,7};
static const U result_group[]={0,0,0,0,1,2,2}, result_first[]={0,4,5},result_end[]={4,5,7},result_atlas_y[]={0,14,28,42,56,70,196};
static const I result_cn_x[]={249,59,59,59,59,264,222};
static float result_run[7][17][6][8];
static U result_bits[7],result_color,result_current_group;
static Obj *result_src,*result_cn;
static unsigned char result_img[256*256*4],result_mask[256][32];
static I result_cn_init(Obj*s){
 if(result_cn)return 1;
 if(!exact_file("private-result-labels.bgra",result_img,sizeof result_img))return 0;
 Obj*t=0;Lock l;
 if(((MakeTexture)s->vt[23])(s,256,256,1,0,21,1,&t,0)<0||!t)return 0;
 if(((LockProc)t->vt[19])(t,0,&l,0,0)<0){((U0)t->vt[2])(t);return 0;}
 if(!l.bits||l.pitch<1024){((UnlockProc)t->vt[20])(t,0);((U0)t->vt[2])(t);return 0;}
 for(U y=0;y<256;++y){
  for(U x=0;x<1024;++x)l.bits[y*l.pitch+x]=result_img[y*1024+x];
  for(U x=0;x<256;++x)if(result_img[4*(y*256+x)+3])result_mask[y][x>>3]|=1U<<(x&7);
 }
 if(((UnlockProc)t->vt[20])(t,0)<0){((U0)t->vt[2])(t);return 0;}
 result_cn=t;return 1;
}
static void result_flush(Obj*s,I full){
 if(!result_src)return;
 Obj *old=(Obj*)active_tex;
 I live=full&&result_cn_init(s)&&real_bind(s,0,result_cn)>=0;
 if(live){
  for(U row=result_first[result_current_group];row<result_end[result_current_group];++row)for(U j=0;j<result_cn_n[row];++j){
   const float(*src)[8]=result_run[row][0];
   float q[6][8];
   float lx=1000,ly=1000;
   for(U k=0;k<6;++k){if(src[k][0]<lx)lx=src[k][0];if(src[k][1]<ly)ly=src[k][1];}
   for(U k=0;k<6;++k){
    for(U c=0;c<8;++c)((U*)q[k])[c]=((const U*)src[k])[c];
    I right=src[k][0]>lx,below=src[k][1]>ly;
    q[k][0]=(float)result_cn_x[row]+28.0f*j+(right?28.0f:0.0f);
    q[k][1]=ly+(below?28.0f:0.0f);
    q[k][6]=(float)((j+right)*14)/256.0f;
    q[k][7]=(float)(result_atlas_y[row]+below*14)/256.0f;
   }
   draw_desc_masked(s,4,2,q,32,result_mask);
  }
  static U announced;
  U bit=1U<<result_current_group;
  if(!(announced&bit)){announced|=bit;OutputDebugStringA(result_current_group==0?"RE2-RESULT exact four native labels rendered in Chinese":result_current_group==1?"RE2-RESULT native save count Chinese":"RE2-RESULT native reward labels Chinese");}
 }else{
  if(real_bind(s,0,result_src)>=0)
   for(U row=result_first[result_current_group];row<result_end[result_current_group];++row)for(U j=0;j<result_n[row];++j)
    if(result_bits[row]&(1U<<j))raw_dpu(s,4,2,result_run[row][j],32);
 }
 if(real_bind(s,0,old)<0)failure("RE2-BANK fatal restore after localized result");
 ((U0)result_src->vt[2])(result_src);result_src=0;
 for(U r=0;r<7;++r)result_bits[r]=0;
}
static I result_capture(Obj*s,U type,U n,const void *mem,U stride){
 if(s!=owner||!active_tex||!mem||type!=4||n!=2||stride!=32)return 0;
 const float(*p)[8]=mem;
 if(!(p[0][1]>46&&p[0][1]<430))return 0;
 float x=1000,y=1000,X=-1,Y=-1,u=2,v=2,Ux=-1,Vy=-1;
 for(U k=0;k<6;++k){
  if(p[k][0]<x)x=p[k][0];if(p[k][0]>X)X=p[k][0];if(p[k][1]<y)y=p[k][1];if(p[k][1]>Y)Y=p[k][1];
  if(p[k][6]<u)u=p[k][6];if(p[k][6]>Ux)Ux=p[k][6];if(p[k][7]<v)v=p[k][7];if(p[k][7]>Vy)Vy=p[k][7];
 }
 if(!(x>=0&&x<620&&y>=0&&Y-y>=28&&Y-y<29&&u>=0&&v>=0&&Ux<=1&&Vy<=1))return 0;
 U row=0;
 while(row<7&&result_y[row]!=(U)y)++row;
 if(row==7)return 0;
 U ul=(U)(256.0f*u+.01f),vl=(U)(256.0f*v+.01f),ur=(U)(256.0f*Ux+.01f),vr=(U)(256.0f*Vy+.01f);
 U j=0;
 for(;j<result_n[row];++j){
  const struct result_sig*t=&result_source[row][j];
  if(t->x==(U)x&&t->w==(U)(X-x)&&t->u==ul&&t->v==vl&&t->U==ur&&t->V==vr)break;
 }
 if(j==result_n[row])return 0;
 const U col=((const U*)mem)[4];Obj*tex=(Obj*)active_tex;
 if(result_src&&(tex!=result_src||col!=result_color||result_current_group!=result_group[row]||(result_bits[row]&(1U<<j))))result_flush(s,0);
 if(!result_src){
  Desc d;U fvf=0;
  if(((GetFVF)s->vt[90])(s,&fvf)<0||(fvf&0x00e)!=4||((U0)tex->vt[10])(tex)!=3||
     ((Describe)tex->vt[17])(tex,0,&d)<0||d.width!=256||d.height!=256)return 0;
  result_src=tex;result_color=col;result_current_group=result_group[row];((U0)tex->vt[1])(tex);
 }
 for(U k=0;k<6;++k)for(U z=0;z<8;++z)((U*)result_run[row][j][k])[z]=((const U*)p[k])[z];
 result_bits[row]|=1U<<j;
 for(U q=result_first[result_current_group];q<result_end[result_current_group];++q)if(result_bits[q]!=(1U<<result_n[q])-1)return 1;
 result_flush(s,1);return 1;
}

struct upper_term_glyph {unsigned short x,y,px;unsigned char u,v,i,j,group;};
static const struct upper_term_glyph upper_term_glyphs[]={
 {31,41,31,32,10,0,6,0},
 {47,41,31,120,10,255,6,0},
 {63,41,31,120,10,255,6,0},
 {79,41,31,144,10,255,6,0},
 {111,41,49,96,10,1,6,0},
 {127,41,31,120,10,255,6,0},
 {143,41,31,24,10,255,6,0},
 {159,41,31,88,10,255,6,0},
 {191,41,31,152,10,255,6,0},
 {207,41,67,40,10,2,6,0},
 {223,41,31,144,10,255,6,0},
 {239,41,31,176,10,255,6,0},
 {255,41,31,72,10,255,6,0},
 {271,41,31,24,10,255,6,0},
 {287,41,85,40,10,3,6,0},
 {31,81,31,64,10,0,7,1},
 {47,81,31,8,20,255,7,1},
 {63,81,31,96,20,255,7,1},
 {79,81,49,96,20,1,7,1},
 {111,81,31,152,20,255,7,1},
 {127,81,31,72,20,255,7,1},
 {143,81,67,32,20,2,7,1},
 {159,81,31,40,20,255,7,1},
 {191,81,31,32,20,255,7,1},
 {207,81,85,120,20,3,7,1},
 {223,81,31,120,20,255,7,1},
 {239,81,31,144,20,255,7,1},
 {255,81,31,152,20,255,7,1},
 {271,81,103,208,0,4,7,1},
 {383,81,383,96,10,0,8,2},
 {399,81,383,120,10,255,8,2},
 {415,81,401,24,10,1,8,2},
 {431,81,383,88,10,255,8,2},
 {447,81,383,40,10,255,8,2},
 {463,81,419,32,10,2,8,2},
 {31,121,31,160,10,0,9,3},
 {47,121,31,64,20,255,9,3},
 {63,121,31,40,20,255,9,3},
 {95,121,31,32,20,255,9,3},
 {111,121,31,120,20,255,9,3},
 {127,121,49,120,20,1,9,3},
 {143,121,31,144,20,255,9,3},
 {159,121,31,152,20,255,9,3},
 {191,121,31,24,20,255,9,3},
 {207,121,31,8,20,255,9,3},
 {223,121,67,112,20,2,9,3},
 {255,121,31,16,20,255,9,3},
 {271,121,31,40,20,255,9,3},
 {303,121,31,168,20,255,9,3},
 {319,121,31,112,20,255,9,3},
 {335,121,85,96,20,3,9,3},
 {351,121,31,120,20,255,9,3},
 {367,121,31,24,20,255,9,3},
 {383,121,31,88,20,255,9,3},
 {399,121,31,40,20,255,9,3},
 {415,121,103,32,20,4,9,3},
 {31,141,31,16,20,0,10,4},
 {47,141,49,200,20,1,10,4},
 {79,141,67,8,20,2,10,4},
 {111,141,31,24,10,255,10,4},
 {127,141,85,8,10,3,10,4},
 {143,141,103,144,10,4,10,4},
 {159,141,31,32,10,255,10,4},
 {191,141,121,88,10,5,10,4},
 {207,141,139,40,10,6,10,4},
 {223,141,31,200,10,255,10,4},
 {239,141,157,112,0,7,10,4},
 {31,181,31,24,10,0,11,5},
 {47,181,31,64,20,255,11,5},
 {63,181,49,40,20,1,11,5},
 {79,181,31,24,20,255,11,5},
 {95,181,67,88,20,2,11,5},
 {111,181,31,72,20,255,11,5},
 {127,181,31,112,20,255,11,5},
 {143,181,85,56,20,3,11,5},
 {175,181,31,168,20,255,11,5},
 {191,181,103,128,20,4,11,5},
 {223,181,31,72,10,255,11,5},
 {239,181,121,32,10,5,11,5},
 {271,181,31,24,10,255,11,5},
 {287,181,31,8,10,255,11,5},
 {303,181,139,144,10,6,11,5},
 {319,181,31,32,10,255,11,5},
 {335,181,157,112,0,7,11,5},
 {351,181,31,112,0,255,11,5},
 {367,181,31,112,0,255,11,5},
 {383,181,175,112,0,8,11,5},
 {31,201,31,120,10,0,12,6},
 {47,201,31,88,10,255,12,6},
 {63,201,49,8,0,1,12,6},
 {31,221,31,64,10,0,13,7},
 {47,221,31,8,20,255,13,7},
 {63,221,31,96,20,255,13,7},
 {79,221,31,96,20,255,13,7},
 {111,221,49,152,20,1,13,7},
 {127,221,31,72,20,255,13,7},
 {143,221,31,32,20,255,13,7},
 {159,221,31,40,20,255,13,7},
 {191,221,67,32,20,2,13,7},
 {207,221,31,120,20,255,13,7},
 {223,221,31,120,20,255,13,7},
 {239,221,31,144,20,255,13,7},
 {255,221,85,152,20,3,13,7},
 {287,221,31,96,20,255,13,7},
 {303,221,31,120,20,255,13,7},
 {319,221,31,24,20,255,13,7},
 {335,221,103,88,20,4,13,7},
 {367,221,31,144,20,255,13,7},
 {383,221,31,40,20,255,13,7},
 {399,221,31,96,20,255,13,7},
 {415,221,121,40,20,5,13,7},
 {431,221,31,8,20,255,13,7},
 {447,221,31,152,20,255,13,7},
 {463,221,31,40,20,255,13,7},
 {479,221,31,32,20,255,13,7},
 {495,221,139,112,0,6,13,7},
};
/* The stock type-on renderer still owns state and timing. Swap only witnessed
   letter quads in the actual terminal, leaving frame, separator, and cursor intact. */
static I upper_term_witness(Obj*s,U type,U n,const void *mem,U stride){
 if(desired!=0x2000&&desired!=0x2001)return 0;
 if(s!=owner||!active_tex||!mem||type!=4||n!=2||stride!=32||((const U*)mem)[4]!=0xffffffff)return 0;
 const float(*p)[8]=mem;
 if(!(p[0][1]>39&&p[0][1]<244))return 0;
 float x=1000,y=1000,X=-1,Y=-1,u=2,v=2,Ux=-1,Vy=-1;
 for(U k=0;k<6;++k){
  if(p[k][0]<x)x=p[k][0];if(p[k][0]>X)X=p[k][0];if(p[k][1]<y)y=p[k][1];if(p[k][1]>Y)Y=p[k][1];
  if(p[k][6]<u)u=p[k][6];if(p[k][6]>Ux)Ux=p[k][6];if(p[k][7]<v)v=p[k][7];if(p[k][7]>Vy)Vy=p[k][7];
 }
 if(!(x>=30&&x<520&&y>=40&&X-x>=15&&X-x<17&&Y-y>=19&&Y-y<21&&u>=0&&v>=0&&Ux<=1&&Vy<=1))return 0;
 U ul=(U)(u*256+.01f),vl=(U)(v*256+.01f),ur=(U)(Ux*256+.01f),vr=(U)(Vy*256+.01f);
 if(ur!=ul+8||vr!=vl+10)return 0;
 Obj *old=(Obj*)active_tex;
 if((U)x==31&&(U)y==41&&ul==32&&vl==10){
  Desc d;U fvf=0;
  if(((GetFVF)s->vt[90])(s,&fvf)<0||(fvf&0x00e)!=4||
   ((U0)old->vt[10])(old)!=3||((Describe)old->vt[17])(old,0,&d)<0||d.width!=256||d.height!=256)return 0;
  terminal_native_frame=1;
 }

 return 0;
}


static const unsigned char native_feedback_stock0[]={ 0x60,0x6f,0x75,0x75,0x92,0x70,0xfc,0xa7,0xa8,0xb9,0xc7,0x83,0xef,0x61,0x80,0x75,0x64,0x84,0xfe,0x0 }, native_feedback_zh0[]={ 0xf0,0x0,0xf0,0x1,0xf0,0x2,0xf0,0x3,0xfc,0xf0,0x4,0xf0,0x5,0xf0,0x6,0xf0,0x7,0xfe,0x0,0x0 };
static const unsigned char native_feedback_stock1[]={ 0xee,0x25,0x70,0x8b,0xa4,0x59,0x96,0x84,0xfc,0xb4,0xee,0xc,0xba,0x61,0x80,0x69,0x58,0x7f,0xfe,0x0 }, native_feedback_zh1[]={ 0xf0,0x8,0xf0,0x9,0xf0,0x2,0xf0,0xa,0xf0,0x3,0xfe,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0 };
static const unsigned char native_feedback_stock2[]={ 0xef,0x9b,0x70,0xee,0x22,0x59,0xef,0x85,0xef,0x65,0x70,0x6b,0x61,0x65,0x59,0x8f,0xfe,0x0 }, native_feedback_zh2[]={ 0xf0,0xb,0xf0,0xc,0xf0,0xd,0xf0,0xe,0xf0,0xf,0xfe,0x0,0x0,0x0,0x0,0x0,0x0,0x0 };
static const unsigned char native_feedback_stock3[]={ 0x60,0x6f,0xe,0x68,0x70,0xef,0x1b,0x76,0xef,0x5,0x82,0x63,0xee,0x27,0x85,0xfc,0xee,0x24,0xee,0x26,0x6b,0x58,0xfe,0x0 }, native_feedback_zh3[]={ 0xf0,0x10,0xf0,0x11,0xf0,0x12,0xf0,0x13,0xf0,0x14,0xf0,0x4,0xf0,0x5,0xf0,0x15,0xf0,0x16,0xfe,0x0,0x0,0x0,0x0,0x0 };
static const unsigned char native_feedback_stock4[]={ 0x60,0x6f,0xa7,0xa8,0xb9,0xc7,0x83,0xef,0x61,0x7f,0x6c,0x70,0xfc,0xb3,0xec,0x3b,0xb3,0x85,0xe,0x68,0xef,0x85,0xef,0x65,0x92,0x63,0xfe,0x0 }, native_feedback_zh4[]={ 0xf0,0x6,0xf0,0x7,0xf0,0x10,0xf0,0x12,0xf0,0x13,0xf0,0x14,0xfc,0xf0,0x17,0xf0,0x18,0xf0,0x11,0xf0,0x19,0xf0,0x1a,0xf0,0x1b,0xfe,0x0,0x0 };
static const unsigned char native_feedback_stock5[]={ 0xee,0x25,0x8f,0x5f,0x92,0x70,0xee,0x22,0x58,0x7c,0x59,0x85,0xef,0x14,0x58,0xfe,0x0 }, native_feedback_zh5[]={ 0xf0,0x8,0xf0,0x9,0xf0,0xe,0xf0,0x1c,0xf0,0x1d,0xf0,0x1e,0xf0,0xd,0xfe,0x0,0x0 };
static const unsigned char native_feedback_stock6[]={ 0xa7,0xa8,0xb9,0xc7,0x83,0xef,0x10,0x80,0x7f,0xfc,0xb3,0xec,0x3b,0xb3,0x85,0x57,0x7e,0x75,0x64,0x84,0xfe,0x0 }, native_feedback_zh6[]={ 0xf0,0x0,0xf0,0x1,0xf0,0x1f,0xf0,0x20,0xf0,0x1a,0xf0,0x1b,0xfe,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0 };
static const unsigned char native_feedback_stock7[]={ 0xc0,0x3b,0xe6,0x83,0xef,0x6a,0xef,0x5,0x62,0x75,0x63,0x5c,0x1b,0xfc,0xfc,0xf5,0xf5,0xf5,0xf5,0xf5,0xf5,0xfb,0x80,0xfe,0x0 }, native_feedback_zh7[]={ 0xf0,0x18,0xf0,0x21,0xf0,0x16,0xf0,0x9,0xf0,0x22,0xf0,0x23,0x1b,0xfc,0xfc,0xf5,0xf5,0xf5,0xf5,0xf5,0xf5,0xfb,0x80,0xfe,0x0 };
static struct NativeFeedback { U address,n,count,on; const unsigned char *stock,*zh; unsigned char uv[12][2]; } native_feedback_records[]={{0x53ad64, sizeof native_feedback_stock0, 8,0,native_feedback_stock0,native_feedback_zh0,{{0,196},{14,196},{28,196},{42,196},{56,196},{70,196},{84,196},{98,196}}},{0x53ad78, sizeof native_feedback_stock1, 5,0,native_feedback_stock1,native_feedback_zh1,{{112,196},{126,196},{28,196},{140,196},{42,196}}},{0x53ade3, sizeof native_feedback_stock2, 5,0,native_feedback_stock2,native_feedback_zh2,{{154,196},{168,196},{182,196},{196,196},{210,196}}},{0x53ad8c, sizeof native_feedback_stock3, 9,0,native_feedback_stock3,native_feedback_zh3,{{224,196},{238,196},{0,210},{14,210},{28,210},{56,196},{70,196},{42,210},{56,210}}},{0x53ada4, sizeof native_feedback_stock4, 12,0,native_feedback_stock4,native_feedback_zh4,{{84,196},{98,196},{224,196},{0,210},{14,210},{28,210},{70,210},{84,210},{238,196},{98,210},{112,210},{126,210}}},{0x53adc0, sizeof native_feedback_stock5, 7,0,native_feedback_stock5,native_feedback_zh5,{{112,196},{126,196},{196,196},{140,210},{154,210},{168,210},{182,196}}},{0x53adf5, sizeof native_feedback_stock6, 6,0,native_feedback_stock6,native_feedback_zh6,{{0,196},{14,196},{182,210},{196,210},{112,210},{126,210}}},{0x53ae2c, sizeof native_feedback_stock7, 6,0,native_feedback_stock7,native_feedback_zh7,{{84,210},{210,210},{56,210},{126,196},{224,210},{238,210}}}};

static Obj* native_feedback_atlas;
static I native_feedback_tried;
static unsigned char feedback_pixels[256*256*4],feedback_mask[256][32];
static void try_native_feedback(Obj*s){
 if(native_feedback_tried||!pickup_atlas||s!=owner)return;
 native_feedback_tried=1;
 if(!exact_file("private-feedback.bgra",feedback_pixels,sizeof feedback_pixels))return;
 Obj*tex=0;Lock l;
 if(((MakeTexture)s->vt[23])(s,256,256,1,0,21,1,&tex,0)<0||!tex)return;
 if(((LockProc)tex->vt[19])(tex,0,&l,0,0)<0){((U0)tex->vt[2])(tex);return;}
 if(!l.bits||l.pitch<1024){((UnlockProc)tex->vt[20])(tex,0);((U0)tex->vt[2])(tex);return;}
 for(U y=0;y<256;++y){
  for(U x=0;x<1024;++x)l.bits[y*l.pitch+x]=feedback_pixels[y*1024+x];
  for(U x=0;x<256;++x)if(feedback_pixels[4*(y*256+x)+3])feedback_mask[y][x>>3]|=1U<<(x&7);
 }
 if(((UnlockProc)tex->vt[20])(tex,0)<0){((U0)tex->vt[2])(tex);return;}
 for(U i=0;i<sizeof native_feedback_records/sizeof native_feedback_records[0];++i){
  struct NativeFeedback *r=&native_feedback_records[i];U old,dummy;
  if(!writer_readable(r->address,r->n,0x00400000)||!writer_equal(r->address,r->stock,r->n)||
    !VirtualProtect((void*)r->address,r->n,4,&old))continue;
  for(U j=0;j<r->n;++j)((volatile unsigned char*)r->address)[j]=r->zh[j];
  if(VirtualProtect((void*)r->address,r->n,old,&dummy))r->on=1;
  else{
   for(U j=0;j<r->n;++j)((volatile unsigned char*)r->address)[j]=r->stock[j];
   VirtualProtect((void*)r->address,r->n,old,&dummy);
  }
 }
 native_feedback_atlas=tex;
}
static I native_feedback_draw(Obj*s,U type,U n,const void*mem,U stride,I*rv){
 if(!native_feedback_atlas||!mem||!active_tex||s!=owner||type!=4||n!=2||stride!=32||
   !writer_readable(writer_current,4,0)||((const U*)mem)[4]!=0xffffffff)return 0;
 U cur=*(volatile U*)writer_current,id=0;
 const struct NativeFeedback *r=0;
 for(;id<sizeof native_feedback_records/sizeof native_feedback_records[0];++id)
  if(native_feedback_records[id].on&&native_feedback_records[id].address==cur){r=&native_feedback_records[id];break;}
 if(!r)return 0;
 const float (*v)[8]=mem;I x=999,y=999,hx=-1,hy=-1;
 for(U j=0;j<6;++j){
  I xx=(I)v[j][0],yy=(I)v[j][1];
  if(xx<x)x=xx;if(xx>hx)hx=xx;if(yy<y)y=yy;if(yy>hy)hy=yy;
 }
 if(x<25||x>285||(y!=349&&y!=381)||hx-x!=28||hy-y!=28||
    !(v[0][6]>=0&&v[0][6]<1&&v[0][7]>=0&&v[0][7]<1))return 0;
 U u=v[0][6]*256,w=v[0][7]*256,found=0;
 for(U j=0;j<r->count;++j)if(r->uv[j][0]==u&&r->uv[j][1]==w)found=1;
 Obj*old=(Obj*)active_tex;
 if(!found||!box_name_font(s,old)||real_bind(s,0,native_feedback_atlas)<0)return 0;
 *rv=draw_desc_masked(s,type,n,mem,stride,feedback_mask);
 if(real_bind(s,0,old)<0)failure("RE2-BANK fatal restore after native feedback glyph");
 static U seen;
 U bit=1U<<id;
 if(!(seen&bit)){seen|=bit;char m[]="RE2-FEEDBACK localized record 00000000";item_hex(m+30,cur);OutputDebugStringA(m);}
 return 1;
}


/* File pane uses the original selection and layout, but a separate native
 * display entry from acquisition. Gate its stock label resolver using the
 * exact folder title call, not stale message state or only coordinates. */
typedef void (*FileDrawNative)(U,U,U,U);
static FileDrawNative file_original_draw;
static PickupLookup __attribute__((used)) file_original_lookup;
static U file_scope;
static const struct ArchiveTitle *file_selected;
static const B file_report_one[]={0xef,0x19,0xef,0x28,0xef,0x2b,0xef,0x23,0x00,0x0d,0xf7};
/* Keep the long report inside the original narrow file panel. */
static const B file_p_epsilon_short[]={0xef,0x0b,0xef,0x01,0xef,0x0d,0x00,0xef,0x38,0xef,0x18,0xef,0x4f,0xef,0x50,0xef,0x4e,0xef,0x35,0xef,0x2b,0xef,0x23,0xf7};
static void __attribute__((noinline)) file_folder_entry(U x,U y,U flags,U id){
 U before=file_scope;
 file_scope=x==0x10&&y==0xcb&&flags==2&&id>=0x68&&id<=0x80?id:0;
 file_selected=0;
 file_original_draw(x,y,flags,id);
 file_scope=before;
}
static const B* __attribute__((used,noinline)) file_folder_pick(U id){
 if(!file_scope||file_scope!=id)return 0;
 const B*original=((PickupLookup)pickup_lookup_target)(id);
 const struct ArchiveTitle*q=&archive_titles[id-0x68];
 if(q->id!=id||(U)original!=q->address||!writer_readable(q->address,q->orig_len,0x00400000)||
    !writer_equal(q->address,q->orig,q->orig_len)||!archive_atlas_ready(owner))return 0;
 file_selected=q;
 return id==0x6c?file_report_one:id==0x7e?file_p_epsilon_short:q->name;
}
/* The existing ITEM relay checks the exact engine return address.
 * Tail-dispatch away from FILE so the game keeps that original stack. */
static const B* __attribute__((naked,used)) file_folder_lookup(U id){
 __asm__("pushl 4(%esp); calll _file_folder_pick; addl $4,%esp; testl %eax,%eax; jnz 1f; jmpl *_file_original_lookup; 1: retl");
}
static I file_exchange_call(U a,U hook){
 U old,dummy;
 B*p=(B*)a, orig[4];
 if(!writer_readable(a,5,0x00400000)||p[0]!=0xe8)return 0;
 for(U i=0;i<4;++i)orig[i]=p[1+i];
 if(!VirtualProtect(p+1,4,0x40,&old))return 0;
 U dst=hook-(a+5);
 for(U i=0;i<4;++i)p[1+i]=dst>>(8*i);
 if(FlushInstructionCache(GetCurrentProcess(),p+1,4)&&VirtualProtect(p+1,4,old,&dummy))return 1;
 for(U i=0;i<4;++i)p[1+i]=orig[i];
 FlushInstructionCache(GetCurrentProcess(),p+1,4);VirtualProtect(p+1,4,old,&dummy);
 return 0;
}
static U file_call_dst(U a){
 const B*p=(const B*)a;
 return a+5+((U)p[1]|(U)p[2]<<8|(U)p[3]<<16|(U)p[4]<<24);
}
static void try_file_folder(void){
 static I tried;
 if(tried||!owner||!desc_armed||(writer_current!=0x00990874&&writer_current!=0x009908d4)||
    !private_item_atlas||!pickup_atlas)return;
 tried=1;
 U shift=writer_current==0x009908d4?0x2a0:0;
 const U lookup=0x004c9d56+shift;
 static const B lookup_pre[]={0x51,0x89,0x44,0x24,0x14,0xe8};
 static const B lookup_post[]={0x8b,0xf8,0x83,0xc4,0x04,0x81,0xe3,0,0x40,0,0,0x8a,0x17};
 if(!writer_readable(lookup-5,23,0x00400000)||!writer_equal(lookup-5,lookup_pre,sizeof lookup_pre)||
    !writer_equal(lookup+5,lookup_post,sizeof lookup_post))return;
 U orig_lookup=file_call_dst(lookup);
 Mem here;
 if(!VirtualQuery((void*)orig_lookup,&here,sizeof here)||
    (here.base!=0x00400000&&!writer_readable(orig_lookup,16,here.base)))return;
 static const B draw_pre[]={0x83,0xc1,0x68,0x51,0x6a,0x02,0x68,0xcb,0,0,0,0x6a,0x10,0xe8};
 static const B draw_post[]={0x83,0xc4,0x10,0xe8};
 U site=0,hits=0;
 for(U pg=0x004f8000;pg<0x00508000;pg+=4096){
  if(!writer_readable(pg,4096,0x00400000))continue;
  for(U x=0;x+26<4096;++x){
   U at=pg+x;
   if(!writer_equal(at,draw_pre,sizeof draw_pre)||!writer_equal(at+18,draw_post,sizeof draw_post))continue;
   U a=at+13, dst=file_call_dst(a);
   if(!writer_readable(dst,24,0x00400000)||dst<0x00500000||dst>0x00520000)continue;
   site=a;++hits;
  }
 }
 if(hits!=1)return;
 file_original_lookup=(PickupLookup)orig_lookup;
 file_original_draw=(FileDrawNative)file_call_dst(site);
 if(!file_exchange_call(lookup,(U)file_folder_lookup))return;
 if(!file_exchange_call(site,(U)file_folder_entry))return;
 OutputDebugStringA("RE2-FILE-TITLE exact native folder title entry enabled");
}
static I file_folder_render(Obj*s,U type,U n,const void*mem,U stride,I *rv){
 const struct ArchiveTitle*q=file_selected;
 if(!q||!archive_atlas||!mem||!active_tex||s!=owner||box_frame||type!=4||n!=2||stride!=32||
    ((const U*)mem)[4]!=0xffffffff)return 0;
 const float (*v)[8]=mem;I lx=999,ly=999,hx=-999,hy=-999;
 for(U i=0;i<6;++i){
  float a=v[i][0],b=v[i][1];
  if(!(a>=0&&a<620&&b>=0&&b<490))return 0;
  I x=(I)a,y=(I)b;
  if(x<lx)lx=x;if(x>hx)hx=x;if(y<ly)ly=y;if(y>hy)hy=y;
 }
 if(lx<31||lx>440||ly!=405||hx-lx!=28||hy-ly!=28||!(v[0][6]>=0&&v[0][6]<1&&v[0][7]>=0&&v[0][7]<1))return 0;
 U u=(U)(v[0][6]*256),w=(U)(v[0][7]*256),found=0;
 for(U j=0;j<q->glyph_count;++j)if(q->uv[j][0]==u&&q->uv[j][1]==w)found=1;
 Obj*old=(Obj*)active_tex;
 if(!found||!box_name_font(s,old)||real_bind(s,0,archive_atlas)<0)return 0;
 *rv=draw_desc_masked(s,type,n,mem,stride,archive_mask);
 if(real_bind(s,0,old)<0)failure("RE2-BANK fatal restore after file title");
 static U seen;U bit=1U<<(q->id-0x68);
 if(!(seen&bit)){
  seen|=bit;char m[]="RE2-FILE-TITLE Chinese ID 00000000";item_hex(m+26,q->id);OutputDebugStringA(m);
 }
 return 1;
}

static const B key_stock_question[]={0xf9,0x1,0xf8,0x0,0xf9,0x0,0x83,0xee,0x22,0x58,0x75,0x63,0x5c,0x1b,0xfc,0xfb,0x0,0xfe,0x0},key_zh_question[]={0xf0,0x24,0xf0,0x25,0xf9,0x1,0xf8,0x0,0xf9,0x0,0xf0,0x26,0x1b,0xfc,0xfb,0x0,0xfe,0x0,0x0},key_stock_done[]={0xfc,0xf9,0x1,0xf8,0x0,0xf9,0x0,0x83,0xee,0x22,0xa6,0x66,0xfe,0x0},key_zh_done[]={0xfc,0xf0,0x2a,0xf0,0x25,0xf9,0x1,0xf8,0x0,0xf9,0x0,0xfe,0x0,0x0},key_zh_name[]={0xf0,0x27,0xf0,0x28,0xf0,0x29,0xf7};
static const unsigned char key_uv[][2]={{0x0,0xe0},{0xe,0xe0},{0x1c,0xe0},{0x2a,0xe0},{0x38,0xe0},{0x46,0xe0},{0x54,0xe0},{0x62,0xe0}};

static Obj*key_atlas;
static I key_question_ok,key_done_ok;
static unsigned char key_pixels[256*256*4],key_mask[256][32];
static const U key_question=0x0053a708,key_done=0x0053a72b;
static const B* key_alias(U raw,U source){
 if(!key_atlas||raw!=0x1f||!((key_question_ok&&source==key_question)||(key_done_ok&&source==key_done)))return 0;
 static const B expected[]={0xee,0x2e,0x61,0x6b,0xac,0xd6,0xf7};
 const B *original=((PickupLookup)pickup_lookup_target)(raw);
 if((U)original!=0x005399ef||!writer_readable((U)original,sizeof expected,0x00400000)||
  !writer_equal((U)original,expected,sizeof expected))return 0;
 return key_zh_name;
}
static I replace_key_record(U address,U n,const B*stock,const B*zh){
 U old,dummy;
 if(!writer_readable(address,n,0x00400000)||!writer_equal(address,stock,n)||!VirtualProtect((void*)address,n,4,&old))return 0;
 for(U i=0;i<n;++i)((volatile B*)address)[i]=zh[i];
 if(VirtualProtect((void*)address,n,old,&dummy))return 1;
 for(U i=0;i<n;++i)((volatile B*)address)[i]=stock[i];
 VirtualProtect((void*)address,n,old,&dummy);
 return 0;
}
static void try_small_key(Obj*s){
 static I tried;
 if(tried||s!=owner||pickup_name_sites!=3||!active_chapter)return;
 tried=1;
 if(!exact_file("private-small-key.bgra",key_pixels,sizeof key_pixels))return;
 Lock l; Obj*tex=0;
 if(((MakeTexture)s->vt[23])(s,256,256,1,0,21,1,&tex,0)<0||!tex)return;
 if(((LockProc)tex->vt[19])(tex,0,&l,0,0)<0){((U0)tex->vt[2])(tex);return;}
 if(!l.bits||l.pitch<1024){((UnlockProc)tex->vt[20])(tex,0);((U0)tex->vt[2])(tex);return;}
 for(U y=0;y<256;++y){
  for(U x=0;x<1024;++x)l.bits[y*l.pitch+x]=key_pixels[y*1024+x];
  for(U x=0;x<256;++x)if(key_pixels[4*(y*256+x)+3])key_mask[y][x>>3]|=1U<<(x&7);
 }
 if(((UnlockProc)tex->vt[20])(tex,0)<0){((U0)tex->vt[2])(tex);return;}
 key_question_ok=replace_key_record(key_question,sizeof key_stock_question,key_stock_question,key_zh_question);
 key_done_ok=replace_key_record(key_done,sizeof key_stock_done,key_stock_done,key_zh_done);
 key_atlas=tex;
}
static I draw_small_key(Obj*s,U type,U n,const void*mem,U stride,I*rv){
 if(!key_atlas||!mem||!active_tex||s!=owner||type!=4||n!=2||stride!=32||
  !writer_readable(writer_current,4,0))return 0;
 U source=*(volatile U*)writer_current,tint=((const U*)mem)[4];
 I lane=(key_question_ok&&source==key_question)?1:(key_done_ok&&source==key_done)?2:0;
 if(!lane||(tint!=0xffffffff&&tint!=0xff00c80a))return 0;
 const float (*v)[8]=mem;I lx=999,ly=999,hx=-999,hy=-999;
 for(U i=0;i<6;++i){
  if(!(v[i][0]>=0&&v[i][0]<620&&v[i][1]>=0&&v[i][1]<490))return 0;
  I x=(I)v[i][0],y=(I)v[i][1];
  if(x<lx)lx=x;if(x>hx)hx=x;if(y<ly)ly=y;if(y>hy)hy=y;
 }
 if(lx<20||lx>435||(ly!=369&&(lane!=2||ly!=401))||hx-lx!=28||hy-ly!=28||
    !(v[0][6]>=0&&v[0][6]<1&&v[0][7]>=0&&v[0][7]<1))return 0;
 U u=(U)(v[0][6]*256),w=(U)(v[0][7]*256),found=0;
 for(U j=0;j<sizeof key_uv/sizeof key_uv[0];++j)if(key_uv[j][0]==u&&key_uv[j][1]==w)found=1;
 Obj*old=(Obj*)active_tex;
 if(!found||!box_name_font(s,old)||real_bind(s,0,key_atlas)<0)return 0;
 *rv=draw_desc_masked(s,type,n,mem,stride,key_mask);
 if(real_bind(s,0,old)<0)failure("RE2-BANK fatal restore after small key");
 static U seen;
 U bit=lane+(tint==0xff00c80a?4:0);
 if(!(seen&(1U<<bit))){
  seen|=1U<<bit;
  OutputDebugStringA(tint==0xff00c80a?"RE2-SMALL-KEY green Chinese key name":"RE2-SMALL-KEY white Chinese key caption");
 }
 return 1;
}

#ifdef RE2_NATIVE_DDRAW_PATH
static I native_box_label(Obj*,Obj*,U,U,const void*,U,I*);
#include "extreme-writer.inc"
#endif
#ifdef RE2_WINDOWS_RELEASE_RUNTIME
#include "windows-native-room-bank.inc"
#endif
static I WIN traced_dpu(Obj*s,U type,U n,const void *mem,U stride){
#ifdef RE2_NATIVE_DDRAW_PATH
 if(extreme_writer_capture(s,type,n,mem,stride))return 0;
#endif
 TRACE_DESC(s,3,type,n,stride);
#ifdef RE2_DESC_TRACE
 if(type>=1&&type<=6)frame_geometry(s,3,type,n,mem,stride,type==4?(n>2?6:n*3):(n>4?6:n+2));
#endif
 I native_result=0;
#ifdef RE2_NATIVE_DDRAW_PATH
 if(s==owner&&native_box_label(s,(Obj*)active_tex,type,n,mem,stride,&native_result))
  return native_result;
#endif
 if(inventory_alias_capture(s,type,n,mem,stride,&native_result))return native_result;
 if(box_row_capture(s,type,n,mem,stride,&native_result))return native_result;
 upper_term_witness(s,type,n,mem,stride);
 if(costume_capture(s,type,n,mem,stride))return 0;
 costume_flush(s);
 if(footer_capture(s,type,n,mem,stride)){TRACE_DESC(s,12,type,n,stride);return 0;}
 flush_reason=3;footer_flush_original(s);

 try_typewriter(s);
 try_lock_text();
 try_pickup(s);
 try_native_feedback(s);
 if(native_feedback_draw(s,type,n,mem,stride,&native_result))return native_result;
 try_pickup_name();
 try_small_key(s);
 if(draw_small_key(s,type,n,mem,stride,&native_result))return native_result;
 try_file_folder();
 if(file_folder_render(s,type,n,mem,stride,&native_result))return native_result;
 if(pickup_name_draw(s,type,n,mem,stride,&native_result))return native_result;
 if(pickup_draw(s,type,n,mem,stride,&native_result))return native_result;
 if(writer_draw(s,type,n,mem,stride,&native_result))return native_result;
 if(desc_draw(s,type,n,mem,stride,&native_result))return native_result;
 if(qa_item_live&&s==owner&&private_item_atlas&&active_tex&&mem&&(type==4||type==5||type==6)&&n==2&&stride==32){
  U fvf=0;Obj *original=(Obj*)active_tex;Desc size;
  if(((GetFVF)s->vt[90])(s,&fvf)>=0&&(fvf&0x00e)==4&&
     ((U0)original->vt[10])(original)==3&&((Describe)original->vt[17])(original,0,&size)>=0&&
     size.width==256&&size.height==256){
   I x0=10000,y0=10000,x1=-10000,y1=-10000;
   for(U j=0;j<(type==4?6:4);++j){
    const float *p=(const float*)((const unsigned char*)mem+j*stride);
    if(!(p[0]>-5000.0f&&p[0]<5000.0f&&p[1]>-5000.0f&&p[1]<5000.0f))goto stock;
    I x=(I)p[0],y=(I)p[1];if(x<x0)x0=x;if(x>x1)x1=x;if(y<y0)y0=y;if(y>y1)y1=y;
   }
   const float *p=(const float*)mem;
   if(y0==349&&x0>=31&&x0<310&&x1-x0==28&&y1-y0==28&&item_print<32){
    char log[]="RE2-ITEM-QA quad aaaaaaaa bbbbbbbb cccccccc dddddddd eeeeeeee";
    item_hex(log+17,type);item_hex(log+26,qa_item_live);item_hex(log+35,x0);
    item_hex(log+44,(U)(p[6]*256));item_hex(log+53,(U)(p[7]*256));
    OutputDebugStringA(log);++item_print;
   }
   if(p[6]>=0.0f&&p[6]<1.0f&&p[7]>=0.0f&&p[7]<1.0f&&
      qa_name_quad(qa_item_live,x0,y0,x1-x0,y1-y0,(U)(p[6]*256),(U)(p[7]*256))&&
      real_bind(s,0,private_item_atlas)>=0){
    I result=draw_name_mask(s,type,mem,stride);
    if(real_bind(s,0,original)<0)failure("RE2-BANK fatal restore after private glyph draw");
    U pos=qa_item_live-1;U mask=1UL<<(pos&31);if(pos<100&&!(single_seen[pos>>5]&mask)){single_seen[pos>>5]|=mask;char mark[]="RE2-ITEM-QA native atlas accepted item 00000000";item_hex(mark+39,pos);OutputDebugStringA(mark);}
    return result;
   }
  }
 }
 stock:
#ifdef RE2_WINDOWS_RELEASE_RUNTIME
 if(native_room_draw(s,(Obj*)active_tex,raw_dpu,type,n,mem,stride,&native_result))return native_result;
#endif
 return raw_dpu(s,type,n,mem,stride);
}
static I WIN traced_dipu(Obj*s,U type,U m,U v,U n,const void *idx,U fmt,const void*data,U stride){
 TRACE_DESC(s,4,type,n,stride);
#ifdef RE2_DESC_TRACE
 frame_geometry(s,4,type,n,data,stride,v);
#endif
 inventory_alias_flush(s);
 box_row_flush(s);
 costume_flush(s);
 footer_flush_original(s);
 return raw_dipu(s,type,m,v,n,idx,fmt,data,stride);
}
#ifdef RE2_NATIVE_DDRAW_PATH
/* Scoped test: use the game's actual DDraw-to-D3D9 immediate draw calls.
 * The native runtime can change the dispatch table on the same object. */
IMP P WIN GetModuleHandleA(const char *);
typedef I(WIN *ReadTexture)(Obj*,U,Obj**);
/* Track only devices observed from the game's successful D3D9 factory.
 * The alternate bank never binds a texture created by another device. */
static Obj *native_announced,*native_bank_device;
static U native_generation,native_bank_generation;
static Obj *native_names,*native_desc[DESC_BANKS];
static void native_release_atlases(void){
 if(native_names){((U0)native_names->vt[2])(native_names);native_names=0;}
 for(U k=0;k<DESC_BANKS;++k)if(native_desc[k]){
  Obj*x=native_desc[k];native_desc[k]=0;((U0)x->vt[2])(x);
 }
}
static Obj *native_atlas(Obj*d,const char*file){
 Obj*x=0;Lock q;
 if(!exact_file(file,item_bitmap,sizeof item_bitmap))return 0;
 if(((MakeTexture)d->vt[23])(d,256,256,1,0,21,1,&x,0)<0||!x)return 0;
 if(((LockProc)x->vt[19])(x,0,&q,0,0)<0){((U0)x->vt[2])(x);return 0;}
 if(!q.bits||q.pitch<1024){((UnlockProc)x->vt[20])(x,0);((U0)x->vt[2])(x);return 0;}
 for(U y=0;y<256;++y)for(U i=0;i<1024;++i)q.bits[y*q.pitch+i]=item_bitmap[y*1024+i];
 if(((UnlockProc)x->vt[20])(x,0)<0){((U0)x->vt[2])(x);return 0;}
 return x;
}
static I native_atlas_ready(Obj*s){
 if(!desc_armed||!private_item_atlas||s!=native_announced)return 0;
 if(native_bank_device==s&&native_bank_generation==native_generation)return native_names!=0;
 native_release_atlases();
 native_bank_device=s;native_bank_generation=native_generation;
 native_names=native_atlas(s,"qa-inventory-name-only.bgra");
 if(!native_names)return 0;
 for(U k=0;k<DESC_BANKS;++k){
  char f[]="qa-desc-00.bgra";f[8]=(char)('0'+k/10);f[9]=(char)('0'+k%10);
  native_desc[k]=native_atlas(s,f);
  if(!native_desc[k]){native_release_atlases();return 0;}
 }
 OutputDebugStringA("RE2 native inventory atlases rebuilt on renderer device");
 return 1;
}
static I native_name_only(Obj*s,U type,U n,const void*mem,U stride,I*r){
 if(!qa_item_live||!active_tex||!mem||(type!=4&&type!=5&&type!=6)||n!=2||stride!=32)return 0;
 Obj*orig=(Obj*)active_tex;Desc size;U fvf=0;
 if(((GetFVF)s->vt[90])(s,&fvf)<0||(fvf&0x00e)!=4||((U0)orig->vt[10])(orig)!=3||
    ((Describe)orig->vt[17])(orig,0,&size)<0||size.width!=256||size.height!=256)return 0;
 I x0=10000,y0=10000,x1=-10000,y1=-10000;
 for(U j=0;j<(type==4?6:4);++j){
  const float*p=(const float*)((const unsigned char*)mem+j*stride);
  if(!(p[0]>-5000&&p[0]<5000&&p[1]>-5000&&p[1]<5000))return 0;
  I x=(I)p[0],y=(I)p[1];if(x<x0)x0=x;if(x>x1)x1=x;if(y<y0)y0=y;if(y>y1)y1=y;
 }
 const float*p=mem;
 if(!(p[6]>=0&&p[6]<1&&p[7]>=0&&p[7]<1)||
    !qa_name_quad(qa_item_live,x0,y0,x1-x0,y1-y0,(U)(p[6]*256),(U)(p[7]*256)))return 0;
 if(real_bind(s,0,native_names)<0)return 0;
 *r=draw_name_mask(s,type,mem,stride);
 if(real_bind(s,0,orig)<0)failure("RE2 native name original texture restore failed");
 return 1;
}

/* The real Windows item-box frame begins with two exact scrollbar arrows
 * and closes with its rail. Witnessed on the actual alternate D3D9 device.
 * Never infer context from a font texture or a label alone. */
static BoxNameGlyph native_box_row[16];
static Obj *native_box_row_tex,*native_box_device;
static U native_box_count,native_box_stage,native_box_draws,native_box_generation;
static I native_box_y,native_box_next;

static void native_box_flush(Obj*s,Obj*current,I can_draw){
 if(!native_box_count)return;
 Obj *old=native_box_row_tex;
 if(can_draw&&(old==current||real_bind(s,0,old)>=0)){
  for(U i=0;i<native_box_count;++i)raw_dpu(s,4,2,native_box_row[i].quad,32);
  if(old!=current&&real_bind(s,0,current)<0)failure("RE2 native box restore source failed");
 }
 native_box_count=0;native_box_row_tex=0;
 ((U0)old->vt[2])(old);
}
static I native_box_label(Obj*s,Obj*t,U type,U n,const void*mem,U stride,I*result){
 if(native_box_generation!=native_generation||native_box_device!=s){
  native_box_flush(s,t,0);native_box_stage=0;native_box_generation=native_generation;native_box_device=s;
 }
 if(type!=4||n!=2||stride!=32||!mem||!t)goto other;
 const float(*p)[8]=mem;
 float x=1000,y=1000,X=-1,Y=-1,u=2,v=2,Ux=-1,V=-1;
 for(U i=0;i<6;++i){
  if(!(p[i][0]>=0&&p[i][0]<640&&p[i][1]>=0&&p[i][1]<480&&p[i][6]>=0&&p[i][6]<=1&&p[i][7]>=0&&p[i][7]<=1))goto other;
  if(p[i][0]<x)x=p[i][0]; if(p[i][0]>X)X=p[i][0];
  if(p[i][1]<y)y=p[i][1]; if(p[i][1]>Y)Y=p[i][1];
  if(p[i][6]<u)u=p[i][6]; if(p[i][6]>Ux)Ux=p[i][6];
  if(p[i][7]<v)v=p[i][7]; if(p[i][7]>V)V=p[i][7];
 }
 U ix=(U)x,iy=(U)y,iw=(U)X-ix,ih=(U)Y-iy;
 U iu=(U)(u*256+.04f),iv=(U)(v*256+.04f);
 U uw=(U)((Ux-u)*256+.04f),vh=(U)((V-v)*256+.04f);
 if(ix==201&&iw==40&&ih==40&&iu==18&&uw==20&&vh==20&&
    ((iy==37&&iv==80)||(iy==281&&iv==120))&&box_name_font(s,t)&&
    ((const U*)mem)[4]==0xffffffff){
  native_box_flush(s,t,1);
  if(iy==37){native_box_stage=1;native_box_draws=0;}
  else if(native_box_stage==1&&native_box_draws<4){native_box_stage=2;native_box_draws=0;}
  return 0;
 }
 if(native_box_stage&&++native_box_draws>500){native_box_flush(s,t,1);native_box_stage=0;}
 if(ix==411&&iy==49&&iw==16&&ih==260&&iu==0&&iv==60&&uw==8&&vh==130){
  native_box_flush(s,t,1);native_box_stage=0;return 0;
 }
 if(native_box_stage!=2||iw!=28||ih!=28||uw!=14||vh!=14)goto other;
 I left=iy==349?31:iy>=45&&iy<=285?27:-1;
 if(left<0||ix<(U)left||ix>(U)left+15*28||(ix-(U)left)%28)goto other;
 if(!box_name_font(s,t))goto other;
 Obj *atlas=s==owner?private_item_atlas:(native_atlas_ready(s)?native_names:0);
 if(!atlas)goto other;
 if(native_box_count&&(native_box_row_tex!=t||native_box_y!=(I)iy||native_box_next!=(I)ix))
  native_box_flush(s,t,1);
 if(!native_box_count){native_box_y=iy;native_box_row_tex=t;((U0)t->vt[1])(t);}
 BoxNameGlyph *g=&native_box_row[native_box_count++];
 g->u=iu;g->v=iv;
 for(U i=0;i<6;++i)for(U j=0;j<8;++j)((U*)g->quad[i])[j]=((const U*)p[i])[j];
 native_box_next=(I)ix-28;
 *result=0;
 if((I)ix!=left)return 1;
 const unsigned char *au=0,*av=0;
 I len=box_row_catalog(native_box_count,native_box_row,&au,&av);
 if(!len||real_bind(s,0,atlas)<0){native_box_flush(s,t,1);return 1;}
 for(U j=native_box_count-(U)len;j<native_box_count;++j){
  float (*q)[8]=native_box_row[j].quad;
  if(au){
   U k=native_box_count-j-1;
   for(U i=0;i<6;++i){
    q[i][6]=(float)(au[k]+(q[i][0]==q[0][0]?0:14))/256;
    q[i][7]=(float)(av[k]+(q[i][1]==q[0][1]?0:14))/256;
   }
  }
  I rc=draw_name_mask(s,4,q,32);
  if(rc<0)*result=rc;
 }
 if(real_bind(s,0,t)<0)failure("RE2 native box original texture restore failed");
 native_box_flush(s,t,0);
 return 1;
other:
 native_box_flush(s,t,1);
 return 0;
}
#ifdef RE2_DESC_TRACE
/* Isolated VM QA, opt-in. Bounded geometry and metadata; no text bytes. */
static void native_box_probe(Obj*s,Obj*t,U type,U n,const void*mem,U stride){
 static U ticks, enabled, seen[192][8], count;
 if(++ticks%128==1){
  P f=CreateFileA("re2-qa-box.arm",0x80000000UL,7,0,3,128,0);
  enabled=f!=(P)-1;if(enabled)CloseHandle(f);
 }
 if(!enabled||count>=192||!t||!mem||type!=4||n!=2||stride!=32)return;
 const float (*p)[8]=mem;
 float x=1000,y=1000,X=-1,Y=-1,u=2,v=2,Ux=-1,V=-1;
 for(U i=0;i<6;++i){
  if(!(p[i][0]>=-2&&p[i][0]<650&&p[i][1]>=-2&&p[i][1]<490&&p[i][6]>=-.01&&p[i][6]<1.01&&p[i][7]>=-.01&&p[i][7]<1.01))return;
  if(p[i][0]<x)x=p[i][0];if(p[i][0]>X)X=p[i][0];
  if(p[i][1]<y)y=p[i][1];if(p[i][1]>Y)Y=p[i][1];
  if(p[i][6]<u)u=p[i][6];if(p[i][6]>Ux)Ux=p[i][6];
  if(p[i][7]<v)v=p[i][7];if(p[i][7]>V)V=p[i][7];
 }
 if(x>450||y>390||((X-x)<25&&(Y-y)<25))return;
 if(((U0)t->vt[10])(t)!=3)return;
 Desc d;if(((Describe)t->vt[17])(t,0,&d)<0)return;
 U z[]={((U)(I)(x*4)<<16)|((U)(I)(y*4)&65535),
  ((U)(I)((X-x)*4)<<16)|((U)(I)((Y-y)*4)&65535),
  ((U)(I)(u*1024)<<16)|((U)(I)(v*1024)&65535),
  ((U)(I)((Ux-u)*1024)<<16)|((U)(I)((V-v)*1024)&65535),
  (d.width<<16)|d.height,(d.pool<<16)|d.format,((const U*)mem)[4],
  (s==owner?1U:0U)|(box_frame?2U:0U)|(t==box_panel_target?4U:0U)};
 for(U i=0;i<count;++i){U k=0;while(k<8&&seen[i][k]==z[k])++k;if(k==8)return;}
 for(U k=0;k<8;++k)seen[count][k]=z[k];++count;
 char line[74];for(U i=0;i<8;++i){item_hex(line+9*i,z[i]);line[9*i+8]=' ';}
 line[72]='\r';line[73]='\n';
 P f=CreateFileA("re2-box-native-geometry.log",4,3,0,4,0x80,0);
 if(f!=(P)-1){U wrote=0;WriteFile(f,line,sizeof line,&wrote,0);CloseHandle(f);}
}
#endif
static I WIN native_ddraw_dpu(Obj*s,U type,U n,const void*mem,U stride){
 DPU call=(DPU)s->vt[83];
 if(call==traced_dpu)return call(s,type,n,mem,stride);
 if((s!=owner&&s!=native_announced)||!call||!s->vt[64]||!s->vt[65]||s->vt[65]==(P)qa_bind)
  return call?call(s,type,n,mem,stride):-1;
 static I entered;
 if(entered)return call(s,type,n,mem,stride);
 entered=1;
 Obj*tex=0;I h=((ReadTexture)s->vt[64])(s,0,&tex);
 if(h<0){entered=0;return call(s,type,n,mem,stride);}
#ifdef RE2_WINDOWS_RELEASE_RUNTIME
 native_room_observe_texture(s,tex);
#endif
#ifdef RE2_DESC_TRACE
 native_box_probe(s,tex,type,n,mem,stride);
#endif
 P saved_tex=active_tex;
 DPU saved_raw=raw_dpu;
 Bind saved_bind=real_bind;
 active_tex=tex;raw_dpu=call;real_bind=(Bind)s->vt[65];
 I result;
 if(s==owner)result=traced_dpu(s,type,n,mem,stride);
 else if(native_box_label(s,tex,type,n,mem,stride,&result)){}
 else if(native_atlas_ready(s)){
  Obj*first=owner;Obj*saved[DESC_BANKS];
  owner=s;
  for(U i=0;i<DESC_BANKS;++i){saved[i]=desc_atlas[i];desc_atlas[i]=native_desc[i];}
  I displayed=desc_draw(s,type,n,mem,stride,&result)||native_name_only(s,type,n,mem,stride,&result);
  for(U i=0;i<DESC_BANKS;++i)desc_atlas[i]=saved[i];
  owner=first;
  if(!displayed)result=call(s,type,n,mem,stride);
 }else result=call(s,type,n,mem,stride);
 real_bind=saved_bind;raw_dpu=saved_raw;active_tex=saved_tex;
 if(tex)((U0)tex->vt[2])(tex);
 entered=0;
 return result;
}
static void install_ddraw_dpu(void){
 static I ready;
 if(ready)return;
 U base=(U)GetModuleHandleA("ddraw.dll");
 if(!base)return;
 const U rvas[]={0x2e5b1,0x3a950,0x47351};
 static const unsigned char expect[3][10]={
  {0x02,0x6a,0x04,0x50,0xff,0x92,0x4c,0x01,0x00,0x00},
  {0x02,0x6a,0x04,0x50,0xff,0x92,0x4c,0x01,0x00,0x00},
  {0x18,0x52,0x52,0x50,0xff,0x91,0x4c,0x01,0x00,0x00}};
 for(U i=0;i<3;++i){
  U a=base+rvas[i];
  if(!writer_readable(a-4,10,base))return;
  if(i<2&&!writer_equal(a-4,expect[i],10))return;
  if(i==2&&!writer_equal(a-2,expect[i]+2,8))return;
 }
 U original[3],done=0;
 for(U i=0;i<3;++i) {
  U a=base+rvas[i];
  if(!VirtualProtect((void*)a,6,0x40,&original[i]))break;
  ++done;
 }
 if(done!=3){
  U ignored;
  for(U i=0;i<done;++i)VirtualProtect((void*)(base+rvas[i]),6,original[i],&ignored);
  return;
 }
 for(U i=0;i<3;++i){
  U a=base+rvas[i], delta=(U)native_ddraw_dpu-a-5,ignored;
  volatile unsigned char*q=(void*)a;
  q[0]=0xe8;
  for(U j=0;j<4;++j)q[j+1]=delta>>(j*8);
  q[5]=0x90;
  FlushInstructionCache(GetCurrentProcess(),(void*)a,6);
  VirtualProtect((void*)a,6,original[i],&ignored);
 }
 ready=1;
#ifdef RE2_NATIVE_DDRAW_TEST
 OutputDebugStringA("RE2 native DDraw draw-site test enabled");
#endif
}
#endif
static I WIN traced_present(Obj*s,const void *a,const void*b,P c,const void*d){
#ifdef RE2_NATIVE_DDRAW_PATH
 extreme_writer_flush(s,0);
#endif
 inventory_alias_flush(s);
 box_row_flush(s);
 result_flush(s,0);
 costume_flush(s);costume_title=0;
 footer_flush_original(s);
 #ifdef RE2_DESC_TRACE
 trace_flow(5,s,0);
 #endif
 file_selected=0; qa_item_live=0;box_frame=0;terminal_native_frame=0;pickup_live_id=0;return raw_present(s,a,b,c,d);
}
static I WIN qa_create(Obj *self,U adapter,U type,P focus,U flags,P params,Obj **out) {
 I hr=real_create(self,adapter,type,focus,flags,params,out);
#ifdef RE2_NATIVE_DDRAW_PATH
 if(hr>=0&&out&&*out){native_announced=*out;++native_generation;}
#ifdef RE2_WINDOWS_RELEASE_RUNTIME
 if(hr>=0&&out&&*out)native_room_clear();
#endif
#endif
#ifdef RE2_DESC_TRACE
 if(hr>=0&&out&&*out)trace_flow(6,*out,!!owner);
 else trace_flow(11,self,(U)hr);
#endif
 if(hr>=0 && out && *out && !owner) {
  owner=*out;
  P *vt=owner->vt;
  real_update=(Update)vt[31]; real_bind=(Bind)vt[65];
  real_reset=(Reset)vt[16]; raw_present=(Show)vt[17];
  raw_dp=(DP)vt[81]; raw_dip=(DIP)vt[82];
  raw_dpu=(DPU)vt[83]; raw_dipu=(DIPU)vt[84];
  const SlotHook hooks[]={
   {31,(P)qa_update},{65,(P)qa_bind},{16,(P)qa_reset},
   {81,(P)traced_dp},{82,(P)traced_dip},{83,(P)traced_dpu},
   {84,(P)traced_dipu},{17,(P)traced_present}
  };
  if(!set_hooks(vt,hooks,sizeof hooks/sizeof *hooks)) {
   owner=0; OutputDebugStringA("RE2: device hooks unavailable"); return hr;
  }
  prepare_name_atlas(owner);
  arm_desc(owner);
 }
 return hr;
}
void qa_save_ui_enable(void);
void qa_item_marker(void);
#if defined(RE2_NATIVE_DDRAW_TEST) && defined(RE2_SAVE_ROUTE_WITNESS)
IMP I WIN WriteFile(P,const void*,U,U*,P);
IMP U WIN GetEnvironmentVariableA(const char*,char*,U);
/* Lab-only: report a category, never an actual path. */
IMP void WIN ExitProcess(U);
static void save_route_log(char result){
 P f=CreateFileA("re2-save-order.txt",0x40000000,1,0,2,128,0);
 if(f!=(P)-1){U count=0;WriteFile(f,&result,1,&count,0);CloseHandle(f);}
}
static void save_route_witness(void){
 static I once;
 char expected[260];
 U got=GetEnvironmentVariableA("RE2_QA_SAVE_WITNESS",expected,sizeof expected);
 if(once++||!got||got>=sizeof expected)return;
 const U label=0x545bb0, slot=0x6758d0, image=0x400000;
 char result='?';
 if(writer_readable(label,10,image)&&writer_equal(label,(const unsigned char*)"Save Path",10)&&
    writer_readable(slot,260,image)){
  const volatile unsigned char *src=(const volatile unsigned char*)slot;
  result=!*src?'E':writer_equal(slot,(const unsigned char*)expected,got+1)?'Q':'O';
 }
 save_route_log(result);
}
/* Windows QA only; no stock path or data is written by this code. */
static void save_route_redirect(void){
 static I already;
 char path[260];
 U n=GetEnvironmentVariableA("RE2_QA_SAVE_REDIRECT",path,sizeof path);
 if(!n||already)return;
 const U label=0x545bb0, image=0x400000;
 const unsigned char reference[]={0x68,0xb0,0x5b,0x54,0,0x52,0xff,0x15,0,0xe0,0x51,0};
 const U a_le=0x4e0972,a_cl=0x4e0be2;
 I le=writer_readable(a_le,sizeof reference,image)&&writer_equal(a_le,reference,sizeof reference);
 I cl=writer_readable(a_cl,sizeof reference,image)&&writer_equal(a_cl,reference,sizeof reference);
 const U slot=le?0x6758d0:0x675940;
 U lp=0,bp=0,ignored=0;
 char fail=0;
 if(le==cl)fail='A';
 else if(n<10||n>=sizeof path||path[n-1]!=92||path[1]!=':'||path[2]!=92)fail='P';
 else if(!writer_readable(label,10,image)||!writer_equal(label,(const unsigned char*)"Save Path",10))fail='L';
 else if(!writer_readable(slot,sizeof path,image))fail='B';
 else if(!VirtualProtect((void*)label,10,4,&lp)||!VirtualProtect((void*)slot,n+1,4,&bp))fail='V';
 if(fail){save_route_log(fail);ExitProcess(42);return;}
 for(U i=0;i<=n;++i)((volatile unsigned char*)slot)[i]=(unsigned char)path[i];
 for(U i=0;i<10;++i)((volatile unsigned char*)label)[i]=(unsigned char)"ZH Save P"[i];
 I a=VirtualProtect((void*)label,10,lp,&ignored);
 I b=VirtualProtect((void*)slot,n+1,bp,&ignored);
 if(!a||!b){save_route_log('F');ExitProcess(43);return;}
 already=1;save_route_log('R');
}
#endif
#ifdef RE2_WINDOWS_RELEASE_RUNTIME
#include "windows_save_path.h"
#include "windows_room_route.h"
IMP U WIN GetModuleFileNameA(P,char*,U);
IMP U WIN GetFileAttributesA(const char*);
IMP P WIN GetModuleHandleA(const char*);
IMP void WIN ExitProcess(U);

/* Observe this shipped game's validated process-local file slot, never system
 * calls from other processes. The Windows driver consumes the same bank set
 * as Proton's watcher but does not use the watcher's filesystem token. */
IMP U WIN GetFullPathNameA(const char*,U,char*,char**);
IMP U WIN GetLastError(void);
IMP void WIN SetLastError(U);
static const Re2RoomEntry windows_rooms[]={
#include "windows-room-index.inc"
};
typedef P(WIN *Re2FileOpen)(const char*,U,U,P,U,U,P);
static Re2FileOpen windows_file_open;
static Re2RoomRoute windows_route;
static unsigned windows_route_lock,windows_actor,windows_root_len;
static char windows_root[RE2_WIN_PATH_CAP];

static void windows_room_lock(void){
 while(__atomic_exchange_n(&windows_route_lock,1,__ATOMIC_ACQUIRE))
  __asm__ __volatile__("pause");
}
static void windows_room_unlock(void){__atomic_store_n(&windows_route_lock,0,__ATOMIC_RELEASE);}
static I windows_room_current(void){
 windows_room_lock();
 re2_room_expire(&windows_route,GetTickCount());
 I room=windows_route.active;
 windows_room_unlock();
 return room;
}
static P WIN windows_room_open(const char *path,U access,U share,P security,U disposition,U flags,P template){
 P result=windows_file_open(path,access,share,security,disposition,flags,template);
 U err=GetLastError();
 if(result!=(P)-1 && path && disposition==3){
  U count=0;
  while(count<RE2_WIN_PATH_CAP && path[count])++count;
  const char *ext=count>=4 && count<RE2_WIN_PATH_CAP ? path+count-4 : 0;
  if(ext && (re2_win_equal_ci(ext,".rdt")||re2_win_equal_ci(ext,".sap"))){
   char full[RE2_WIN_PATH_CAP];
   U n=GetFullPathNameA(path,sizeof full,full,0),i=0;
   if(n>windows_root_len&&n<sizeof full) {
    for(;i<windows_root_len;++i)
     if(room_char((unsigned char)full[i])!=room_char((unsigned char)windows_root[i]))break;
    if(i==windows_root_len){
     windows_room_lock();
     U now=GetTickCount();
     re2_room_observe(&windows_route,windows_rooms,sizeof windows_rooms/sizeof *windows_rooms,
                      windows_actor,full+i,now);
     windows_room_unlock();
    }
   }
  }
 }
 SetLastError(err);
 return result;
}
static I windows_install_room_route(const char *root,U length,I claire){
 P mod=GetModuleHandleA("kernel32.dll");
 P live=mod?GetProcAddress(mod,"CreateFileA"):0;
 const U slot=0x51e0ac;
 if(!length||length>=sizeof windows_root||!live||
    !writer_readable(slot,sizeof(P),0x400000)||*(P volatile*)slot!=live)return 0;
 for(U i=0;i<length;++i)windows_root[i]=root[i];
 windows_root[length]=0;
 windows_root_len=length;
 windows_actor=(unsigned)claire;
 windows_file_open=(Re2FileOpen)live;
 SlotHook hook={0,(P)windows_room_open};
 return set_hooks((P*)slot,&hook,1);
}
static I release_plain_path(const char*path,I directory){
 U a=GetFileAttributesA(path);
 return a!=0xffffffffUL && !(a&0x400) && !!(a&0x10)==!!directory;
}
static I release_save_route(void){
 static I installed;
 if(installed)return 1;
 char p[RE2_WIN_PATH_CAP], data[sizeof(RE2_WIN_MARKER_DATA)-1];
 U n=GetModuleFileNameA(0,p,sizeof p);
 I claire=0;
 U d=re2_win_game_dir(p,n,&claire);
 if(!d||d+sizeof(RE2_WIN_MARKER)>=sizeof p||d+sizeof(RE2_WIN_SAVE_DIR)+1>=sizeof p)return 0;
 /* Reject directory junctions/symlinks on the entire isolated path. */
 for(U j=3;j<d;++j)if(p[j]=='\\'){
  p[j]=0;
  I valid=release_plain_path(p,1);
  p[j]='\\';
  if(!valid)return 0;
 }
 const char marker[]=RE2_WIN_MARKER;
 for(U j=0;j<sizeof marker;++j)p[d+j]=marker[j];
 if(!release_plain_path(p,0)||!exact_file(p,data,sizeof data))return 0;
 const char signature[]=RE2_WIN_MARKER_DATA;
 for(U j=0;j<sizeof data;++j)if(data[j]!=signature[j])return 0;
 const char save[]=RE2_WIN_SAVE_DIR;
 for(U j=0;j<sizeof save;++j)p[d+j]=save[j];
 /* The launcher creates this in the isolated copy before launch. */
 if(!release_plain_path(p,1))return 0;
 n=d+sizeof save-1;p[n++]='\\';p[n]=0;

 const U image=0x400000,label=0x545bb0;
 const unsigned char reference[]={0x68,0xb0,0x5b,0x54,0,0x52,0xff,0x15,0,0xe0,0x51,0};
 U site=claire?0x4e0be2:0x4e0972, other=claire?0x4e0972:0x4e0be2;
 U slot=claire?0x675940:0x6758d0;
 if((U)GetModuleHandleA(0)!=image||
    !writer_readable(site,sizeof reference,image)||!writer_equal(site,reference,sizeof reference)||
    (writer_readable(other,sizeof reference,image)&&writer_equal(other,reference,sizeof reference))||
    !writer_readable(label,10,image)||!writer_equal(label,(const unsigned char*)"Save Path",10)||
    !writer_readable(slot,sizeof p,image))return 0;
 U lp=0,bp=0,ignored=0;
 if(!VirtualProtect((void*)label,10,4,&lp))return 0;
 if(!VirtualProtect((void*)slot,n+1,4,&bp)){
  VirtualProtect((void*)label,10,lp,&ignored);return 0;
 }
 for(U i=0;i<=n;++i)((volatile unsigned char*)slot)[i]=(unsigned char)p[i];
 for(U i=0;i<10;++i)((volatile unsigned char*)label)[i]=(unsigned char)"ZH Save P"[i];
 I a=VirtualProtect((void*)label,10,lp,&ignored);
 I b=VirtualProtect((void*)slot,n+1,bp,&ignored);
 if(!a||!b)return 0;
 if(!windows_install_room_route(p,d,claire))
  OutputDebugStringA("RE2-BANK original room observer unavailable");
 installed=1;
 return 1;
}
#endif
Obj * WIN qa_Direct3DCreate9(U sdk) {
#ifdef RE2_WINDOWS_RELEASE_RUNTIME
 if(!release_save_route())ExitProcess(45);
#endif
#if defined(RE2_NATIVE_DDRAW_TEST) && defined(RE2_SAVE_ROUTE_WITNESS)
 save_route_witness();
 save_route_redirect();
#endif
#ifdef RE2_DESC_TRACE
 trace_flow(7,0,sdk);
#endif
#ifdef RE2_NATIVE_DDRAW_PATH
 install_ddraw_dpu();
#endif
 qa_save_ui_enable();
 qa_item_marker();
 check_desc();
 typedef Obj *(WIN *Factory)(U);
 IMP U WIN GetSystemWow64DirectoryW(unsigned short*,U);
 unsigned short path[272];
 static const unsigned short tail[]={'\\','d','3','d','9','.','d','l','l',0};
 U n=GetSystemWow64DirectoryW(path,260);
 if(!n || n+sizeof tail/sizeof *tail>sizeof path/sizeof *path)return 0;
 for(U i=0;i<sizeof tail/sizeof *tail;++i)path[n+i]=tail[i];
 P module=LoadLibraryExW(path,0,0);
 Factory f=module?(Factory)GetProcAddress(module,"Direct3DCreate9"):0;
 if(!f || (P)f==(P)qa_Direct3DCreate9)return 0;
 Obj *o=f(sdk);
#ifdef RE2_DESC_TRACE
 if(o)trace_flow(8,o,!real_create?1:o->vt[16]==(P)real_create?2:o->vt[16]==(P)qa_create?3:4);
 else trace_flow(8,0,0);
#endif
 if(o && (!real_create || o->vt[16]==(P)real_create)) {
  if(!real_create) {
   ready=1;
   for(I i=0;i<CHAPTER_COUNT;++i) {
    char path[]="fallback-preview-font0.bgra";
    I ch=chapters[i];path[21]=(char)('0'+ch);
    if(!exact_file(path,base[ch],sizeof base[ch]))ready=0;
   }
   OutputDebugStringA(ready?"RE2-BANK preview bank ready":"RE2-BANK fatal invalid fallback");
  }
  real_create=(Create)o->vt[16];
  const SlotHook create_hook={16,(P)qa_create};
  if(!set_hooks(o->vt,&create_hook,1))
   OutputDebugStringA("RE2: factory hook unavailable");
 }
 return o;
}
void *memcpy(void *dst,const void *src,__SIZE_TYPE__ n){
 volatile unsigned char *d=dst;const volatile unsigned char *s=src;
 for(__SIZE_TYPE__ i=0;i<n;++i)d[i]=s[i];
 return dst;
}
