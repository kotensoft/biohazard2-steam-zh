"""Build the portable Windows Hanzi installer in a developer Windows environment."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import tempfile
from zipfile import ZipFile

EMBED_SHA = "52b9775fe08eb7344068fb2ea161482cd78fdccbbe921603271cd60aaaec5964"
BASE_SHA = "430420df88740cc8e50f3a38f4464ce099065c869c7bcccdcf4e68c5bd6ea81e"
NATIVE_KEY = "game/japanese/d3d9.dll"
LEON = "6ab6c2d25f3aeba4296d5857735b39c835eff664fadc515abb27668aa241c919"
CLAIRE = "b09516b97d9217971733cc02ea88e556c2dfd5b8655db93700e1cfa45be29080"
MARKER = b"RE2ZH-WINDOWS-V1\n"
BASE_NAME = re.compile(r"payload/(?:[A-Za-z0-9_-]+/)*[A-Za-z0-9_.-]+\.zst|"
                       r"payload/release-064-[12]\.bin|OFL-Noto-CJK\.txt|room-index-[01]\.json")
LEGACY = ("README.md", "adt_codec.py", "install.py", "launch.sh", "watch-playtest.py")


def digest(path):
    with path.open("rb") as f:
        return hashlib.file_digest(f, "sha256").hexdigest()


def checked(path, sha):
    if not path.is_file() or path.is_symlink() or digest(path) != sha:
        raise ValueError("Incorrect source file: " + path.name)
    return path


def write_json(path, data):
    path.write_bytes((json.dumps(data, ensure_ascii=True, indent=2, sort_keys=True) + "\n").encode("ascii"))


def build(repo, base, native, python_zip, out):
    if os.name != "nt":
        raise ValueError("Use Windows and the installed .NET Framework compiler.")
    if out.exists() or out.is_symlink():
        raise ValueError("Output already exists.")
    checked(python_zip, EMBED_SHA)
    m = json.loads(checked(base / "manifest.json", BASE_SHA).read_bytes())
    old = m["jobs"].pop(NATIVE_KEY)
    if old["kind"] != "new" or not re.fullmatch(r"payload/\d+\.dll", old["payload"]):
        raise ValueError("Unsupported baseline native library")
    for key in (old["payload"], *LEGACY):
        del m["pack"][key]
    if set(m["pack"]) != {job["payload"] for job in m["jobs"].values()} | {
        "OFL-Noto-CJK.txt", "room-index-0.json", "room-index-1.json"
    }:
        raise ValueError("Unreferenced material in portable installer")
    native_sha = digest(native)
    if native_sha == m["target"][NATIVE_KEY]:
        raise ValueError("Pass the Windows runtime, not the Proton runtime.")
    win = repo / "windows"
    csc = Path(os.environ["WINDIR"]) / "Microsoft.NET/Framework64/v4.0.30319/csc.exe"
    if not csc.is_file():
        raise ValueError("Microsoft .NET Framework C# compiler was not found")
    with tempfile.TemporaryDirectory(prefix="re2zh-release-", dir=out.parent) as temp:
        temp = Path(temp)
        stage = temp / "bundle"
        (stage / "base").mkdir(parents=True)
        for key, sha in m["pack"].items():
            if not BASE_NAME.fullmatch(key) or ".." in Path(key).parts:
                raise ValueError("Unexpected payload name")
            dest = stage / "base" / key
            dest.parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(checked(base / key, sha), dest)
        mf = stage / "base" / "manifest.json"
        write_json(mf, m)
        with ZipFile(python_zip) as archive:
            # The signed-distribution archive is already SHA-pinned. Require
            # flat entries as an extra guard on the expected Python layout.
            if any(not re.fullmatch(r"[A-Za-z0-9_.-]+", name) or name in {".", ".."}
                   for name in archive.namelist()):
                raise ValueError("Unexpected embed archive layout")
            archive.extractall(stage / "python")
        for name in ("Install.cmd", "Restore-Original.cmd", "Import-Bio2Save.ps1"):
            shutil.copyfile(win / name, stage / name)
        for name in ("setup.py", "rebuild.py"):
            shutil.copyfile(win / name, stage / "python" / name)
        shutil.copyfile(repo / "linux" / "adt_codec.py", stage / "python" / "adt_codec.py")
        shutil.copyfile(native, stage / "d3d9.dll")
        checked(stage / "d3d9.dll", native_sha)

        source = temp / "Launcher.cs"
        source.write_bytes((win / "SteamChineseLauncher.cs").read_bytes() + f"""
internal static class PayloadHashes
{{
    internal const string Leon = "{LEON}";
    internal const string Claire = "{CLAIRE}";
    internal const string Marker = "{hashlib.sha256(MARKER).hexdigest()}";
    internal const string Runtime = "{native_sha}";
}}
""".encode("ascii"))
        exe = stage / "launcher.exe"
        subprocess.run([str(csc), "/nologo", "/target:winexe", "/optimize+",
                        "/codepage:65001", "/reference:System.Windows.Forms.dll",
                        "/reference:System.Drawing.dll", "/reference:System.Core.dll",
                        "/out:" + str(exe), str(source)], check=True)
        pins = dict(format=1, native=native_sha, shim=digest(exe), manifest=digest(mf))
        write_json(stage / "release.json", pins)
        stage.rename(out)
        return pins


def main():
    p = argparse.ArgumentParser(description=__doc__)
    for key in ("base", "native", "python-zip", "output"):
        p.add_argument("--" + key, type=Path, required=True)
    a = p.parse_args()
    try:
        result = build(Path(__file__).resolve().parents[1], a.base.resolve(),
                       a.native.resolve(), a.python_zip.resolve(), a.output.resolve())
    except (ValueError, OSError, KeyError, TypeError, subprocess.CalledProcessError) as e:
        p.exit(1, f"Bundle build stopped: {e}\n")
    print(json.dumps(result))


if __name__ == "__main__":
    main()
