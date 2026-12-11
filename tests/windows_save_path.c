#include <assert.h>
#include <string.h>
#include "windows_save_path.h"
static void check(const char *p,int expected){
 int claire=-1;
 unsigned d=re2_win_game_dir(p,strlen(p),&claire);
 if(expected<0)assert(!d);
 else {assert(d&&claire==expected);assert(p[d-1]=='\\');}
}
int main(void){
 check("C:\\Games\\RE2-ZH\\japanese\\LeonJ.exe",0);
 check("d:\\Game Library\\RE2 ZH\\JAPANESE\\clairej.EXE",1);
 check("C:\\Games\\RE2-ZH\\japanese\\ClaireU.exe",-1);
 check("C:\\Games\\RE2-ZH\\fakejapanese\\LeonJ.exe",-1);
 check("C:\\Games\\RE2-ZH\\japanese\\..\\LeonJ.exe",-1);
 check("C:\\Games\\RE2-ZH\\japanese\\LeonJ.exe:other",-1);
 check("C:\\Games\\RE2-ZH\\japanese\\.\\LeonJ.exe",-1);
 check("C:\\Games\\RE2-ZH\\japanese\\LeonJ.exe ",-1);
 check("C:\\Games\\RE2-ZH\\japanese\\LeonJ.exe\\",-1);
 check("\\\\server\\share\\japanese\\LeonJ.exe",-1);
 check("C:/Games/RE2-ZH/japanese/LeonJ.exe",-1);
 check("C:\\Game\xff\\japanese\\LeonJ.exe",-1);
 char long_path[300]; memset(long_path,'x',sizeof long_path);
 long_path[sizeof long_path-1]=0;
 check(long_path,-1);
 return 0;
}
