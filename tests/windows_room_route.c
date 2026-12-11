#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include "../runtime/windows_room_route.h"

static void certified_room_routes(void) {
    static const Re2RoomEntry certified[]={
#include "../runtime/windows-room-index.inc"
    };
    const unsigned n=sizeof certified/sizeof *certified;
    assert(n==210);
    for(unsigned i=0;i<n;++i){
        assert(!i||certified[i-1].key<certified[i].key);
        unsigned actor=certified[i].key&15;
        assert(actor<2);
        char rdt[40],sap[48];
        snprintf(rdt,sizeof rdt,"Pl%u/Rdt/ROOM%04x.RDT",actor,certified[i].key);
        snprintf(sap,sizeof sap,"Common/Sound/room/room%03x.sap",certified[i].sap);
        Re2RoomRoute route={0};
        assert(!re2_room_observe(&route,certified,n,actor^1,rdt,120));
        assert(re2_room_observe(&route,certified,n,actor,rdt,121)==1);
        assert(re2_room_observe(&route,certified,n,actor,sap,126)==2);
        assert(route.active==certified[i].key);
    }
    Re2RoomRoute route={0};
    assert(re2_room_observe(&route,certified,n,1,"Pl1/Rdt/roomf121.rdt",150)==1);
    assert(re2_room_observe(&route,certified,n,1,"common/sound/room/room612.sap",151)==2);
    assert(!route.active);
    assert(re2_room_observe(&route,certified,n,1,"Pl1/Rdt/roomf141.rdt",220)==1);
    assert(re2_room_observe(&route,certified,n,1,"common/sound/room/room614.sap",221)==2);
    assert(!route.active);
}

int main(void) {
    certified_room_routes();
    const Re2RoomEntry rooms[]={{0x1010,0x101},{0x1011,0x101},{0xa050,0x105}};
    Re2RoomRoute r={0};
    assert(!re2_room_observe(&r,rooms,3,0,"C:/outside/Pl0/Rdt/ROOM1010.RDT",100));
    assert(!re2_room_observe(&r,rooms,3,0,"Pl1/Rdt/ROOM1011.RDT",100));
    assert(!re2_room_observe(&r,rooms,3,0,"Pl0/Rdt/ROOM1011.RDT",100));
    assert(!re2_room_observe(&r,rooms,3,0,"Pl0/Rdt/ROOM1010.RDT.backup",100));
    assert(!re2_room_observe(&r,rooms,3,0,"Common/Sound/room/ROOM101.SAP",100));
    assert(re2_room_observe(&r,rooms,3,0,"Pl0\\Rdt\\ROOM1010.RDT",100)==1);
    assert(!re2_room_observe(&r,rooms,3,0,"Common/Sound/room/ROOM105.SAP",120));
    assert(re2_room_observe(&r,rooms,3,0,"common/sound/room/room101.sap",125)==2);
    assert(r.active==0x1010);
    assert(re2_room_observe(&r,rooms,3,0,"Pl0/Rdt/ROOM1010.RDT",200)==1);
    re2_room_expire(&r,1001);
    assert(r.active==0x1010&&!r.have_pending);
    assert(re2_room_observe(&r,rooms,3,0,"Pl0/Rdt/ROOMA050.RDT",UINT32_MAX-100)==1);
    assert(re2_room_observe(&r,rooms,3,0,"Common/Sound/room/ROOM105.SAP",20)==2);
    assert(r.active==0xa050);
    assert(re2_room_observe(&r,rooms,3,0,"Pl0/Rdt/ROOM1030.RDT",200)==1);
    assert(re2_room_observe(&r,rooms,3,0,"Common/Sound/room/ROOM103.SAP",230)==2);
    assert(!r.active);
    assert(re2_room_observe(&r,rooms,3,1,"PL1/RDT/ROOM1011.RDT",1000)==1);
    assert(!re2_room_observe(&r,rooms,3,1,"Common/Sound/room/ROOM101.SAP",1501));
    re2_room_expire(&r,1802);
    assert(!r.have_pending && !r.active);
    assert(re2_room_observe(&r,rooms,3,1,"PL1/RDT/ROOM1011.RDT",1820)==1);
    assert(re2_room_observe(&r,rooms,3,1,"Common/Sound/room/ROOM101.SAP",1850)==2);
    assert(r.active==0x1011);
    return 0;
}
