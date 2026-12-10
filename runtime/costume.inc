/* Only the exact FB04 menu text from native room 2080, not global glyph substitution.
 * Frame title and complete label must match; original cursor and every other draw stay native. */
static FooterRun costume_pending[5];
static U costume_n,costume_title;
static void costume_flush(Obj*s){
 if(!costume_n||s!=owner)return;
 Obj*save=(Obj*)active_tex,*bound=save;
 for(U i=0;i<costume_n;++i){
  Obj*t=costume_pending[i].texture;
  if(t!=bound){if(real_bind(s,0,t)<0){failure("RE2-BANK fatal costume old bind");break;}bound=t;}
  raw_dpu(s,4,2,costume_pending[i].q,32);
 }
 if(bound!=save&&real_bind(s,0,save)<0)failure("RE2-BANK fatal costume restore");
 for(U i=0;i<costume_n;++i){Obj*t=costume_pending[i].texture;((U0)t->vt[2])(t);}
 costume_n=0;
}
static I costume_capture(Obj*s,U type,U n,const void*mem,U stride){
 if((active!=0x2080&&active!=0x2081)||desired!=active||s!=owner||!active_tex||!mem||type!=4||n!=2||stride!=32)return 0;
 const float(*p)[8]=mem;float x=999,y=999,X=-1,Y=-1,u=2,v=2,uu=-1,vv=-1;
 for(U i=0;i<6;++i){
  if(!(p[i][0]>=0&&p[i][0]<640&&p[i][1]>=369&&p[i][1]<435&&p[i][6]>=0&&p[i][6]<=1&&p[i][7]>=0&&p[i][7]<=1))return 0;
  if(p[i][0]<x)x=p[i][0];if(p[i][0]>X)X=p[i][0];if(p[i][1]<y)y=p[i][1];if(p[i][1]>Y)Y=p[i][1];
  if(p[i][6]<u)u=p[i][6];if(p[i][7]<v)v=p[i][7];if(p[i][6]>uu)uu=p[i][6];if(p[i][7]>vv)vv=p[i][7];
  if(((const U*)p[i])[4]!=0xffffffff)return 0;
 }
 if((I)X-(I)x!=28||(I)Y-(I)y!=28||((uu-u)*256<13.95f||(uu-u)*256>14.05f)||((vv-v)*256<13.95f||(vv-v)*256>14.05f))return 0;
 for(U i=0;i<6;++i)if((p[i][0]!=x&&p[i][0]!=X)||(p[i][1]!=y&&p[i][1]!=Y)||p[i][6]!=(p[i][0]==x?u:uu)||p[i][7]!=(p[i][1]==y?v:vv))return 0;
 U tile=(U)(u*256)+256*(U)(v*256);
 static const U head[]={0x62c4,0x46ee,0xc446,0x2a7e};
 if((I)y==369&&(I)x>=347&&(I)x<=431&&((I)x-347)%28==0){
  U q=((I)x-347)/28;
  if(tile==head[q])costume_title|=1U<<q;
  return 0;
 }
 if(costume_title!=15||(I)y!=401||costume_n>4)return 0;
 static const U seq[]={0x54e0,0x62ee,0x6200,0x7e62,0xeea8};
 if((I)x!=543-28*(I)costume_n||tile!=seq[costume_n])return 0;
 Obj*t=(Obj*)active_tex;Desc d;U fvf=0;
 if(((GetFVF)s->vt[90])(s,&fvf)<0||(fvf&0x00e)!=4||((U0)t->vt[10])(t)!=3||((Describe)t->vt[17])(t,0,&d)<0||d.width!=256||d.height!=256)return 0;
 FooterRun*r=&costume_pending[costume_n++];r->texture=t;((U0)t->vt[1])(t);
 for(U i=0;i<6;++i)for(U j=0;j<8;++j)((U*)r->q[i])[j]=((const U*)p[i])[j];
 if(costume_n!=5)return 1;
 if(!init_footer_atlas(s)||real_bind(s,0,footer_atlas)<0){costume_flush(s);return 1;}
 for(U i=0;i<3;++i){
  U id=sizeof footer_pretty/sizeof footer_pretty[0]-3+i;
  float ax=(id%16)*16.0f,ay=(id/16)*16.0f;
  const FooterRun*a=&costume_pending[4-i];float q[6][8];float x0=999,y0=999;
  for(U k=0;k<6;++k){if(a->q[k][0]<x0)x0=a->q[k][0];if(a->q[k][1]<y0)y0=a->q[k][1];}
  for(U k=0;k<6;++k){
   for(U j=0;j<8;++j)((U*)q[k])[j]=((const U*)a->q[k])[j];
   q[k][6]=(ax+(q[k][0]>x0?14:0))/256.0f;
   q[k][7]=(ay+(q[k][1]>y0?14:0))/256.0f;
  }
  draw_desc_masked(s,4,2,q,32,footer_mask);
 }
 if(real_bind(s,0,t)<0)failure("RE2-BANK fatal costume after translated label");
 for(U i=0;i<5;++i){Obj*a=costume_pending[i].texture;((U0)a->vt[2])(a);}
 costume_n=0;static U shown;
 if(!shown++){OutputDebugStringA(active==0x2081?"RE2-COSTUME label complete 2081":"RE2-COSTUME label complete 2080");}
 return 1;
}
