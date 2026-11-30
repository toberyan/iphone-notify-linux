#!/bin/bash
# 托盘点击入口：iPhone 未连接时不做任何事（插件图标此时已压暗并带斜杠）
set -u
STATUS="$HOME/.local/state/phone-notify/status.json"
UI="$HOME/.local/bin/phone-notify-ui"

connected=$(/usr/bin/python3 - <<'PY'
import json, os
p = os.path.expanduser("~/.local/state/phone-notify/status.json")
try:
    with open(p) as f:
        print("1" if json.load(f).get("connected") else "0")
except Exception:
    print("0")
PY
)

[ "$connected" = "1" ] || exit 0

if pgrep -f "bin/phone-notify-ui" >/dev/null 2>&1; then
    wmctrl -a "iPhone 通知" >/dev/null 2>&1 || true
    exit 0
fi
# 后台拉起，脚本立即返回，避免阻塞 dock 的 QProcess
(setsid "$UI" >/dev/null 2>&1 < /dev/null &)
exit 0
