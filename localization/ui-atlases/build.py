import argparse
import json
from hashlib import sha256
from html import escape
from pathlib import Path
import subprocess
FONT='Noto Sans CJK SC'
def pixels(c,width):
 svg=(f'<svg xmlns="http://www.w3.org/2000/svg" width="14" height="14">'
      f'<text x="7" y="12" text-anchor="middle" font-family="{FONT}" font-weight="bold" font-size="12" '
      f'fill="#fff" stroke="#fff" stroke-width="{width}" paint-order="stroke fill">{escape(c)}</text></svg>')
 png=subprocess.run(['rsvg-convert'],input=svg.encode(),stdout=subprocess.PIPE,check=True).stdout
 rgba=subprocess.run(['ffmpeg','-v','error','-f','image2pipe','-i','pipe:0','-frames:v','1','-f','rawvideo','-pix_fmt','rgba','pipe:1'],input=png,stdout=subprocess.PIPE,check=True).stdout
 assert len(rgba)==14*14*4
 return rgba[3::4]
def expand(n):return (n<<3)|(n>>2)
def atlas_bytes(chars, first):
 dst=bytearray(256*256*4)
 for slot,c in enumerate(dict.fromkeys(chars),first):
  x,y=(slot%18)*14,(slot//18)*14
  for offset,(a,b) in enumerate(zip(pixels(c,0),pixels(c,1.25))):
   col=0x677b if a>=210 else 0x5f39 if a>=130 else 0x4eb5 if a>=70 else 0x24c7 if b>=65 else 0
   if not col:continue
   pos=4*((y+offset//14)*256+(x+offset%14))
   dst[pos:pos+4]=bytes((expand((col>>10)&31),expand((col>>5)&31),expand(col&31),255))
 return bytes(dst)
def main():
 parser = argparse.ArgumentParser(description='Rebuild two v0.6.4 private Chinese UI glyph atlases.')
 parser.add_argument('--out', type=Path, help='A new directory for the two verified BGRA files. Omit to verify only.')
 args = parser.parse_args()
 font = Path(subprocess.check_output(['fc-match','-f','%{file}','Noto Sans CJK SC:weight=bold'], text=True))
 if sha256(font.read_bytes()).hexdigest() != 'faa5f3656a78b2e2d450d27fe8382c778bc2b6bb5ea29c986664a6a435056ceb':
  parser.error('Fontconfig must select the exact Noto Sans CJK SC Bold face used for v0.6.4.')
 config = json.loads(Path(__file__).with_name('zh-CN.json').read_text(encoding='utf-8'))
 artifacts = {}
 for name in ('private-feedback.bgra','private-small-key.bgra'):
  item = config[name]
  chars = ''.join(item['lines']).replace('|','').replace('？','')
  data = atlas_bytes(chars, item['first_slot'])
  digest = sha256(data).hexdigest()
  if digest != item['sha256']:
   parser.error(f'{name}: SHA-256 mismatch ({digest}); check renderer and font versions')
  print(f'{name}  {digest}')
  artifacts[name] = data
 if args.out:
  args.out.mkdir(exist_ok=False)
  for name,data in artifacts.items():
   (args.out / name).write_bytes(data)

if __name__ == '__main__':
 main()
