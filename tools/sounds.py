"""Downmix the four original, generated effects and export mono PCM for WinMM.
These assets are already built, so the Sound originals are not required to compile.
"""
from pathlib import Path
import wave
import numpy as np
base = Path(__file__).resolve().parent.parent
for name, start, end, peak, fade in [
        ('call', .04, 1.08, .345, .06), ('purr', .0, 2.60, .43, .28),
        ('bark', .023, .40, .305, .085), ('squeak', .0, .55, .32, .09)]:
    with wave.open(str(base / 'build' / 'sound' / f'{name}.wav'), 'rb') as w:
        assert (w.getsampwidth(), w.getnchannels(), w.getframerate()) == (2,2,48000)
        a = np.frombuffer(w.readframes(w.getnframes()),'<i2').reshape(-1,2).mean(1)
    f = np.arange(-40,41) * .455
    h = np.sinc(f) * np.blackman(len(f))
    a = np.convolve(a-a.mean(), h / h.sum(),'same')[int(48000*start):int(48000*end):2]
    u = np.arange(len(a)) / 24000
    a *= np.sin(np.clip(u/.008,0,1)*np.pi*.5)**2 * np.sin(np.clip(u[::-1]/fade,0,1)*np.pi*.5)**2
    x = np.round(a*(32767*peak/np.abs(a).max())).astype('<i2')
    with wave.open(str(base/'assets'/f'{name}.wav'),'wb') as out:
        out.setparams((1,2,24000,0,'NONE','not compressed'))
        out.writeframes(x.tobytes())
    print(name, len(x)/24000, int(np.abs(x).max()))
