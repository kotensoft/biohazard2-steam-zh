"""Rebuild and verify every translated external asset from source and a Steam copy."""
import argparse
from concurrent.futures import ThreadPoolExecutor
import hashlib
import json
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tempfile

ROOT=Path(__file__).resolve().parents[1]
VERIFY_SHA="430420df88740cc8e50f3a38f4464ce099065c869c7bcccdcf4e68c5bd6ea81e"
RUNTIME="game/japanese/d3d9.dll"


def sha(path):
    with path.open("rb") as f:
        return hashlib.file_digest(f,"sha256").hexdigest()


def verify(manifest,files):
    requested=set(manifest["jobs"])-{RUNTIME}
    observed={"game/"+name for name in files}
    if requested!=observed:
        raise ValueError(f"Uncovered translated files: {sorted(requested-observed)}; extra files: {sorted(observed-requested)}")
    wrong=[name for name,p in files.items() if sha(p)!=manifest["target"]["game/"+name]]
    if wrong:
        raise ValueError(f"Output differs from the released fingerprint: {wrong}")


def build(stock,manifest,out,max_jobs=3):
    stock,manifest,out=(x.resolve() for x in (stock,manifest,out))
    if out.exists() or out.is_relative_to(stock) or stock.is_relative_to(out):
        raise ValueError("Use a new independent output directory outside the game")
    if sha(manifest)!=VERIFY_SHA:
        raise ValueError("Use the official 0.6.4 manifest for verification")
    m=json.loads(manifest.read_text())
    raw=ROOT/"localization/rooms"
    with tempfile.TemporaryDirectory(prefix="re2-static-",dir=out.parent) as d:
        work=Path(d)
        arguments = {
            "rooms":["rebuild_caption_sections.py","build",stock,raw/"recovered-fixed-captions.json",work/"rooms"],
            "room_atlases":["build_room_glyph_atlases.py","build",stock,raw/"room-glyph-atlases.json",work/"room_atlases"],
            "documents":["build_document_pages.py",stock,manifest,work/"documents"],
            "cinematics":["build_cinematic_subtitles.py",stock,manifest,work/"cinematics"],
            "common":["build_common_screens.py",stock,manifest,work/"common"],
            "native":["build_runtime_glyphs.py",stock,manifest,work/"native"],
            "menu":["build_pregame_menu.py",stock,work/"menu"],
            "extra":["build_pregame_extra.py",stock,work/"extra"],
            "gallery":["build_gallery_panels.py",stock,work/"gallery"],
        }
        def run(key):
            name,*args=arguments[key]
            q=subprocess.run([sys.executable,str(ROOT/"tools"/name),*map(str,args)],capture_output=True,text=True)
            if q.returncode:
                raise ValueError(key+": "+q.stderr.strip())
            return (key,q.stdout.strip())
        with ThreadPoolExecutor(max_workers=max_jobs) as pool:
            for key,result in pool.map(run,arguments):
                print(key+": "+result,flush=True)
        assets={}
        for tag in sorted(arguments):
            base=work/tag
            for f in sorted((base/"japanese").rglob("*")):
                if f.is_symlink():
                    raise ValueError("Unexpected symlink in generated assets")
                if not f.is_file():
                    continue
                rel=f.relative_to(base).as_posix()
                if rel in assets or not re.fullmatch(r"japanese/(?:[A-Za-z0-9_-]+/)*[A-Za-z0-9_.-]+",rel):
                    raise ValueError("Unsafe or duplicate generated asset: "+rel)
                assets[rel]=f
        verify(m,assets)
        # No original Japanese files, game executable, generated previews or
        # original game content get copied by this tool.
        stage=work/"verified"
        stage.mkdir()
        for rel,src in assets.items():
            dst=stage/rel
            dst.parent.mkdir(parents=True,exist_ok=True)
            shutil.copyfile(src,dst)
        record={rel:sha(path) for rel,path in sorted(assets.items())}
        (stage/"rebuild-sha256.json").write_text(json.dumps(record,indent=2)+"\n")
        stage.rename(out)
    return len(record)


def main():
    p=argparse.ArgumentParser(description=__doc__)
    for name in ("stock","manifest","output"):
        p.add_argument(name,type=Path)
    p.add_argument("--jobs",type=int,default=3,choices=(1,2,3,4))
    a=p.parse_args()
    print(build(a.stock,a.manifest,a.output,a.jobs),"verified byte-identical release assets")

if __name__=="__main__":
    main()
