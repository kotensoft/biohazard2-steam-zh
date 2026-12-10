#!/usr/bin/env python3
"""Rebuild RE2 0.6.4 in a new directory from an existing Steam JP installation."""
import argparse, hashlib, json, os, re, shutil, struct, subprocess, tempfile
from pathlib import Path
from adt_codec import decode

HERE=Path(__file__).resolve().parent
def sha(p):
    with p.open('rb') as f: return hashlib.file_digest(f, 'sha256').hexdigest()
def check(p, h):
    if not p.is_file() or p.resolve()!=p or sha(p)!=h:
        raise ValueError('文件缺失或版本不匹配：'+str(p))
def bank(p):
    raw=decode(p.read_bytes())
    values=raw[20:20+256*256*2]
    if len(values)!=256*256*2: raise ValueError('unexpected font layout')
    lut=[bytes(((b<<3)|(b>>2),(g<<2)|(g>>4),(r<<3)|(r>>2),255))
         for v in range(65536) for b,g,r in [((v>>10)&31,((v>>5)&31)*2,v&31)]]
    return b''.join(lut[v] for v, in struct.iter_unpack('<H',values))
def checked_path(root,key):
    if not key or not re.fullmatch(r'[a-zA-Z0-9_./ -]+',key) or any(x in ('','.','..') for x in key.split('/')):
        raise ValueError('invalid manifest path')
    return root/key
def run():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--game',required=True,type=Path,help='Steam 本体目录，内有 japanese 子目录')
    ap.add_argument('--dest',type=Path,default=Path.home()/'.local/share/RE2-zh-0.6.4')
    ap.add_argument('--check-only',action='store_true')
    a=ap.parse_args()
    src=a.game.resolve(strict=True)
    out=a.dest.expanduser().absolute()
    if out.exists() or out.is_symlink() or out.resolve()!=out or src in out.parents or out in src.parents:
        raise ValueError('目标必须是全新的独立目录，不能在 Steam 原版内或覆盖已有目录')
    manifest=json.loads((HERE/'manifest.json').read_text())
    for key,h in manifest['stock'].items(): check(checked_path(src,key),h)
    for key,h in manifest['pack'].items(): check(checked_path(HERE,key),h)
    print('原版和补丁校验通过。',flush=True)
    if a.check_only:return
    for c in ('zstd','localedef'):
        if shutil.which(c) is None: raise ValueError('缺少依赖：'+c)
    out.parent.mkdir(parents=True,exist_ok=True)
    # Reserve destination atomically: the installer never replaces an existing path.
    out.mkdir(mode=0o700)
    try:
        with tempfile.TemporaryDirectory(prefix='.install-',dir=out) as t:
            stage=Path(t); cache={}
            for key,h in manifest['target'].items():
                dest=checked_path(stage,key); dest.parent.mkdir(parents=True,exist_ok=True)
                job=manifest['jobs'].get(key)
                if job is None:
                    shutil.copyfile(checked_path(src,key.removeprefix('game/')),dest)
                else:
                    blob=checked_path(HERE,job['payload'])
                    if job['kind']=='delta':
                        ref=checked_path(src,job['source'])
                    elif job['kind']=='atlas':
                        name=job['source']
                        if name not in cache:
                            ref=stage/('base-'+str(len(cache)))
                            ref.write_bytes(bank(checked_path(src,name)))
                            cache[name]=ref
                        ref=cache[name]
                    elif job['kind']=='new':
                        ref=None
                    else: raise ValueError('invalid patch kind')
                    if ref is not None:
                        with dest.open('wb') as f:
                            subprocess.run(['zstd','-dqc','--patch-from='+str(ref),'--',str(blob)],stdout=f,check=True)
                    else: shutil.copyfile(blob,dest)
                check(dest,h)
            for f in cache.values(): f.unlink()
            loc=stage/'locale/ja_JP.UTF-8'
            loc.parent.mkdir()
            subprocess.run(['localedef','--no-archive','-i','ja_JP','-f','UTF-8',str(loc)],check=True)
            reg=(src/'bh2_japanese.reg').read_text(encoding='utf-16')
            reg,n=re.subn(r'^"Save Path"=.*$',lambda _:r'"Save Path"="C:\\qa-saves\\"',reg,flags=re.M)
            if n!=1 or '[HKEY_CURRENT_USER\\SOFTWARE\\CAPCOM\\STEAM_BIO2]' not in reg:
                raise ValueError('原版注册表模板不匹配')
            (stage/'init-jp.reg').write_text(reg,encoding='utf-16')
            for f in ('launch.sh','watch-playtest.py','room-index-0.json','room-index-1.json'):
                shutil.copyfile(HERE/f,stage/f)
            (stage/'launch.sh').chmod(0o755)
            full=manifest['target']|{f:manifest['pack'][f] for f in ('launch.sh','watch-playtest.py','room-index-0.json','room-index-1.json')}
            full['init-jp.reg']=sha(stage/'init-jp.reg')
            (stage/'checksums.json').write_text(json.dumps(full,indent=1))
            for f in stage.iterdir(): f.rename(out/f.name)
    except BaseException:
        # Keep any own outputs for inspection; never recursively erase user directories.
        if not any(out.iterdir()): out.rmdir()
        raise
    print('已安装：'+str(out/'launch.sh'))
if __name__=='__main__':
    try:run()
    except (ValueError,OSError,subprocess.CalledProcessError) as e: raise SystemExit(str(e))
