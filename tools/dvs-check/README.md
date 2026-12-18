# dvs-check: is the timecode getting through?

Two tools for when vinyl control misbehaves on the appliance. They answer the
first question in any DVS fault: is the mixer sending the timecode, and can
Mixxx's decoder read it? Background in [docs/dvs-timecode.md](../../docs/dvs-timecode.md).

## dvs-capture.sh

Run on the Pi, with the records playing:

```sh
bash dvs-capture.sh 10
```

It closes Mixxx, records the six USB inputs for 10 seconds into `/tmp/cap.raw`,
starts Mixxx again, and prints each input's level and frequency. Serato CV02
timecode shows as about -20 dBFS at ~1000 Hz on both inputs of a pair. A pair
near -110 dBFS is silence: the mixer is not sending that turntable (see register
`0x8002` in [docs/protocol.md](../../docs/protocol.md)).

## tcline

Mixxx's own xwax decoder, run over that recording, reporting every half second:

```sh
./tcline /tmp/cap.raw 0 serato_2a     # CH1 (USB 1/2), Serato CV02 side A
./tcline /tmp/cap.raw 1 serato_2b     # CH2 (USB 3/4), side B
```

```
  1.0s   -19.3 dB  pitch +1.000  pos  180655  valid 50/50
```

`pitch` is the speed the decoder hears (1.000 = 33⅓ at 0%), `pos` the place on
the record in milliseconds, `valid` how many of the half-second's blocks gave a
position. A steady pitch with no position usually means the wrong timecode
type: try the other side.

It is built from Mixxx's copy of xwax (`lib/xwax/` in a Mixxx checkout), as a
static aarch64 binary on a PC (Debian or WSL with `gcc-aarch64-linux-gnu`):

```sh
X=/path/to/mixxx/lib/xwax
aarch64-linux-gnu-gcc -O2 -static -w -I"$X" -o tcline tcline.c \
    "$X"/{timecoder,timecoder_mk2,lut,lut_mk2,filters,fmatrix,pitch_kalman,ringbuffer}.c -lm
scp tcline griz@djm-t1.local:
```

The decoder builds its lookup table in `/tmp` the first time (a few seconds).

## vcdebug.js

Appended to `~/.mixxx/controllers/DJM-T1_Custom-scripts.js` on the Pi (keep the
original), it logs each deck's vinyl state as `VCDBG` lines in
`~/.mixxx/mixxx.log` whenever it changes. Mixxx writes that log in bursts, so
read it after Mixxx has quit or restarted.

`tcline.c` is GPL v3, because it links xwax; the rest of this repository is MIT.
