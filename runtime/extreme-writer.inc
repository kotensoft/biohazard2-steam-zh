#include "extreme-writer-art.inc"

/* Extreme Battle emits these stock quads without a game message pointer.
 * Replace only complete witnessed pages; replay original quads on a partial
 * match, and never capture the choices or any input interaction. */
struct extreme_writer_quad { Obj* texture; float q[6][8]; };
static struct extreme_writer_quad ew_quads[22];
static U ew_seen, ew_order[22], ew_n, ew_page;
static Obj *ew_atlas;
static unsigned char ew_mask[256][32];
static const unsigned short ew_stock[2][22]={
 {0x548c,0x54e0,0xa81c,0x9a54,0xd20e,0xb662,0x9a54,0xa81c,0x4646,0x7eee,
  0x46e0,0x549a,0x54a8,0x54b6,0x7e46,0xa800,0x4646,0xc4c4,0x8c1c,0x622a,0x707e,0x627e},
 {0x9a54,0xb6c4,0x9aa8,0xb670,0xc4e0,0xb6c4,0x7e46,0xe0e0,0x54e0,0x707e,0x627e,0x621c,0x2a7e}
};
static I ew_atlas_init(Obj*s){
 if(ew_atlas)return 1;
 Obj*tex=0;Lock d;
 if(((MakeTexture)s->vt[23])(s,256,256,1,0,21,1,&tex,0)<0||!tex)return 0;
 if(((LockProc)tex->vt[19])(tex,0,&d,0,0)<0)goto fail;
 if(!d.bits||d.pitch<1024){((UnlockProc)tex->vt[20])(tex,0);goto fail;}
 for(U y=0;y<256;++y)for(U x=0;x<256;++x){
  unsigned char ink=(y<42&&x<140)?extreme_writer_art[y/14][y%14][x]:0;
  unsigned char *p=d.bits+y*d.pitch+x*4;
  p[0]=p[1]=p[2]=ink==2?255:31;p[3]=ink?255:0;
  if(ink)ew_mask[y][x>>3]|=1U<<(x&7);
 }
 if(((UnlockProc)tex->vt[20])(tex,0)<0)goto fail;
 ew_atlas=tex;return 1;
 fail: ((U0)tex->vt[2])(tex);return 0;
}
static void extreme_writer_flush(Obj*s,I full){
 if(!ew_n||s!=owner)return;
 Obj *old=(Obj*)active_tex;
 if(full&&ew_atlas_init(s)&&real_bind(s,0,ew_atlas)>=0){
  for(U row=ew_page?2:0;row<(ew_page?3:2);++row){
   U size=row==0?8:row==1?10:6,start=row==1?10:0;
   const float(*src)[8]=ew_quads[start].q;
   float lx=src[0][0],ly=src[0][1];
   for(U k=1;k<6;++k){if(src[k][0]<lx)lx=src[k][0];if(src[k][1]<ly)ly=src[k][1];}
   for(U j=0;j<size;++j){
    float q[6][8];
    for(U k=0;k<6;++k){
     for(U c=0;c<8;++c)((U*)q[k])[c]=((const U*)src[k])[c];
     U right=src[k][0]>lx,below=src[k][1]>ly;
     q[k][0]=(row==2?67.0f:151.0f)+28.0f*(j+right);
     q[k][1]=ly+28.0f*below;
     q[k][6]=(14.0f*(j+right))/256.0f;
     q[k][7]=(14.0f*(row+below))/256.0f;
     ((U*)q[k])[4]=row==2&&(j==2||j==3)?0xff00c80a:0xffffffff;
    }
    draw_desc_masked(s,4,2,q,32,ew_mask);
   }
  }
 }else for(U j=0;j<ew_n;++j){
  struct extreme_writer_quad *orig=&ew_quads[ew_order[j]];
  if(real_bind(s,0,orig->texture)>=0)raw_dpu(s,4,2,orig->q,32);
 }
 if(real_bind(s,0,old)<0)failure("RE2-BANK fatal restore after Extreme Battle typewriter");
 for(U j=0;j<ew_n;++j){
  Obj *tex=ew_quads[ew_order[j]].texture;
  ((U0)tex->vt[2])(tex);
 }
 ew_n=ew_seen=0;
}
static I extreme_writer_capture(Obj*s,U type,U n,const void*mem,U stride){
 if(s!=owner||!active_tex||type!=4||n!=2||stride!=32||!mem||
    (writer_current&&writer_readable(writer_current,4,0)&&*(volatile U*)writer_current))return 0;
 const float(*p)[8]=mem;
 if(!(p[0][1]>=369&&p[0][1]<430))return 0;
 float x=640,y=480,X=0,Y=0,u=1,v=1;
 for(U k=0;k<6;++k){
  if(!(p[k][0]>=0&&p[k][0]<640&&p[k][1]>=369&&p[k][1]<430&&p[k][6]>=0&&p[k][6]<=1&&p[k][7]>=0&&p[k][7]<=1))return 0;
  if(x>p[k][0])x=p[k][0];if(y>p[k][1])y=p[k][1];
  if(X<p[k][0])X=p[k][0];if(Y<p[k][1])Y=p[k][1];
  if(u>p[k][6])u=p[k][6];if(v>p[k][7])v=p[k][7];
 }
 if((U)(Y-y)!=28)return 0;
 U pos=(U)x, top=(U)y, col=((const U*)mem)[4], page=0, idx=0;
 const U tile=((U)(v*256+.04f)<<8)|(U)(u*256+.04f);
 if(col==0xffffffff&&pos>=151&&(pos-151)%28==0&&(U)(X-x)==28&&
    (top==369||top==401)&& (pos-151)/28<(top==369?10:12)){
  idx=(pos-151)/28+(top==401?10:0);
  if(tile!=ew_stock[0][idx])goto second;
 }else{
 second:
  if(top!=369||pos<67||(pos-67)%28)return 0;
  page=1;idx=(pos-67)/28;
  if(idx>=13||col!=(idx<6?0xff00c80a:0xffffffff)||
     (U)(X-x)!=(idx==2?27:28)||tile!=ew_stock[1][idx])return 0;
 }
 Obj *tex=(Obj*)active_tex;
 U fvf=0;Desc d;
 if(((GetFVF)s->vt[90])(s,&fvf)<0||(fvf&0x00e)!=4||
    ((U0)tex->vt[10])(tex)!=3||((Describe)tex->vt[17])(tex,0,&d)<0||d.width!=256||d.height!=256)return 0;
 if(ew_n&&(ew_page!=page||(ew_seen&(1U<<idx))))extreme_writer_flush(s,0);
 ew_page=page;ew_seen|=1U<<idx;ew_order[ew_n++]=idx;
 ((U0)tex->vt[1])(tex);ew_quads[idx].texture=tex;
 for(U k=0;k<6;++k)for(U c=0;c<8;++c)((U*)ew_quads[idx].q[k])[c]=((const U*)p[k])[c];
 if(ew_seen==((1U<<(page?13:22))-1))extreme_writer_flush(s,1);
 return 1;
}
