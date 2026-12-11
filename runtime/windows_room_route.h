/* Pure room event routing model. Windows observation is intentionally separate.
 * Paths must be made relative to the pinned Japanese game root by the observer. */
#ifndef RE2_WINDOWS_ROOM_ROUTE_H
#define RE2_WINDOWS_ROOM_ROUTE_H
#include <stdint.h>

typedef struct {
    uint16_t key;
    uint16_t sap;
} Re2RoomEntry;

typedef struct {
    uint16_t active, pending;
    uint32_t started;
    unsigned have_pending;
} Re2RoomRoute;

static unsigned room_char(unsigned c) {
    if(c=='\\') return '/';
    return c>='A'&&c<='Z'?c+('a'-'A'):c;
}

static const char *room_prefix(const char *s,const char *prefix) {
    for(;*prefix;++prefix,++s) if(room_char((unsigned char)*s)!=(unsigned char)*prefix) return 0;
    return s;
}

static int room_hex(unsigned c) {
    c=room_char(c);
    if(c>='0'&&c<='9') return (int)c-'0';
    if(c>='a'&&c<='f') return (int)c-'a'+10;
    return -1;
}

static const Re2RoomEntry *room_find(const Re2RoomEntry *entries,unsigned n,uint16_t key) {
    unsigned l=0,r=n;
    while(l<r){
        unsigned m=l+(r-l)/2;
        if(entries[m].key<key) l=m+1;
        else r=m;
    }
    return l<n&&entries[l].key==key?entries+l:0;
}

static unsigned re2_room_observe(Re2RoomRoute *route,const Re2RoomEntry *entries,unsigned n,
                                 unsigned actor,const char *relative,uint32_t now) {
    if(!route||!relative||actor>1) return 0;
    const char *p=room_prefix(relative,actor?"pl1/rdt/room":"pl0/rdt/room");
    unsigned is_rdt=p!=0;
    if(!p) p=room_prefix(relative,"common/sound/room/room");
    if(!p) return 0;
    uint16_t id=0;
    for(unsigned i=0;i<3;++i){
        int digit=room_hex((unsigned char)*p++);
        if(digit<0) return 0;
        id=(uint16_t)(id*16+(unsigned)digit);
    }
    if(is_rdt){
        if(*p++!=(char)('0'+actor)) return 0;
        const char *rest=room_prefix(p,".rdt");
        if(!rest||*rest) return 0;
        route->pending=(uint16_t)(id*16+actor);
        route->started=now;
        route->have_pending=1;
        return 1;
    }
    const char *rest=room_prefix(p,".sap");
    if(!rest||*rest||!route->have_pending||now-route->started>500) return 0;
    const Re2RoomEntry *rk=room_find(entries,n,route->pending);
    unsigned raw=(unsigned)route->pending>>4;
    unsigned stage=raw>>8;
    unsigned expected=rk?rk->sap:(stage>=10?((stage-9)<<8)|(raw&255):raw);
    if(id!=expected) return 0;
    route->active=rk?rk->key:0;
    route->have_pending=0;
    return 2;
}

static void re2_room_expire(Re2RoomRoute *route,uint32_t now) {
    if(route&&route->have_pending&&now-route->started>800){
        if(route->active!=route->pending) route->active=0;
        route->have_pending=0;
    }
}
#endif
