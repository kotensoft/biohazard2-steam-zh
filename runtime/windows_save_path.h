/* Classic Steam JP only, for the isolated native Windows Chinese build. */
#ifndef RE2_WINDOWS_SAVE_PATH_H
#define RE2_WINDOWS_SAVE_PATH_H
#define RE2_WIN_PATH_CAP 260
#define RE2_WIN_MARKER "re2zh-windows.v1"
#define RE2_WIN_MARKER_DATA "RE2ZH-WINDOWS-V1\n"
#define RE2_WIN_SAVE_DIR "zh-saves"
static int re2_win_equal_ci(const char *a,const char *b){
 for(;;++a,++b){
  unsigned char x=*a,y=*b;
  if(x>='A'&&x<='Z')x+=32;
  if(y>='A'&&y<='Z')y+=32;
  if(x!=y)return 0;
  if(!x)return 1;
 }
}
/* The game consumes ANSI paths with MAX_PATH-sized buffers. Do not accept
 * ambiguous DOS names, non-ASCII, or alternate path spellings in this build. */
static unsigned re2_win_game_dir(const char *p,unsigned n,int *claire){
 if(n<14||n>=RE2_WIN_PATH_CAP||p[n]||
    !((p[0]>='A'&&p[0]<='Z')||(p[0]>='a'&&p[0]<='z'))||
    p[1]!=':'||p[2]!='\\')return 0;
 unsigned start=3, previous=0;
 for(unsigned i=3;i<=n;++i){
  unsigned char c=p[i];
  if(i==n||c=='\\'){
   if(i==start||p[start]==' '||p[i-1]==' '||p[i-1]=='.')return 0;
   if(i==n){
    if(!previous||start-previous!=9)return 0;
    const char jp[]="japanese";
    for(unsigned k=0;k<8;++k){
     unsigned char ch=p[previous+k];
     if(ch>='A'&&ch<='Z')ch+=32;
     if(ch!=jp[k])return 0;
    }
    if(re2_win_equal_ci(p+start,"ClaireJ.exe"))*claire=1;
    else if(re2_win_equal_ci(p+start,"LeonJ.exe"))*claire=0;
    else return 0;
    return start;
   }
   previous=start;start=i+1;
  }else if(c<0x20||c>=0x7f||c==':'||c=='/'||c=='*'||c=='?'||
           c=='"'||c=='<'||c=='>'||c=='|')return 0;
 }
 return 0;
}
#endif
