#if defined(RE2_NATIVE_DDRAW_TEST) || defined(RE2_WINDOWS_RELEASE_RUNTIME)
#define RE2_NATIVE_DDRAW_PATH
#endif
/* Claire and Leon local QA: private display-only localization for three exact labels.
 * This is deliberately tied to the verified QA executable and not a release. */
typedef void *H;
typedef int I;
typedef unsigned long U;
typedef unsigned short W;
typedef unsigned char B;
#define WIN __attribute__((stdcall))
#define IMP __declspec(dllimport)
typedef struct {I x,y;} Size;
typedef struct {I l,t,r,b;} Rect;
typedef struct {U addr,base,initial,count,state,protect,kind;} Mem;
typedef I (WIN *ExtentA)(H,const char*,I,Size*);
typedef I (WIN *DrawA)(H,I,I,U,const Rect*,const char*,U,const I*);
typedef H (WIN *FontW)(I,I,I,I,I,U,U,U,U,U,U,U,U,const W*);
typedef I (WIN *ExtentW)(H,const W*,I,Size*);
typedef I (WIN *DrawW)(H,I,I,U,const Rect*,const W*,U,const I*);
typedef H (WIN *Select)(H,H);
typedef U (WIN *Indices)(H,const W*,I,W*,U);
IMP H WIN LoadLibraryA(const char*);
IMP H WIN GetProcAddress(H,const char*);
IMP U WIN VirtualQuery(const void*,Mem*,U);
IMP I WIN VirtualProtect(void*,U,U,U*);
IMP void WIN OutputDebugStringA(const char*);
static ExtentA orig_extent;
static DrawA orig_draw;
static ExtentW extentw;
static DrawW draww;
static Select selectobj;
static Indices indices;
static H font;
static U seen, extent_return, shadow_return, main_return;
volatile U qa_save_screen_frame;
volatile U qa_clear_screen_frame;
volatile I qa_save_ui_actor=-1;
static const W face[]={'M','i','c','r','o','s','o','f','t',' ','Y','a','H','e','i',0};
typedef struct {U n, count;I y;B jp[8]; W zh[4];const char *mark;} Label;
static const Label labels[]={
 {6,2,20,{0x83,0x8d,0x81,0x7c,0x83,0x68},{0x8bfb,0x6863,0,0},"RE2-UI load zh native"},
 {6,2,20,{0x83,0x5a,0x81,0x5b,0x83,0x75},{0x5b58,0x6863,0,0},"RE2-UI save zh native"},
 {8,4,100,{0x90,0x56,0x8b,0x4b,0x8d,0xec,0x90,0xac},{0x65b0,0x5efa,0x5b58,0x6863},"RE2-UI new zh native"}
};
static I eq(const B *a,const B *b,U n){for(U i=0;i<n;++i)if(a[i]!=b[i])return 0;return 1;}
static const Label *label(const char*s,U n){if(!s)return 0;for(U i=0;i<3;++i)if(n==labels[i].n&&eq((const B*)s,labels[i].jp,n))return &labels[i];return 0;}
/* QA only: observe ordinary render calls that show a scratch game actor's save label. */
static void mark32(char *t,U v){for(I k=7;k>=0;--k){t[k]="0123456789abcdef"[v&15];v>>=4;}}
static void watch_save_label(const char*s,U n,U ret,I x,I y,U flags,const Rect*r,I extent){
 static const B le[]={131,140,131,73,131,147},cl[]={131,78,131,140,131,65};
 static U seen[24],count;
 if(!s||n<6||n>90||count>=24)return;
 const B*p=(const B*)s;
 if(!eq(p,le,6)&&!eq(p,cl,6))return;
 U id=ret^(U)(y+1)*16777619UL;for(U z=0;z<count;++z)if(seen[z]==id)return;
 seen[count++]=id;
 const char* label=extent?"RE2-SAVE-LABEL extent ":"RE2-SAVE-LABEL draw   ";
 char msg[310]; U k=0;while(label[k]){msg[k]=label[k];++k;}
 const U values[]={ret,(U)x,(U)y,flags,r?(U)r->l:0,r?(U)r->r:0,r?(U)r->t:0,r?(U)r->b:0,n};
 for(U i=0;i<sizeof values/sizeof values[0];++i){mark32(msg+k,values[i]);k+=8;msg[k++]=' ';}
 const char *d="0123456789abcdef";
 for(U n0=0;n0<n;++n0){msg[k++]=d[p[n0]>>4];msg[k++]=d[p[n0]&15];}
 msg[k]=0;OutputDebugStringA(msg);
}
static H choose(H dc,const Label *a){
 W dots[4];H old=selectobj(dc,font);
 if(!old||old==(H)-1)return 0;
 if(indices(dc,a->zh,(I)a->count,dots,1)!=(U)a->count){selectobj(dc,old);return 0;}
 for(U i=0;i<a->count;++i)if(dots[i]==0xffff){selectobj(dc,old);return 0;}
 return old;
}
/* Render-only labels for witnessed native location records. */
typedef struct {U n,count; B jp[42]; W zh[18];} Place;
static const Place places[]={
 {16,6,{140,164,139,134,143,138,129,64,129,64,129,64,142,212,147,224},{30740,31350,25152,12288,36710,21410}},
 {16,7,{140,120,142,64,143,144,129,64,149,168,146,117,143,172,137,174},{35686,32626,12288,20648,29289,23567,23627}},
 {12,3,{131,75,131,147,131,86,131,135,131,98,131,118},{26538,26800,24215}},
 {16,6,{140,164,139,134,143,138,131,130,131,106,131,94,129,124,142,186},{30740,31350,25152,30417,25511,23460}},
 {16,7,{140,164,139,134,143,138,129,64,129,64,140,120,148,245,142,186},{30740,31350,25152,12288,35686,21355,23460}},
 {16,7,{140,164,139,134,143,138,129,64,131,124,131,147,131,118,142,186},{30740,31350,25152,12288,27700,27893,23460}},
 {16,6,{141,72,143,234,129,64,129,64,131,112,131,108,131,139,142,186},{24037,21378,12288,25511,21046,23460}},
 {16,7,{137,186,144,133,129,64,143,136,151,157,131,118,129,91,131,139},{19979,27700,36947,12288,22788,29702,27744}},
 {16,9,{137,186,144,133,129,64,145,230,130,81,138,199,151,157,142,186},{19979,27700,36947,12288,31532,20108,31649,29702,23460}},
 {16,9,{137,186,144,133,129,64,145,230,130,80,138,199,151,157,142,186},{19979,27700,36947,12288,31532,19968,31649,29702,23460}},
 {16,8,{143,136,151,157,143,234,129,64,129,64,137,69,149,168,146,117},{22788,29702,21378,12288,21491,20391,24211,25151}},
 {16,8,{143,136,151,157,143,234,129,64,129,64,141,182,149,168,146,117},{22788,29702,21378,12288,24038,20391,24211,25151}},
 {16,5,{140,120,142,64,143,144,129,64,142,202,144,94,136,195,142,186},{35686,32626,12288,26263,25151}},
 {16,5,{140,120,142,64,143,144,129,64,129,64,131,122,129,91,131,139},{35686,32626,12288,22823,21381}},
 {16,6,{140,120,142,64,143,144,129,64,129,64,145,210,141,135,142,186},{35686,32626,12288,31561,20505,23460}},
};
#ifdef RE2_WINDOWS_RELEASE_RUNTIME
#include "windows-save-name.h"
#endif
typedef struct {U n;W text[32];} DisplayName;
static I save_display_name(const char*s,U n,DisplayName*out){
 static const B jp[2][6]={{131,140,131,73,131,147},{131,78,131,140,131,65}};
 static const W words[2][3]={{0x91cc,0x6602,0},{0x514b,0x83b1,0x5c14}};
 const B*p=(const B*)s;
#ifdef RE2_WINDOWS_RELEASE_RUNTIME
 Re2SaveNameSuffix suffix=re2_save_name_suffix(p,n);
 n=suffix.stem;
#endif
 if(!p||n<14||n>66||n%2)return 0;
 I role=eq(p,jp[0],6)?0:eq(p,jp[1],6)?1:-1;
 if(role<0)return 0;
 U i=6,z=0;
 for(U k=0;k<(U)(role?3:2);++k)out->text[z++]=words[role][k];

 /* Exact filename stems persisted by the engine for clear records. */
 static const B start_tail[]={0x83,0x56,0x83,0x69,0x83,0x8a,0x83,0x49,0x81,0x40,0x82,0x50,0x82,0x93,0x82,0x94};
 static const B clear_tail[]={0x83,0x56,0x83,0x69,0x83,0x8a,0x83,0x49,0x81,0x40,0x82,0x51,0x82,0x8e,0x82,0x84};
 U second=(n==32&&p[6]==0x97&&p[7]==0xa0), q=second?8:6;
 if((second||n==30)&&p[q]==0x81&&p[q+1]==0x51&&
    p[q+2]==0x82&&p[q+3]>=0x4f&&p[q+3]<=0x58&&p[q+4]==0x82&&p[q+5]>=0x4f&&p[q+5]<=0x58&&
    p[q+6]==0x81&&p[q+7]==0x51&&eq(p+q+8,second?clear_tail:start_tail,sizeof clear_tail)){
  out->text[z++]=second?0xff22:0xff21;out->text[z++]=0xff3f;
  out->text[z++]=0xff10+(p[q+3]-0x4f);out->text[z++]=0xff10+(p[q+5]-0x4f);out->text[z++]=0xff3f;
  out->text[z++]=0x7b2c;out->text[z++]=second?0x4e8c:0x4e00;out->text[z++]=0x7bc7;
  goto save_complete;
 }
 // Native route numeral (if present) and exact two-digit save number.
 if(n-i>=2&&p[i]==0x82&&p[i+1]>=0x50&&p[i+1]<=0x51){
  out->text[z++]=0xff10+(p[i+1]-0x4f);i+=2;
 }
 if(n-i<8||p[i]!=0x81||p[i+1]!=0x51)return 0;
 i+=2;out->text[z++]=0xff3f;
 for(U k=0;k<2;++k){
  if(p[i]!=0x82||p[i+1]<0x4f||p[i+1]>0x58)return 0;
  out->text[z++]=0xff10+(p[i+1]-0x4f);i+=2;
 }
 if(p[i]!=0x81||p[i+1]!=0x51)return 0;
 i+=2;out->text[z++]=0xff3f;
 for(U j=0;j<sizeof places/sizeof places[0];++j){
  const Place*a=&places[j];
  if(n-i!=a->n||!eq(p+i,a->jp,a->n))continue;
  if(z+a->count>23)return 0;
  for(U k=0;k<a->count;++k)out->text[z++]=a->zh[k];
  goto save_complete;
 }
 return 0;
save_complete:
#ifdef RE2_WINDOWS_RELEASE_RUNTIME
 if(suffix.digits){
  if(z+1+suffix.digits>32)return 0;
  out->text[z++]=0xff3f;
  for(U j=0;j<suffix.digits;++j)out->text[z++]=0xff10+(p[n+1+j]-'0');
 }
#endif
 out->n=z;return 1;
}
static H choose_display(H dc,const DisplayName *a){
 W dots[32];
 if(!a->n||a->n>32)return 0;
 H prev=selectobj(dc,font);
 if(!prev||prev==(H)-1)return 0;
 if(indices(dc,a->text,(I)a->n,dots,1)!=(U)a->n){selectobj(dc,prev);return 0;}
 for(U i=0;i<a->n;++i)if(dots[i]==0xffff){selectobj(dc,prev);return 0;}
 return prev;
}
static I WIN __attribute__((noinline)) extent_hook(H dc,const char*s,I n,Size*out){
 I result=orig_extent(dc,s,n,out);
 if(n>0)watch_save_label(s,(U)n,(U)__builtin_return_address(0),0,-1,0,0,1);
 if(result&&(U)__builtin_return_address(0)==extent_return&&out&&n>=0){
  const Label *a=label(s,(U)n);
  if(a){H old=choose(dc,a);if(old){Size z;if(extentw(dc,a->zh,(I)a->count,&z)&&z.x==(I)a->count*24)out->x=z.x;selectobj(dc,old);}}
  else{
   DisplayName dn;
   if(save_display_name(s,(U)n,&dn)){
    H old=choose_display(dc,&dn);
    if(old){Size z;if(extentw(dc,dn.text,(I)dn.n,&z)&&z.x==(I)dn.n*24)out->x=z.x;selectobj(dc,old);}
   }
  }
 }
 return result;
}

