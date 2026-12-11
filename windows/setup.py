"""Local Windows setup for the independent Steam Simplified Chinese edition."""
import argparse
from contextlib import contextmanager
import ctypes
from ctypes import wintypes as wt
import json
import os
from pathlib import Path
import shutil
import sys
import uuid

from rebuild import DIGEST, absolute, plain, rebuild, verified

STOCK_NAME = "4249110_Launcher.exe"
BACKUP_NAME = "4249110_Launcher.re2zh-stock.exe"
STOCK_SHA = "72f14437d79367bef6ec88a9c35bc0c2d796097ac527fcda6a40a104644f758b"
GAME_NAMES = {name.casefold() for name in (STOCK_NAME, BACKUP_NAME, "LeonJ.exe", "ClaireJ.exe")}


def present(path):
    return os.path.lexists(path)


@contextmanager
def exclusive(root):
    lock = root / ".re2zh-setup.lock"
    try:
        f = lock.open("xb")
    except FileExistsError as exc:
        raise ValueError("Another setup or an interrupted setup is present. No files were replaced.") from exc
    try:
        with f:
            f.write(b"RE2ZH setup lock\n")
        yield
    finally:
        lock.unlink()


def ensure_closed():
    api = ctypes.WinDLL("kernel32", use_last_error=True)

    class Entry(ctypes.Structure):
        _fields_ = [("size", wt.DWORD), ("usage", wt.DWORD), ("pid", wt.DWORD),
                    ("heap", ctypes.c_size_t), ("module", wt.DWORD), ("threads", wt.DWORD),
                    ("parent_pid", wt.DWORD), ("priority", wt.LONG), ("flags", wt.DWORD),
                    ("name", wt.WCHAR * 260)]

    api.CreateToolhelp32Snapshot.argtypes = (wt.DWORD, wt.DWORD)
    api.CreateToolhelp32Snapshot.restype = wt.HANDLE
    api.Process32FirstW.argtypes = api.Process32NextW.argtypes = (wt.HANDLE, ctypes.POINTER(Entry))
    api.Process32FirstW.restype = api.Process32NextW.restype = wt.BOOL
    api.CloseHandle.argtypes = (wt.HANDLE,)
    h = api.CreateToolhelp32Snapshot(2, 0)
    if not h or h == ctypes.c_void_p(-1).value:
        raise ctypes.WinError(ctypes.get_last_error())
    try:
        e = Entry()
        e.size = ctypes.sizeof(e)
        ok = api.Process32FirstW(h, ctypes.byref(e))
        if not ok:
            raise ctypes.WinError(ctypes.get_last_error())
        while ok:
            if e.name.casefold() in GAME_NAMES:
                raise ValueError("Close Resident Evil 2 and its launcher before continuing.")
            ok = api.Process32NextW(h, ctypes.byref(e))
        if ctypes.get_last_error() != 18:  # ERROR_NO_MORE_FILES
            raise ctypes.WinError(ctypes.get_last_error())
    finally:
        api.CloseHandle(h)


def replace_win(current, staged, backup):
    api = ctypes.WinDLL("kernel32", use_last_error=True)
    method = api.ReplaceFileW
    method.argtypes = (wt.LPCWSTR, wt.LPCWSTR, wt.LPCWSTR, wt.DWORD, wt.LPVOID, wt.LPVOID)
    method.restype = wt.BOOL
    if not method(str(current), str(staged), str(backup), 0, None, None):
        raise ctypes.WinError(ctypes.get_last_error())


def transaction(root, shim, shim_sha, restore=False, *, replace=replace_win, closed=ensure_closed):
    if shim_sha == STOCK_SHA:
        raise ValueError("The original and replacement digests must differ.")
    live, backup = root / STOCK_NAME, root / BACKUP_NAME
    stage = root / (".re2zh-stage-" + uuid.uuid4().hex + ".exe")
    retired = root / (".re2zh-retired-" + uuid.uuid4().hex + ".exe")
    if restore:
        verified(live, shim_sha)
        src = verified(backup, STOCK_SHA)
        target, before = STOCK_SHA, shim_sha
    else:
        verified(live, STOCK_SHA)
        if present(backup):
            raise ValueError("An original launcher backup already exists. Nothing was replaced.")
        src = verified(shim, shim_sha)
        target, before = shim_sha, STOCK_SHA
    owned_stage = False
    try:
        with stage.open("xb") as out:
            owned_stage = True
            with src.open("rb") as inp:
                shutil.copyfileobj(inp, out)
            out.flush()
            os.fsync(out.fileno())
        closed()
        verified(stage, target)
        verified(live, before)
        if restore:
            verified(backup, STOCK_SHA)
            if present(retired):
                raise ValueError("Unexpected restoration collision.")
            replace(live, stage, retired)
            verified(live, STOCK_SHA)
            verified(retired, shim_sha)
            verified(backup, STOCK_SHA)
            retired.unlink()
            backup.unlink()
        else:
            if present(backup):
                raise ValueError("A launcher backup appeared during setup.")
            replace(live, stage, backup)
            verified(live, shim_sha)
            verified(backup, STOCK_SHA)
    finally:
        if owned_stage and present(stage):
            stage.unlink()


