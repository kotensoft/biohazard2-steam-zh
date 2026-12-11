/* Windows DDraw can use a different dispatch table on the same D3D9 device.
 * Verify the original atlas by content outside the scene, then replace only
 * the texture for the individual fallback draw. Never edit game textures. */
#define NATIVE_ROOM_PROBE_LIMIT 16
#define NATIVE_ROOM_TABLE_LIMIT 4
typedef I(WIN *RoomEnd)(Obj*);
typedef I(WIN *RoomSurface)(Obj*,U,Obj**);
typedef I(WIN *RoomTarget)(Obj*,U,U,U,U,U,I,Obj**,P);
typedef I(WIN *RoomPlain)(Obj*,U,U,U,U,Obj**,P);
typedef I(WIN *RoomStretch)(Obj*,Obj*,const void*,Obj*,const void*,U);
typedef I(WIN *RoomCopy)(Obj*,Obj*,Obj*);
typedef I(WIN *RoomLock)(Obj*,Lock*,P,U);
typedef I(WIN *RoomUnlock)(Obj*);
typedef I(WIN *RoomTextureDraw)(Obj*,U,U,const void*,U);
static struct {
 P *vt;
 RoomEnd end;
 Reset reset;
} native_room_tables[NATIVE_ROOM_TABLE_LIMIT];
static unsigned native_room_table_count;
static struct {
 Obj *device,*queued,*source,*texture;
 Obj *seen[NATIVE_ROOM_PROBE_LIMIT]; /* equality only, never dereference */
 U seen_count;
 I key,disabled,logged;
} nr;