/* Only the witnessed footer labels: same GDI shadow and main layers.
 * Never changes the native menu rows, their values, or any filename. */
static const struct {U n,count; B jp[22]; W zh[6]; const char* mark;} empty_footer_labels[]={
 {8,3,{0x83,0x74,0x83,0x48,0x83,0x8b,0x83,0x5f},{0x6587,0x4ef6,0x5939},"RE2-EMPTY-ZH folder"},
 {22,6,{0x83,0x8d,0x81,0x5b,0x83,0x68,0x89,0xe6,0x96,0xca,0x82,0xa9,0x82,0xe7,0x94,0xb2,0x82,0xaf,0x82,0xdc,0x82,0xb7},{0x9000,0x51fa,0x8bfb,0x6863,0x754c,0x9762},"RE2-EMPTY-ZH exit"},
};
#if defined(RE2_DESC_TRACE) && defined(RE2_NATIVE_DDRAW_PATH)
IMP H WIN CreateFileA(const char*,U,U,H,U,U,H);
IMP I WIN WriteFile(H,const void*,U,U*,H);
IMP I WIN CloseHandle(H);
static void trace_exact_read_footer(I x,I y,U flags,const Rect*r,const char*s,U n,const I*dx,U ret){
 static U emitted;
 if(emitted>=6||!s||n!=empty_footer_labels[1].n||!eq((const B*)s,empty_footer_labels[1].jp,n))return;
 ++emitted;
 U v[]={x,y,flags,r?(U)r->l:0,r?(U)r->t:0,r?(U)r->r:0,r?(U)r->b:0,!!dx,ret,main_return,shadow_return,qa_save_screen_frame};
 char data[sizeof v/sizeof v[0]*9+2];U written=0;
 for(U i=0;i<sizeof v/sizeof v[0];++i){mark32(data+i*9,v[i]);data[i*9+8]=' ';}
 data[sizeof data-2]='\r';data[sizeof data-1]='\n';
 H f=CreateFileA("re2-known-footer.log",4,3,0,4,0x80,0);
 if(f!=(H)-1){WriteFile(f,data,sizeof data,&written,0);CloseHandle(f);}
}
#endif
static I draw_empty_footer(H dc,I x,I y,U flags,const Rect*r,const char*s,U n,const I*dx,U ret){
#if defined(RE2_DESC_TRACE) && defined(RE2_NATIVE_DDRAW_PATH)
 trace_exact_read_footer(x,y,flags,r,s,n,dx,ret);
#endif
 /* Native D3D9 can bypass the texture-upload marker. Exact stock
  * footer bytes, GDI call sites and text rectangle still gate the substitution. */
#ifndef RE2_NATIVE_DDRAW_PATH
 if(!qa_save_screen_frame||!s||!r||dx||flags!=4||y!=434||
#else
 if(!s||!r||dx||flags!=4||y!=434||
#endif
    r->l!=32||r->r!=608||r->t!=434||r->b!=464||
    (ret!=main_return&&ret!=shadow_return))return 0;
 I shadow=(ret==shadow_return)?2:0;
 for(U j=0;j<sizeof empty_footer_labels/sizeof empty_footer_labels[0];++j){
  if(n!=empty_footer_labels[j].n||
#ifndef RE2_NATIVE_DDRAW_PATH
     x!=(640-(I)n*12)/2+shadow||
#endif
     !eq((const B*)s,empty_footer_labels[j].jp,n))continue;
  DisplayName dn;
  dn.n=empty_footer_labels[j].count;
  for(U k=0;k<dn.n;++k)dn.text[k]=empty_footer_labels[j].zh[k];
  H old=choose_display(dc,&dn);if(!old)return 0;
  Size z;I ok=0;
  if(extentw(dc,dn.text,(I)dn.n,&z)&&z.x==(I)dn.n*24)
   ok=draww(dc,(640-z.x)/2+shadow,y-7,flags|0x1000,r,dn.text,dn.n,0);
  selectobj(dc,old);
  if(ok){
   static U observed;
   if(ret==main_return&&!(observed&(1U<<j))){observed|=1U<<j;OutputDebugStringA(empty_footer_labels[j].mark);}
   return ok;
  }
 }
 return 0;
}

/* The native new-save animation draws progressively longer CP932 prefixes.
 * Route only the opposite actor's exact B-name prefix to the existing
 * Chinese formatter; leave the native file, GDI clip and color untouched. */
static I native_write_title;
static I reveal_clear_name(const char*s,U n,DisplayName*out){
 static const B patterns[2][2][32]={{{0x83,0x8c,0x83,0x49,0x83,0x93,0x81,0x51,0x82,0x4f,0x82,0x4f,0x81,0x51,0x83,0x56,0x83,0x69,0x83,0x8a,0x83,0x49,0x81,0x40,0x82,0x50,0x82,0x93,0x82,0x94},{0x83,0x4e,0x83,0x8c,0x83,0x41,0x81,0x51,0x82,0x4f,0x82,0x4f,0x81,0x51,0x83,0x56,0x83,0x69,0x83,0x8a,0x83,0x49,0x81,0x40,0x82,0x50,0x82,0x93,0x82,0x94}},{{0x83,0x8c,0x83,0x49,0x83,0x93,0x97,0xa0,0x81,0x51,0x82,0x4f,0x82,0x4f,0x81,0x51,0x83,0x56,0x83,0x69,0x83,0x8a,0x83,0x49,0x81,0x40,0x82,0x51,0x82,0x8e,0x82,0x84},{0x83,0x4e,0x83,0x8c,0x83,0x41,0x97,0xa0,0x81,0x51,0x82,0x4f,0x82,0x4f,0x81,0x51,0x83,0x56,0x83,0x69,0x83,0x8a,0x83,0x49,0x81,0x40,0x82,0x51,0x82,0x8e,0x82,0x84}}};
 if(!s||qa_save_ui_actor<0||qa_save_ui_actor>1||n<2||n>=32||(n&1))return 0;
 I role=qa_save_ui_actor;
 const B *p=(const B*)s;
 for(U second=0;second<2;++second){
  U size=second?32:30;if(n>=size)continue;
  B full[32];I match=1;
  for(U j=0;j<size;++j){
   full[j]=patterns[second][role][j];
   if(j>=n)continue;
   U digit=second?11:9;
   if(j==digit||j==digit+2){if(p[j]<0x4f||p[j]>0x58){match=0;break;}full[j]=p[j];}
   else if(p[j]!=full[j]){match=0;break;}
  }
  if(!match||!save_display_name((const char*)full,size,out))continue;
  U lim=n/2;if(!role&&lim>=3)--lim;
  if(out->n>lim)out->n=lim;
  return 1;
 }
 return 0;
}
/* Ordinary native filenames are rendered incrementally while writing. Use
 * the original formatter for the complete label and expose only the prefix
 * belonging to the native reveal step. No bytes in the save/path are edited. */
static U native_name_visible(U src_bytes,U prefix_words,U localized_header,U src_words,U localized_words){
 U visible=src_bytes/2;
 if(visible<3)return (visible*localized_header+2)/3;
 if(visible<=prefix_words)return localized_header+visible-3;
 U progressed=visible-prefix_words;
 U place_words=src_words-prefix_words;
 U place_zh=localized_words-(localized_header+prefix_words-3);
 return localized_header+prefix_words-3+(progressed*place_zh+place_words-1)/place_words;
}

static I reveal_normal_name(const char*s,U n,DisplayName*out){
 static const B jp[2][6]={{131,140,131,73,131,147},{131,78,131,140,131,65}};
 const B *p=(const B*)s;
 if(!p||n<2||n>66)return 0;
 U whole=n&~1UL;
 I matched=0;
 for(U role=0;role<2;++role){
  if(!eq(p,jp[role],whole<6?whole:6))continue;
  for(U form=0;form<3;++form){
   B head[16];
   for(U k=0;k<6;++k)head[k]=jp[role][k];
   U t=6;
   if(form){head[t++]=0x82;head[t++]=0x4f+form;}
   head[t++]=0x81;head[t++]=0x51;
   I good=1;
   for(U j=0;j<2;++j){
    head[t++]=0x82;
    if(t<whole&&(p[t]<0x4f||p[t]>0x58)){good=0;break;}
    head[t]=t<whole?p[t]:0x4f;++t;
   }
   if(!good)continue;
   head[t++]=0x81;head[t++]=0x51;
   if(!eq(head,p,whole<t?whole:t))continue;
   for(U k=0;k<sizeof places/sizeof places[0];++k){
    const Place *place=places+k;
    U size=t+place->n;
    if(whole>size||(whole>t&&!eq(p+t,place->jp,whole-t)))continue;
    B full[66];
    for(U j=0;j<t;++j)full[j]=head[j];
    for(U j=0;j<place->n;++j)full[t+j]=place->jp[j];
    DisplayName dn;
    if(!save_display_name((const char*)full,size,&dn))continue;
    U shown=native_name_visible(whole,t/2,role?3:2,size/2,dn.n);
    if(shown>dn.n)shown=dn.n;
    if(!matched){
     matched=1;out->n=shown;
     for(U j=0;j<shown;++j)out->text[j]=dn.text[j];
    }else{
     /* Until the CP932 prefix identifies the place, show only the translation
      * prefix shared by all valid possibilities, not a guessed location. */
     if(shown<out->n)out->n=shown;
     U same=0;while(same<out->n&&out->text[same]==dn.text[same])++same;
     out->n=same;
    }
   }
  }
 }
 return matched&&out->n;
}

static I draw_write_reveal(H dc,I x,I y,U flags,const Rect*r,const char*s,U n,const I*dx,U ret){
 if(!native_write_title||!r||dx||y!=100||flags!=4||
    r->l!=32||r->r!=608||r->t!=100||r->b!=130||(ret!=main_return&&ret!=shadow_return))return 0;
 I shadow=ret==shadow_return?2:0;
#ifdef RE2_NATIVE_DDRAW_PATH
 /* With native GDI the progressively measured stock prefix is not
  * consistently n*12 pixels (in particular when native ANSI code pages
  * differ). Keep the exact call sites, Save title, row and the authored
  * CP932-prefix match; center the replacement by its own measured width. */
 if(x<r->l||x>322)return 0;
#else
 if(x!=(640-(I)n*12)/2+shadow)return 0;
#endif
 DisplayName dn;I clear=reveal_clear_name(s,n,&dn);
 if(!clear&&!reveal_normal_name(s,n,&dn))return 0;
 H old=choose_display(dc,&dn);if(!old)return 0;
 Size z;I ok=0;
 if(extentw(dc,dn.text,(I)dn.n,&z)&&z.x==(I)dn.n*24)
  ok=draww(dc,(640-z.x)/2+shadow,y-7,flags|0x1000,r,dn.text,dn.n,0);
 selectobj(dc,old);
 #if defined(RE2_SAVE_QA)
 if(ok&&ret==main_return&&!clear){
  static U seen_normal[3];
  U bit=n/2,word=bit/32;
  if(!(seen_normal[word]&(1UL<<(bit%32)))){
   seen_normal[word]|=1UL<<(bit%32);
   char proof[]="RE2-WRITE-NORMAL-ZH 00000000 00000000";
   mark32(proof+20,n);mark32(proof+29,dn.n);OutputDebugStringA(proof);
  }
 }
#endif
 if(ok&&ret==main_return&&clear){
  static U seen_prefix[2];
  U bit=1U<<(n/2);
  if(!(seen_prefix[qa_save_ui_actor]&bit)){
   seen_prefix[qa_save_ui_actor]|=bit;
   static const char key[]="RE2-CLEAR-WRITE-ROW prefix=";
   char proof[]="RE2-CLEAR-WRITE-ROW prefix=00000000";
   mark32(proof+sizeof key-1,n);OutputDebugStringA(proof);
  }
 }
 return ok;
}
static I draw_save_navigation(H dc,I x,I y,U flags,const Rect*r,const char*s,U n,const I*dx,U ret){
 if((!qa_save_screen_frame&&!(native_write_title&&qa_clear_screen_frame))||!s||!r||dx||flags!=4||y<100||y>400||(y-100)%30||
    r->l!=32||r->r!=608||r->t!=y||r->b!=y+30||(ret!=main_return&&ret!=shadow_return))return 0;
 static const B folder[]={0x5b,0x5d}, exit_word[]={0x82,0x64,0x82,0x77,0x82,0x68,0x82,0x73};
 static const W folder_zh[]={0x5b58,0x6863,0x6587,0x4ef6,0x5939}, exit_zh[]={0x8fd4,0x56de};
 I f=n==sizeof folder&&eq((const B*)s,folder,n);
 I e=n==sizeof exit_word&&eq((const B*)s,exit_word,n);
 I shadow=(ret==shadow_return)?2:0;
 if((!f&&!e)||x!=(640-(I)n*12)/2+shadow)return 0;
 DisplayName dn;dn.n=f?5:2;
 for(U i=0;i<dn.n;++i)dn.text[i]=(f?folder_zh:exit_zh)[i];
 H old=choose_display(dc,&dn);if(!old)return 0;
 Size z;I ok=0;
 if(extentw(dc,dn.text,(I)dn.n,&z)&&z.x==(I)dn.n*24)
  ok=draww(dc,(640-z.x)/2+shadow,y-7,flags|0x1000,r,dn.text,dn.n,0);
 selectobj(dc,old);
 if(ok&&ret==main_return){static U seen;U bit=f?1:2;if(!(seen&bit)){seen|=bit;OutputDebugStringA(f?"RE2-READ navigation folder Chinese":"RE2-READ navigation return Chinese");}}
 return ok;
}
static I WIN __attribute__((noinline)) draw_hook(H dc,I x,I y,U flags,const Rect*r,const char*s,U n,const I*dx){
 U ret=(U)__builtin_return_address(0);
 watch_save_label(s,n,ret,x,y,flags,r,0);
 if(draw_empty_footer(dc,x,y,flags,r,s,n,dx,ret))return 1;
 /* Preserve native EXIT and folder marker; all verified Japanese save labels still use Chinese. */
 if(draw_write_reveal(dc,x,y,flags,r,s,n,dx,ret))return 1;
 const Label *a=label(s,n);
 if(a&&r&&!dx&&flags==4&&(ret==shadow_return||ret==main_return)&&y==a->y&&
   r->l==32&&r->r==608&&r->t==y&&r->b==y+30&&x==(640-(I)a->count*24)/2+(ret==shadow_return?2:0)){
   H old=choose(dc,a);
   if(old){
    I ok=draww(dc,x,y-7,flags|0x1000,r,a->zh,a->count,0);
    selectobj(dc,old);
    if(ok){if(a==labels||a==labels+1)native_write_title=(a==labels+1);if(a==labels)qa_save_screen_frame=1;if(a==labels||a==labels+1)qa_clear_screen_frame=1;U bit=1UL<<(a-labels);if(!(seen&bit)){seen|=bit;OutputDebugStringA(a->mark);}return ok;}
   }
 }
 DisplayName dn;
 if(r&&!dx&&flags==4&&(ret==shadow_return||ret==main_return)&&y>=100&&y<=360&&(y-100)%30==0&&
    r->l==32&&r->r==608&&r->t==y&&r->b==y+30&&save_display_name(s,n,&dn)&&
    x==(640-(I)dn.n*24)/2+(ret==shadow_return?2:0)){
  H old=choose_display(dc,&dn);
  if(old){
   I ok=draww(dc,x,y-7,flags|0x1000,r,dn.text,dn.n,0);
   selectobj(dc,old);
   static I shown;
   if(ok){if(!shown){shown=1;OutputDebugStringA("RE2-SAVE-LABEL Chinese display name only");}return ok;}
  }
 }
 return orig_draw(dc,x,y,flags,r,s,n,dx);
}
void qa_save_ui_enable(void){
 static I tried;
 if(tried++)return;
 static const B e[]={0xff,0x15,0x44,0xe0,0x51,0};
 static const B d[]={0xff,0x15,0x30,0xe0,0x51,0};
 static const U profiles[][3]={
  {0x00438c90,0x00438db7,0x00438df9},
  {0x00438ca0,0x00438dc7,0x00438e09}
 };
 Mem mem; I chosen=-1;
 for(I i=0;i<2;++i){
  I ok=1;
  for(I j=0;j<3;++j){
   U at=profiles[i][j]-6;
   if(!VirtualQuery((const void*)at,&mem,sizeof mem)||mem.base!=0x00400000||mem.state!=0x1000||
      at+6>mem.addr+mem.count||!eq((const B*)at,j?d:e,6)){ok=0;break;}
  }
  if(ok){if(chosen>=0){OutputDebugStringA("RE2-UI declined ambiguous app profile");return;}chosen=i;}
 }
 if(chosen<0||!VirtualQuery((void*)0x0051e030,&mem,sizeof mem)||mem.base!=0x00400000||mem.state!=0x1000||
    0x0051e048>mem.addr+mem.count){OutputDebugStringA("RE2-UI declined app layout");return;}
 qa_save_ui_actor=chosen;
 extent_return=profiles[chosen][0];shadow_return=profiles[chosen][1];main_return=profiles[chosen][2];
 H g=LoadLibraryA("gdi32.dll");if(!g)return;
 ExtentA *se=(ExtentA*)0x0051e044;DrawA *sd=(DrawA*)0x0051e030;
 orig_extent=(ExtentA)GetProcAddress(g,"GetTextExtentPoint32A");orig_draw=(DrawA)GetProcAddress(g,"ExtTextOutA");
 if(!orig_extent||!orig_draw||*se!=orig_extent||*sd!=orig_draw){OutputDebugStringA("RE2-UI declined target comparison");return;}
 FontW make=(FontW)GetProcAddress(g,"CreateFontW");
 extentw=(ExtentW)GetProcAddress(g,"GetTextExtentPoint32W");draww=(DrawW)GetProcAddress(g,"ExtTextOutW");
 selectobj=(Select)GetProcAddress(g,"SelectObject");indices=(Indices)GetProcAddress(g,"GetGlyphIndicesW");
 if(!make||!extentw||!draww||!selectobj||!indices)return;
 font=make(-24,0,0,0,500,0,0,0,134,0,0,0,0,face);if(!font)return;
 U old=0,unused=0;
 if(!VirtualProtect((void*)0x0051e030,24,(mem.protect&0xf0)?0x40:0x04,&old))return;
 *se=extent_hook; *sd=draw_hook;
 if(!VirtualProtect((void*)0x0051e030,24,old,&unused)){*se=orig_extent;*sd=orig_draw;OutputDebugStringA("RE2-UI protection restore failed");return;}
 OutputDebugStringA(chosen==0?"RE2-UI exact Claire private QA guard active":"RE2-UI exact Leon private QA guard active");
}