def apply(package, selected, restore=False):
    package = plain(absolute(package), True)
    root = plain(absolute(selected), True)
    pins = json.loads(plain(package / "release.json").read_text(encoding="utf-8"))
    if pins.get("format") != 1 or any(not isinstance(pins.get(k), str) or
                                     not DIGEST.fullmatch(pins[k])
                                     for k in ("native", "shim", "manifest")):
        raise ValueError("Invalid package manifest.")
    shim, native, base = (package / name for name in ("launcher.exe", "d3d9.dll", "base"))
    ensure_closed()
    with exclusive(root):
        if restore:
            transaction(root, shim, pins["shim"], restore=True)
            return "Restored the original Steam launcher. Chinese game files and saves were kept."
        verified(root / STOCK_NAME, STOCK_SHA)
        verified(shim, pins["shim"])
        verified(native, pins["native"])
        verified(base / "manifest.json", pins["manifest"])
        dest = root / "re2zh"
        if present(dest) or present(root / BACKUP_NAME):
            raise ValueError("An existing Chinese copy or launcher backup was found. Nothing was replaced.")
        print("Verifying and rebuilding the independent Chinese edition...", flush=True)
        count = rebuild(root, base, dest, native, pins["native"])
        try:
            transaction(root, shim, pins["shim"])
        except (ValueError, OSError) as exc:
            raise ValueError(f"The launcher was not verified. The separate game copy was retained. {exc}") from exc
        return f"{count} files verified. Launch Resident Evil 2 from Steam and select Simplified Chinese."


def choose_folder():
    shell = ctypes.WinDLL("shell32", use_last_error=True)
    ole = ctypes.WinDLL("ole32", use_last_error=True)
    ole.CoInitializeEx.argtypes = (ctypes.c_void_p, wt.DWORD)
    ole.CoInitializeEx.restype = ctypes.c_long
    ole.CoTaskMemFree.argtypes = (ctypes.c_void_p,)

    class BrowseInfo(ctypes.Structure):
        _fields_ = (("owner", wt.HWND), ("root", ctypes.c_void_p),
                    ("name", wt.LPWSTR), ("title", wt.LPCWSTR), ("flags", wt.UINT),
                    ("callback", ctypes.c_void_p), ("parameter", wt.LPARAM), ("image", ctypes.c_int))

    shell.SHBrowseForFolderW.argtypes = (ctypes.POINTER(BrowseInfo),)
    shell.SHBrowseForFolderW.restype = ctypes.c_void_p
    shell.SHGetPathFromIDListW.argtypes = (ctypes.c_void_p, wt.LPWSTR)
    shell.SHGetPathFromIDListW.restype = wt.BOOL
    hr = ole.CoInitializeEx(None, 2)
    if hr not in (0, 1):
        raise OSError(f"Could not initialize the folder picker: {hr:#x}")
    try:
        name = ctypes.create_unicode_buffer(260)
        info = BrowseInfo(None, None, ctypes.cast(name, wt.LPWSTR), "Select the Steam game folder containing 4249110_Launcher.exe",
                          0x01 | 0x10 | 0x40 | 0x200, None, 0, 0)
        pidl = shell.SHBrowseForFolderW(ctypes.byref(info))
        if not pidl:
            return None
        try:
            found = ctypes.create_unicode_buffer(260)
            if not shell.SHGetPathFromIDListW(pidl, found):
                raise ValueError("Select a local filesystem folder.")
            return Path(found.value)
        finally:
            ole.CoTaskMemFree(pidl)
    finally:
        ole.CoUninitialize()


def main():
    if os.name != "nt":
        raise SystemExit("Use this setup on Windows.")
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("action", choices=("install", "restore"))
    p.add_argument("--steam-game", type=Path)
    a = p.parse_args()
    try:
        stock = a.steam_game if a.steam_game is not None else choose_folder()
        if stock is not None:
            print(apply(Path(__file__).resolve().parents[1], stock, a.action == "restore"))
    except (ValueError, OSError, KeyError, TypeError) as exc:
        print(f"Setup stopped: {exc}", file=sys.stderr)
        raise SystemExit(1) from None


if __name__ == "__main__":
    main()