static void native_room_release(Obj **p){
 if(*p){Obj *o=*p;*p=0;((U0)o->vt[2])(o);}
}
static void native_room_clear(void){
 native_room_release(&nr.queued);
 native_room_release(&nr.source);
 native_room_release(&nr.texture);
 nr.device=0;nr.key=0;nr.disabled=0;nr.logged=0;nr.seen_count=0;
}
static I native_room_sync(Obj *device){
 I key=windows_room_current();
 if(device!=nr.device||key!=nr.key){
  native_room_clear();
  nr.device=device;nr.key=key;
 }
 return key;
}
static I native_room_equals(Obj *copy,I chapter){
 Lock data;
 if(((RoomLock)copy->vt[13])(copy,&data,0,16)<0)return 0;
 I same=data.bits&&data.pitch>=1024;
 for(U y=0;same&&y<256;++y)
  for(U x=0;x<1024;++x)
   if(data.bits[y*data.pitch+x]!=base[chapter][y*1024+x]){same=0;break;}
 if(((RoomUnlock)copy->vt[14])(copy)<0)return 0;
 return same;
}
static Obj *native_room_make(Obj *device,I key,I chapter){
 char path[]="glyph-banks/room0000-font0.bgra";
 const char *hex="0123456789abcdef";
 path[25]='0'+chapter;
 for(U i=0;i<4;++i)path[16+i]=hex[((U)key>>(12-4*i))&15];
 if(!exact_file(path,alternate,sizeof alternate))return 0;
 Obj *tex=0;
 if(((MakeTexture)device->vt[23])(device,256,256,1,0,21,1,&tex,0)<0||!tex)return 0;
 Lock data;
 if(((LockProc)tex->vt[19])(tex,0,&data,0,0)>=0){
  I writable=data.bits&&data.pitch>=1024;
  if(writable)for(U y=0;y<256;++y)for(U x=0;x<1024;++x)
   data.bits[y*data.pitch+x]=alternate[y*1024+x];
  if(((UnlockProc)tex->vt[20])(tex,0)>=0&&writable)return tex;
 }
 native_room_release(&tex);
 return 0;
}
static void native_room_readback(Obj *device){
 if(!nr.queued||device!=nr.device||!native_room_sync(device)||!nr.queued||nr.disabled)return;
 Obj *candidate=nr.queued,*source=0,*rt=0,*copy=0;
 nr.queued=0;
 I chapter=room_font_owner(nr.key);
 if(!valid_chapter(chapter))goto done;
 if(((RoomSurface)candidate->vt[18])(candidate,0,&source)<0||!source)goto done;
 if(((RoomTarget)device->vt[28])(device,256,256,21,0,0,0,&rt,0)<0||!rt)goto done;
 if(((RoomStretch)device->vt[34])(device,source,0,rt,0,0)<0)goto done;
 if(((RoomPlain)device->vt[36])(device,256,256,21,2,&copy,0)<0||!copy)goto done;
 if(((RoomCopy)device->vt[32])(device,rt,copy)<0||!native_room_equals(copy,chapter))goto done;
 if(windows_room_current()!=nr.key)goto done;
 nr.texture=native_room_make(device,nr.key,chapter);
 if(nr.texture){nr.source=candidate;candidate=0;}
 else nr.disabled=1;
 done:
 native_room_release(&copy);
 native_room_release(&rt);
 native_room_release(&source);
 native_room_release(&candidate);
}
static I WIN native_room_end(Obj *device){
 P *vt=device->vt;
 for(U i=0;i<native_room_table_count;++i)if(native_room_tables[i].vt==vt){
  I rc=native_room_tables[i].end(device);
  if(rc>=0&&device==owner)native_room_readback(device);
  return rc;
 }
 return (I)0x8876086cU;
}
static I WIN native_room_reset(Obj *device,P params){
 P *vt=device->vt;
 for(U i=0;i<native_room_table_count;++i)if(native_room_tables[i].vt==vt){
  if(device==nr.device)native_room_clear();
  return native_room_tables[i].reset(device,params);
 }
 return (I)0x8876086cU;
}
static I native_room_enable(Obj *device){
 P *vt=device->vt;
 if(vt[42]==(P)native_room_end)return 1;
 if(!vt[42]||!vt[16]||native_room_table_count>=NATIVE_ROOM_TABLE_LIMIT)return 0;
 for(U i=0;i<native_room_table_count;++i)if(native_room_tables[i].vt==vt)return 0;
 U i=native_room_table_count++;
 native_room_tables[i].vt=vt;
 native_room_tables[i].end=(RoomEnd)vt[42];
 native_room_tables[i].reset=(Reset)vt[16];
 const SlotHook h[]={{42,(P)native_room_end},{16,(P)native_room_reset}};
 if(set_hooks(vt,h,2))return 1;
 --native_room_table_count;
 return 0;
}
static void native_room_observe_texture(Obj *device,Obj *texture){
 if(device!=owner||!ready||!native_room_sync(device)||nr.texture||nr.queued||nr.disabled||
    nr.seen_count>=NATIVE_ROOM_PROBE_LIMIT||!texture||!native_room_enable(device))return;
 for(U i=0;i<nr.seen_count;++i)if(nr.seen[i]==texture)return;
 Desc d;
 if(((U0)texture->vt[10])(texture)!=3||((Describe)texture->vt[17])(texture,0,&d)<0||
    d.width!=256||d.height!=256||d.format!=21||d.pool!=0||texture==companion)return;
 nr.seen[nr.seen_count++]=texture;
 ((U0)texture->vt[1])(texture);
 nr.queued=texture;
}
static I native_room_draw(Obj *device,Obj *texture,RoomTextureDraw draw,
                        U type,U n,const void *mem,U stride,I *out){
 if(device!=nr.device||!nr.texture||texture!=nr.source||texture==companion||
    type!=4||n!=2||stride!=32||!mem||nr.key!=windows_room_current())return 0;
 if(real_bind(device,0,nr.texture)<0)return 0;
 *out=draw(device,type,n,mem,stride);
 if(real_bind(device,0,texture)<0){
  native_room_release(&nr.texture);
  native_room_release(&nr.source);
  nr.disabled=1;
 }else if(!nr.logged){
  nr.logged=1;
  OutputDebugStringA("RE2-BANK Windows native room bank drawn");
 }
 return 1;
}
