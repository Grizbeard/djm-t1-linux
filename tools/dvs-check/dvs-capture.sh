#!/bin/bash
# Record the DJM-T1's six USB inputs on the appliance and print each one's level
# and frequency. The card can be opened only once, so Mixxx is closed first and
# started again afterwards; the kiosk supervisor is frozen meanwhile so it does
# not start Mixxx again (or power the Pi off) by itself.
#
#   bash dvs-capture.sh [seconds]      (default 4; the recording is /tmp/cap.raw)
#
# Then `tcline /tmp/cap.raw 0` (CH1) or `1` (CH2) runs Mixxx's decoder over it.
# SPDX-License-Identifier: MIT
set -u
secs=${1:-4}
export XDG_RUNTIME_DIR=/run/user/$(id -u) WAYLAND_DISPLAY=wayland-0
sup=$(pgrep -f '^/bin/bash /home/[^/]*/.local/bin/mixxx-kiosk$'); mpid=$(pgrep -x mixxx)
trap '[ -n "$sup" ] && kill -CONT $sup 2>/dev/null' EXIT
if [ -n "$mpid" ]; then
    kill -STOP "$sup"; ~/.local/bin/mixxx-kiosk restart
    for _ in $(seq 1 40); do case $(ps -o stat= -p "$mpid" 2>/dev/null) in ''|Z*) break;; esac; sleep 0.5; done
fi
arecord -q -D hw:DJMT1Audio -c 6 -f S24_3LE -r 48000 -d "$secs" -t raw /tmp/cap.raw || exit 1
[ -n "$sup" ] && kill -CONT "$sup"
python3 - /tmp/cap.raw <<'PY'
import sys, math
b = open(sys.argv[1], "rb").read(); n = len(b) // 18
ch = [[] for _ in range(6)]
for i in range(0, n * 18, 18):
    for c in range(6):
        ch[c].append(int.from_bytes(b[i+3*c:i+3*c+3], "little", signed=True))
names = ["USB1 (CH1 L)", "USB2 (CH1 R)", "USB3 (CH2 L)", "USB4 (CH2 R)", "USB5", "USB6"]
for c in range(6):
    x = ch[c]; m = sum(x) / len(x)
    rms = math.sqrt(sum((v - m) ** 2 for v in x) / len(x)) or 1e-9
    zc = sum(1 for a, b2 in zip(x, x[1:]) if (a - m) < 0 <= (b2 - m))
    print(f"{names[c]:14s} {20 * math.log10(rms / 8388608):7.1f} dBFS  ~{zc / (len(x) / 48000):6.0f} Hz")
PY
