# Cuts the loops out of the recordings (see CREDITS.md): python make.py <folder with the recordings>. Needs ffmpeg and numpy.
import numpy as np, subprocess, sys, os, glob, wave
RATE = 32000; here = os.path.dirname(os.path.abspath(__file__)); raw = sys.argv[1]
def load(name):
    f = glob.glob(os.path.join(raw, name + '.*'))[0]
    return np.frombuffer(subprocess.run(['ffmpeg', '-v', 'error', '-i', f, '-ac', '1', '-ar', str(RATE), '-f', 'f32le', '-'], capture_output=True).stdout, np.float32).astype(np.float64)
def above(x, hz): # without the rumble of wind and microphone
    X = np.fft.rfft(x); f = np.fft.rfftfreq(len(x), 1 / RATE); return np.fft.irfft(X * (f / hz) ** 4 / (1 + (f / hz) ** 4), len(x))
def save(name, x):
    with wave.open(os.path.join(here, name + '.wav'), 'wb') as w: w.setnchannels(1); w.setsampwidth(2); w.setframerate(RATE); w.writeframes((np.clip(x, -1, 1) * 32767).astype('<i2').tobytes())
    print('%-10s %5.1f s %6.1f dB, highest %.2f' % (name, len(x) / RATE, 20 * np.log10(np.sqrt((x ** 2).mean())), np.abs(x).max()))
def even(x): # slow swells taken out: a loop in which one hears something come and go tells on itself
    n = RATE // 2; p = np.sqrt(np.convolve(x ** 2, np.hanning(n) / np.hanning(n).sum(), 'same') + 1e-12); return x * (p.mean() / p) ** .7
def loop(name, source, start, seconds=7., over=1., low=90): # its end goes over into its own beginning, as loud as the rest (the two have nothing to do with each other: their powers add up)
    a = int(start * RATE); n = int(seconds * RATE); o = int(over * RATE); x = even(above(load(source), low)[a:a + n + o]); t = np.linspace(0, np.pi / 2, o); y = x[:n].copy(); y[:o] = x[:o] * np.sin(t) + x[n:n + o] * np.cos(t)
    y *= 10 ** (-21 / 20) / np.sqrt((y ** 2).mean()); m = np.abs(y).max(); y = np.where(np.abs(y) > .7, np.sign(y) * (.7 + .3 * np.tanh((np.abs(y) - .7) / .3)), y) if m > .98 else y; save(name, y)
loop('trickle', 'trickle', 29.8); loop('brook', 'flowing', 6.5); loop('creek', 'creek', 411.6, 9.); loop('runs', 'swale', 22.9, 6.5); loop('falls', 'fountain2', 19.6, 9.); loop('rain', 'rain2', 6.1, 9.); loop('steam', 'steam', 9.0, 4.5, 1., 300); loop('boils', 'bubbles', 42.0, 7., 1., 40)
# single splashes: where it suddenly grows loud and dies away again
x = above(load('splash'), 60); n = 320; e = np.sqrt((x[:len(x) // n * n].reshape(-1, n) ** 2).mean(1)); got = []
for i in np.argsort(-e):
    if all(abs(i - g) > 90 for g in got) and i > 12 and i + 90 < len(e): got.append(int(i))
    if len(got) == 6: break
for k, i in enumerate(sorted(got)):
    b = i
    while b > i - 12 and e[b] > e[i] * .15: b -= 1
    s = x[b * n:(b + 85) * n].copy(); s[:64] *= np.linspace(0, 1, 64); s[-9600:] *= np.linspace(1, 0, 9600) ** 2; save('splash%d' % k, s / np.abs(s).max() * .8)
