// Vinyl-state logger for the DJM-T1_Custom mapping, for chasing DVS faults.
// Append it to DJM-T1_Custom-scripts.js (keep a copy of the original) and
// restart Mixxx. Each deck then logs a VCDBG line in ~/.mixxx/mixxx.log whenever
// its vinyl state changes: vinyl on, mode, status, play, the rate the record
// drives (vcrate), loop, reverse, cueing and passthrough. Remove it afterwards.
// SPDX-License-Identifier: MIT
DJMT1.vcDebugLast = {};
DJMT1.vcDebugTick = function () {
    ["[Channel1]", "[Channel2]"].forEach(function (g) {
        var v = function (k) { return engine.getValue(g, k); };
        var line = "en=" + v("vinylcontrol_enabled") + " mode=" + v("vinylcontrol_mode") +
            " st=" + v("vinylcontrol_status") + " play=" + v("play") +
            " vcrate=" + v("vinylcontrol_rate").toFixed(2) + " ratio=" + v("rate_ratio").toFixed(2) +
            " scr=" + v("vinylcontrol_scratching") + " loop=" + v("loop_enabled") +
            " rev=" + v("reverse") + " cue=" + v("vinylcontrol_cueing") +
            " thru=" + v("passthrough") + " pos=" + v("playposition").toFixed(3);
        var key = line.replace(/ pos=.*/, "") + " " + (v("vinylcontrol_rate") > 0.5 ? "moving" : "still");
        if (DJMT1.vcDebugLast[g] !== key) {
            print("VCDBG " + g + " " + line);
            DJMT1.vcDebugLast[g] = key;
        }
    });
};
DJMT1.vcDebugInit = DJMT1.init;
DJMT1.init = function (id, debugging) {
    DJMT1.vcDebugInit(id, debugging);
    engine.beginTimer(100, DJMT1.vcDebugTick);
};
