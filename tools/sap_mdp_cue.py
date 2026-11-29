#!/usr/bin/env python3
"""sap_mdp_cue.py <Session 1 folder> <out folder> [name] - Sapphire CD32X docs/113: the MD+ music for the SD card.

Writes <name>.cue (default Sapphire_EDCD: the same name as the .32X - the EverDrive's OS turns MD+ on for a game with a
.cue of its name beside it) and one <name>.bin from the owner's rip (Track 01.wav, Track 03-16.wav: 44.1 kHz 16-bit
stereo). The track numbers are the music disc's (tools/saeng_disc.sh MUSIC=): a stand-in data track 1 (4 s of zeros -
the game's data is in the cart), the PC Engine's track 1 as track 2, tracks 3-16 as themselves - eng.c sends these
numbers. Each track whole sectors, at least 4 s; no pregaps. Run where the audio is (the owner's PC); the output is
built from the game: never in a repository.
"""
import wave, os, sys
src, out = sys.argv[1], sys.argv[2]; name = sys.argv[3] if len(sys.argv) > 3 else 'Sapphire_EDCD'
SEC = 2352
cue = ['FILE "%s.bin" BINARY' % name, '  TRACK 01 MODE1/2352', '    INDEX 01 00:00:00']
def msf(s): return '%02d:%02d:%02d' % (s // 4500, s // 75 % 60, s % 75)
with open(os.path.join(out, name + '.bin'), 'wb') as f:
    f.write(bytes(SEC * 300)); pos = 300
    for t in [2] + list(range(3, 17)):
        w = wave.open(os.path.join(src, 'Track %02d.wav' % (1 if t == 2 else t)))
        assert (w.getnchannels(), w.getsampwidth(), w.getframerate()) == (2, 2, 44100)
        d = w.readframes(w.getnframes())
        n = max(300, (len(d) + SEC - 1) // SEC)
        cue += ['  TRACK %02d AUDIO' % t, '    INDEX 01 ' + msf(pos)]
        f.write(d); f.write(bytes(n * SEC - len(d))); pos += n
open(os.path.join(out, name + '.cue'), 'w', newline='\r\n').write('\n'.join(cue) + '\n')
print('sectors', pos, 'bytes', pos * SEC)
