#!/usr/bin/env bash
# Standalone Chinese playtest. Official installation and existing preview are not used as write targets.
set -euo pipefail
d=$(cd -- "$(dirname -- "$0")" && pwd -P)
game="$d/game"; prefix="$d/compat"
steam="$HOME/.steam/root"; proton="$steam/steamapps/common/Proton - Experimental/proton"
runtime="$steam/steamapps/common/SteamLinuxRuntime_4/_v2-entry-point"
release='0.6.4'
title="生化危机 2（1998）简体中文版 $release"
mode="${1-}"
silent=0
fail() {
 printf '%s\n' "$*" >&2
 if [[ "$silent" == 0 ]]; then kdialog --title "$title" --error "$*" || :; fi
 exit 1
}
check(){
 [[ -x "$proton" && -x "$runtime" && -s "$d/locale/ja_JP.UTF-8/LC_CTYPE" ]] || return 1
 python3 -B - "$d" <<'PY'
import hashlib,json,sys
from pathlib import Path
d=Path(sys.argv[1]); cert=json.loads((d/'checksums.json').read_text())
assert len(cert)>1000
for rel,want in cert.items():
    f=d/rel
    assert f.resolve()==f and f.is_file() and f.stat().st_nlink==1,rel
    assert hashlib.sha256(f.read_bytes()).hexdigest()==want,rel
PY
}

prefix_check(){
 [[ "$(realpath -e "$prefix/pfx/dosdevices/c:")" == "$prefix/pfx/drive_c" ]] || return 1
 [[ "$(realpath -e "$prefix/pfx/drive_c/qa-saves")" == "$prefix/pfx/drive_c/qa-saves" ]] || return 1
 grep -Fq 'qa-saves' "$prefix/pfx/user.reg" || return 1

}
setup_prefix(){
 if [[ -f "$prefix/.zh-initialized" ]]; then prefix_check; return; fi
 [[ ! -e "$prefix" ]] || { printf '%s\n' '上一次初始化未完成。请先备份存档，再处理独立 compat 目录。' >&2; return 1; }
 mkdir -p "$prefix"
 local zpath
 zpath=$(python3 -B -c 'import sys; print("Z:" + sys.argv[1].replace("/",chr(92)))' "$d/init-jp.reg")
 "$runtime" --verb=waitforexitandrun -- env HOST_LC_ALL=ja_JP.UTF-8 LOCPATH="$d/locale" LANG=ja_JP.UTF-8 \
   "$proton" run reg.exe import "$zpath" > "$d/prefix-init.log" 2>&1 || return 1
 mkdir -p "$prefix/pfx/drive_c/qa-saves"
 prefix_check || return 1
 touch "$prefix/.zh-initialized"
}
case "$mode" in
 --check)
  silent=1
  exec 9>"$d/launch.lock"
  flock -sn 9 || fail '游戏运行时不能另行校验场景文件。'
  check || fail '汉化文件或独立存档目录校验失败。'
  echo 'verified: game, localization assets, Proton dependencies'
  exit 0;;

 --test) silent=1;actor="${2:?}";;
 '') actor=$(kdialog --title "$title" --menu "请选择角色。简体中文版使用独立存档，不会修改 Steam 原版。请保持 Steam 已登录。" leon '里昂 · 简体中文' claire '克莱尔 · 简体中文') || exit 0;;
 *) exit 2;;
esac
case "$actor" in leon) exe=LeonJ.exe;; claire) exe=ClaireJ.exe;; *) exit 2;; esac
exec 9>"$d/launch.lock"
flock -n 9 || fail '这套汉化已经在运行。'
check || fail '汉化文件或独立存档目录校验失败。旧试玩与原版不受影响。'
if pgrep -ix '(LeonJ|ClaireJ)\.exe' >/dev/null; then fail '请先关闭正在运行的《生化危机 2》，再开本版本。'; fi
export STEAM_COMPAT_CLIENT_INSTALL_PATH="$steam" STEAM_COMPAT_DATA_PATH="$prefix"  STEAM_COMPAT_INSTALL_PATH="$game" STEAM_COMPAT_SHADER_PATH="$prefix/shadercache"  STEAM_COMPAT_APP_ID=4249110 SteamAppId=4249110 SteamGameId=4249110 PROTON_USE_WINED3D=1  PRESSURE_VESSEL_FILESYSTEMS_RW="$d" PRESSURE_VESSEL_FILESYSTEMS_RO="$d/locale" PRESSURE_VESSEL_VARIABLE_DIR="$d/runtime-var"  WINEDEBUG='+debugstr' WINEDLLOVERRIDES='d3d9=n,b'
setup_prefix || fail '独立 Proton 环境初始化失败，请检查 prefix-init.log。'
: >"$d/engine.log"
watcher=''; pid=''
cleanup(){
 [[ -z "$watcher" ]] || kill "$watcher" 2>/dev/null || :
 [[ -z "$pid" ]] || kill "$pid" 2>/dev/null || :
}
trap cleanup EXIT
trap 'exit 143' TERM INT HUP
python3 -B "$d/watch-playtest.py" "$actor" >"$d/rooms.log" 2>&1 & watcher=$!
for i in {1..40};do grep -q '^watcher ready$' "$d/rooms.log" && break;sleep .1;done
grep -q '^watcher ready$' "$d/rooms.log" || fail '场景字库服务没有启动。'
cd "$game/japanese"
"$runtime" --verb=waitforexitandrun -- env HOST_LC_ALL=ja_JP.UTF-8 LOCPATH="$d/locale" LANG=ja_JP.UTF-8  "$proton" runinprefix explorer /desktop=RE2-Playtest,960x720 "$PWD/$exe" >>"$d/engine.log" \
  2> >(grep -av --line-buffered "RE2-ITEM-QA quad" >>"$d/engine.log") & pid=$!
while kill -0 "$pid" 2>/dev/null; do
 if ! kill -0 "$watcher" 2>/dev/null || grep -aq 'RE2-BANK fatal' "$d/engine.log";then
  kill "$pid" 2>/dev/null || :
  fail '检测到场景字库异常，游戏已停止。若要反馈，请记下当时所在的房间和操作。'
 fi
 sleep .25
done
wait "$pid"
