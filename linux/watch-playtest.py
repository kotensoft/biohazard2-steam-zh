"""Isolated QA watcher. No Wine file-debug logging."""
from pathlib import Path
from collections import defaultdict
from struct import Struct
import ctypes as C, json, os, re, selectors, signal, sys, time

work=Path(__file__).resolve().parent
actor=sys.argv[1]
assert actor in ("leon","claire")
run=work
root=(run/'game/japanese').resolve(strict=True)
assert root==run/'game/japanese'
route="1" if actor=="claire" else "0"
room_index=json.loads((run/f'room-index-{route}.json').read_text())
aliases={"a050": "105", "a051": "105", "a0c0": "10c", "a0c1": "10c", "a100": "110", "a101": "110", "b000": "200", "b001": "200", "b120": "212", "b121": "212", "b160": "216", "b161": "216", "c000": "300", "c001": "300", "c030": "303", "c031": "303", "c070": "307", "c071": "307", "c090": "309", "c091": "309", "d010": "401", "d011": "401", "d030": "403", "d031": "403", "d080": "408", "d081": "408", "f010": "601", "f011": "601", "f030": "603", "f031": "603", "f070": "607", "f071": "607", "f080": "608", "f081": "608", "f160": "616", "f161": "616", "f170": "617", "f171": "617"}
assert all(re.fullmatch(r'[12346][0-9a-f]{2}'+route,room) or (room in aliases and room[-1]==route) for room in room_index)
api=C.CDLL(None,use_errno=True)
api.inotify_init1.argtypes=[C.c_int]
api.inotify_add_watch.argtypes=[C.c_int,C.c_char_p,C.c_uint32]
OPEN=0x20
BAD=0x400|0x800|0x4000|0x8000
fd=api.inotify_init1(os.O_NONBLOCK|os.O_CLOEXEC)
assert fd>=0
dirs={}
for role,folder in (('rdt',root/f'Pl{route}/Rdt'),('audio',root/'Common/Sound/room')):
 assert folder.resolve()==folder
 wd=api.inotify_add_watch(fd,os.fsencode(folder),OPEN|BAD)
 assert wd>=0
 dirs[wd]=role
select=selectors.DefaultSelector()
select.register(fd,selectors.EVENT_READ)
entry=Struct('iIII')
pattern={'rdt':re.compile(r'room([0-9a-f]{3})'+route+r'[.]rdt',re.I),'audio':re.compile(r'room([0-9a-f]{3})[.]sap',re.I)}
active='0000'
pending=None
running=True
token=root/'qa-room.bank'
alive=run/'watch-alive'
def signal_stop(*args):
 global running
 running=False
signal.signal(signal.SIGTERM,signal_stop)
signal.signal(signal.SIGINT,signal_stop)
def expected_sap(room):
 key=room+route
 # Explicitly indexed rooms must match their certified alias.
 if key in aliases:return aliases[key]
 # Numeric-banked rooms use the identical numeric resource key.
 # Non-indexed regional variants (F120 etc.) may use a numeric SAP
 # but always resolve to the fallback atlas, never a numeric-room bank.
 return (str(ord(room[0])-96)+room[1:]) if room[0] in 'abcdefg' else room
def publish(key):
 tmp=token.with_suffix('.tmp')
 tmp.write_text(key,encoding='ascii')
 tmp.replace(token)
 print(f'{time.monotonic():.3f} bank {key}',flush=True)
publish(active)
print('watcher ready',flush=True)
try:
 while running:
  alive.touch()
  for _,_ in select.select(timeout=.15):
   buf=os.read(fd,131072); off=0
   while off<len(buf):
    w,mask,_,n=entry.unpack_from(buf,off)
    name=os.fsdecode(buf[off+entry.size:off+entry.size+n].split(b'\0',1)[0])
    off+=entry.size+n
    if mask&BAD:raise RuntimeError('room watch invalidated')
    if not (mask&OPEN and w in dirs):continue
    role=dirs[w]; hit=pattern[role].fullmatch(name)
    if not hit:continue
    id=hit[1].lower(); now=time.monotonic()
    if role=='audio':print(f'{now:.3f} observed SAP {id} pending={pending}',flush=True)
    if role=='rdt':
      pending=id,now
      print(f'{now:.3f} observed RDT {id+route}',flush=True)
    elif pending and expected_sap(pending[0])==id and now-pending[1]<=.5:
      key=pending[0]+route
      pending=None
      key=key if key in room_index else '0000'
      if key!=active:active=key;publish(active)
  if pending and (time.monotonic()-pending[1]>.8):
   key=pending[0]+route
   if key==active:
    # No new bank is needed; the game may reuse cached room audio.
    print(f'{time.monotonic():.3f} retained bank {key} on same-room reopen',flush=True)
   elif key in room_index:
    raise RuntimeError(f'localized room {key} lacks corroborating open (active bank {active})')
   pending=None
finally:
 select.close(); os.close(fd)
