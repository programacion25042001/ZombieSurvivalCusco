# Zombie Survival Cusco - Fase 10: sonidos y música propios (síntesis, sin muestras externas).
# Uso: python gen_sounds_p10.py <carpeta_salida>
import math, random, struct, wave, sys, os
from array import array

OUT = sys.argv[1]
os.makedirs(OUT, exist_ok=True)
random.seed(1010)
TWO_PI = 2 * math.pi


def write(name, x, sr, peak_level=0.9):
    peak = max(1e-6, max(abs(s) for s in x))
    g = peak_level / peak
    a = array("h", (int(max(-1.0, min(1.0, s * g)) * 32767) for s in x))
    with wave.open(os.path.join(OUT, name + ".wav"), "wb") as w:
        w.setnchannels(1); w.setsampwidth(2); w.setframerate(sr)
        w.writeframes(a.tobytes())
    print(name, round(len(x) / sr, 2), "s")


def noise(n):
    r = random.random
    return [r() * 2 - 1 for _ in range(n)]


def lowpass(x, cutoff, sr):
    a = 1 - math.exp(-TWO_PI * cutoff / sr); y = 0.0; out = []
    for s in x:
        y += a * (s - y); out.append(y)
    return out


def highpass(x, cutoff, sr):
    lp = lowpass(x, cutoff, sr)
    return [a - b for a, b in zip(x, lp)]


def bandpass(x, f0, q, sr):
    # Biquad (RBJ) paso banda, ganancia de pico 0 dB.
    w0 = TWO_PI * f0 / sr; alpha = math.sin(w0) / (2 * q); c = math.cos(w0)
    b0, b2 = alpha, -alpha; a0 = 1 + alpha; a1 = -2 * c; a2 = 1 - alpha
    b0 /= a0; b2 /= a0; a1 /= a0; a2 /= a0
    x1 = x2 = y1 = y2 = 0.0; out = []
    for s in x:
        y = b0 * s + b2 * x2 - a1 * y1 - a2 * y2
        x2, x1 = x1, s; y2, y1 = y1, y; out.append(y)
    return out


def mix_into(base, add, offset, gain=1.0):
    for i, s in enumerate(add):
        j = offset + i
        if 0 <= j < len(base):
            base[j] += s * gain


def make_loop(x, fade):
    # Funde el final sobre el principio para que el bucle no tenga corte.
    n = len(x) - fade
    out = x[:n]
    for i in range(fade):
        t = i / fade
        out[i] = x[i] * t + x[n + i] * (1 - t)
    return out


def echo(x, sr, delay, fb, mixg):
    d = int(delay * sr); out = list(x)
    for i in range(d, len(out)):
        out[i] += out[i - d] * fb
    return [a * (1 - mixg) + b * mixg for a, b in zip(x, out)]


def note_freq(midi):
    return 440.0 * 2 ** ((midi - 69) / 12)


# ---------------------------------------------------------------- Ambiente (22,05 kHz)
SR_A = 22050

def wind(seconds):
    n = int(seconds * SR_A); src = noise(n)
    # ruido marrón + filtro que se abre y cierra lentamente (ráfagas)
    out = []; y = 0.0; b = 0.0
    for i, s in enumerate(src):
        t = i / SR_A
        b = b * 0.995 + s * 0.05
        gust = 0.55 + 0.45 * math.sin(TWO_PI * t / 9.0) * math.sin(TWO_PI * t / 5.3 + 1.0)
        cutoff = 180 + 520 * max(0.0, gust)
        a = 1 - math.exp(-TWO_PI * cutoff / SR_A)
        y += a * (b - y)
        out.append(y * (0.35 + 0.65 * max(0.0, gust)))
    whistle = bandpass(noise(n), 900, 12, SR_A)
    for i in range(n):
        t = i / SR_A
        out[i] += whistle[i] * 0.25 * max(0.0, math.sin(TWO_PI * t / 12.0)) ** 3
    return out

write("S_Ambiente_Viento", make_loop(wind(26), int(2 * SR_A)), SR_A, 0.7)

def rain(seconds):
    n = int(seconds * SR_A)
    hiss = highpass(lowpass(noise(n), 6000, SR_A), 800, SR_A)
    body = lowpass(noise(n), 500, SR_A)
    out = [h * 0.6 + b * 0.5 for h, b in zip(hiss, body)]
    # gotas sueltas
    for _ in range(int(seconds * 45)):
        pos = random.randrange(n - 600); f = random.uniform(1800, 4500); amp = random.uniform(0.2, 0.6)
        drop = [math.sin(TWO_PI * f * k / SR_A) * math.exp(-k / (SR_A * 0.004)) * amp for k in range(500)]
        mix_into(out, drop, pos)
    return out

write("S_Lluvia_Bucle", make_loop(rain(13), int(1 * SR_A)), SR_A, 0.6)

def thunder():
    n = int(6 * SR_A); src = noise(n)
    low = lowpass(lowpass(src, 120, SR_A), 160, SR_A)
    mid = lowpass(src, 900, SR_A)
    out = []
    for i in range(n):
        t = i / SR_A
        crack = mid[i] * math.exp(-t / 0.15) * 1.2
        roll = low[i] * (1 - math.exp(-t / 0.3)) * math.exp(-t / 1.8) * (1 + 0.6 * math.sin(TWO_PI * 1.3 * t)) * 6
        out.append(crack + roll)
    return out

write("S_Trueno", thunder(), SR_A, 0.95)

# ---------------------------------------------------------------- Música (22,05 kHz)
SR_M = 22050

def pad_voice(n, freq, detune=0.004, bright=0.25):
    # mezcla de seno y "sierra" suave con dos osciladores desafinados
    out = [0.0] * n
    for d in (-detune, detune):
        f = freq * (1 + d); ph = random.random()
        inc = f / SR_M
        for i in range(n):
            ph += inc
            if ph >= 1: ph -= 1
            saw = 2 * ph - 1
            out[i] += math.sin(TWO_PI * ph) * (1 - bright) + saw * bright
    return out

def pluck(freq, seconds, sr, decay=1.2):
    n = int(seconds * sr)
    return [(math.sin(TWO_PI * freq * i / sr) + 0.35 * math.sin(TWO_PI * 2 * freq * i / sr) + 0.12 * math.sin(TWO_PI * 3 * freq * i / sr))
            * math.exp(-i / (sr * decay)) * min(1.0, i / (sr * 0.004)) for i in range(n)]

def chord_bed(seconds, chords, chord_len, gain=0.18):
    n = int(seconds * SR_M); out = [0.0] * n
    seg = int(chord_len * SR_M)
    for ci in range(int(math.ceil(seconds / chord_len)) + 1):
        notes = chords[ci % len(chords)]
        start = ci * seg - int(1.5 * SR_M)
        length = seg + int(3 * SR_M)
        for m in notes:
            v = pad_voice(length, note_freq(m))
            for i in range(length):
                j = start + i
                if 0 <= j < n:
                    t = i / length
                    env = math.sin(math.pi * t) ** 1.5
                    out[j] += v[i] * env * gain
    return lowpass(out, 1400, SR_M)

def menu_music():
    secs = 44
    # Re menor: Dm - Bb - Gm - A (tensión), graves y oscuros
    bed = chord_bed(secs + 3, [[38, 50, 53, 57], [34, 46, 50, 53], [31, 43, 50, 55], [33, 45, 49, 52]], 11, 0.16)
    motif = [62, 65, 64, 62, 57, 58, 57, 55]
    for k, m in enumerate(motif * 2):
        t = 1.0 + k * 2.75
        if random.random() < 0.85:
            mix_into(bed, pluck(note_freq(m), 2.5, SR_M, 0.9), int(t * SR_M), 0.22)
    bed = echo(bed, SR_M, 0.42, 0.45, 0.35)
    return make_loop(bed, int(3 * SR_M))

write("S_Musica_Menu", menu_music(), SR_M, 0.8)

def explore_music():
    secs = 52
    bed = chord_bed(secs + 3, [[26, 38, 45], [26, 38, 44], [24, 36, 43], [25, 37, 44]], 13, 0.2)
    # latido grave lejano y notas sueltas disonantes
    for k in range(int(secs / 1.7)):
        t = k * 1.7
        beat = [math.sin(TWO_PI * 48 * i / SR_M) * math.exp(-i / (SR_M * 0.12)) for i in range(int(0.4 * SR_M))]
        mix_into(bed, beat, int(t * SR_M), 0.25)
        mix_into(bed, beat, int((t + 0.28) * SR_M), 0.15)
    for k in range(9):
        t = random.uniform(2, secs - 4); m = random.choice([74, 75, 69, 70, 81])
        mix_into(bed, pluck(note_freq(m), 3.5, SR_M, 1.4), int(t * SR_M), 0.08)
    bed = echo(bed, SR_M, 0.6, 0.5, 0.4)
    return make_loop(bed, int(3 * SR_M))

write("S_Musica_Exploracion", explore_music(), SR_M, 0.75)

def tension_music():
    secs = 16 + 1
    n = int(secs * SR_M); out = [0.0] * n
    # ostinato grave staccato (Re) a 132 ppm, con bajada a Mib cada 4 compases
    step = 60 / 132 / 2
    for k in range(int(secs / step)):
        m = 26 if (k // 16) % 2 == 0 else (27 if k % 8 < 4 else 26)
        f = note_freq(m)
        hit = [(math.sin(TWO_PI * f * i / SR_M) + 0.5 * math.sin(TWO_PI * 2 * f * i / SR_M)) * math.exp(-i / (SR_M * 0.08)) for i in range(int(0.2 * SR_M))]
        mix_into(out, hit, int(k * step * SR_M), 0.5 if k % 4 == 0 else 0.3)
    # trémolo agudo disonante (cuerdas sintéticas)
    for m in (74, 75):
        v = pad_voice(n, note_freq(m), 0.006, 0.6)
        for i in range(n):
            t = i / SR_M
            trem = 0.5 + 0.5 * math.sin(TWO_PI * 11 * t)
            swell = 0.4 + 0.6 * math.sin(math.pi * (t % 8) / 8)
            out[i] += v[i] * trem * swell * 0.05
    # golpes de percusión grave
    for k in range(int(secs / (step * 8))):
        boom = lowpass([s * math.exp(-i / (SR_M * 0.25)) for i, s in enumerate(noise(int(0.6 * SR_M)))], 150, SR_M)
        mix_into(out, boom, int(k * step * 8 * SR_M), 1.6)
    out = lowpass(out, 3500, SR_M)
    return make_loop(out, int(1 * SR_M))

write("S_Musica_Tension", tension_music(), SR_M, 0.8)

def sting(notes, gaps, seconds, minor=False):
    out = [0.0] * int(seconds * SR_M)
    for k, (m, g) in enumerate(zip(notes, gaps)):
        mix_into(out, pluck(note_freq(m), seconds - g, SR_M, 1.0), int(g * SR_M), 0.4)
    held = pad_voice(len(out), note_freq(notes[0] - 12))
    for i in range(len(out)):
        t = i / len(out)
        out[i] += held[i] * 0.12 * math.sin(math.pi * min(1.0, t * 1.3))
    return echo(out, SR_M, 0.3, 0.35, 0.3)

write("S_Mision_Completada", sting([62, 66, 69, 74], [0, 0.18, 0.36, 0.6], 3.5), SR_M, 0.8)
write("S_Mision_Fallida", sting([50, 49, 46, 45], [0, 0.35, 0.7, 1.05], 3.8, True), SR_M, 0.8)
write("S_Mision_Nueva", sting([57, 62, 64], [0, 0.15, 0.3], 2.2), SR_M, 0.7)

# ---------------------------------------------------------------- Zombis (22,05 kHz)
SR_Z = 22050

def voice(seconds, f_start, f_end, formants, breath=0.25, jitter=0.03, vib=5.0, attack=0.15, release=0.4, rasp=0.3):
    n = int(seconds * SR_Z); src = []; ph = 0.0; nz = noise(n)
    for i in range(n):
        t = i / seconds / SR_Z
        f = f_start + (f_end - f_start) * t
        f *= 1 + 0.02 * math.sin(TWO_PI * vib * i / SR_Z) + jitter * (random.random() - 0.5)
        ph += f / SR_Z
        if ph >= 1: ph -= 1
        pulse = (2 * ph - 1) + rasp * (1 if ph < 0.5 else -1)
        src.append(pulse + nz[i] * breath)
    out = [0.0] * n
    for f0, q, g in formants:
        bp = bandpass(src, f0, q, SR_Z)
        for i in range(n):
            out[i] += bp[i] * g
    for i in range(n):
        t = i / SR_Z
        env = min(1.0, t / attack) * min(1.0, (seconds - t) / release)
        # temblor de amplitud (respiración entrecortada)
        env *= 0.75 + 0.25 * math.sin(TWO_PI * 7.3 * t + math.sin(TWO_PI * 1.1 * t))
        out[i] *= max(0.0, env)
    return out

OH = [(450, 6, 1.0), (800, 7, 0.6), (2600, 9, 0.25)]
AH = [(700, 6, 1.0), (1150, 7, 0.7), (2700, 9, 0.3)]
UH = [(320, 5, 1.0), (700, 6, 0.4), (2400, 9, 0.15)]
write("S_Zombi_Gemido_1", voice(2.2, 92, 74, OH), SR_Z, 0.85)
write("S_Zombi_Gemido_2", voice(1.7, 105, 88, UH, breath=0.4), SR_Z, 0.85)
write("S_Zombi_Gemido_3", voice(2.6, 80, 96, AH, rasp=0.5), SR_Z, 0.85)
write("S_Zombi_Ataque", voice(0.8, 160, 120, AH, breath=0.6, jitter=0.12, attack=0.03, release=0.2, rasp=0.8), SR_Z, 0.9)
write("S_Zombi_Grito", voice(2.0, 310, 480, [(900, 5, 1.0), (1400, 6, 0.8), (3000, 8, 0.5)], breath=0.5, jitter=0.08, vib=9, attack=0.05, release=0.5, rasp=0.9), SR_Z, 0.95)
write("S_Zombi_Muerte", voice(1.4, 110, 55, UH, breath=0.5, attack=0.02, release=0.8), SR_Z, 0.85)

# ---------------------------------------------------------------- Pasos, golpes e interfaz (44,1 kHz)
SR = 44100

def step(variant):
    n = int(0.2 * SR); src = noise(n)
    lp = lowpass(src, 1100 + variant * 250, SR)
    out = []
    for i in range(n):
        t = i / SR
        s = lp[i] * (math.exp(-t / 0.018) + 0.35 * math.exp(-(t - 0.035) ** 2 / 0.00004))
        s += math.sin(TWO_PI * (75 + variant * 8) * t) * math.exp(-t / 0.025) * 0.6
        out.append(s)
    return out

for v in range(4):
    write("S_Paso_%d" % (v + 1), step(v), SR, 0.8)

def body_hit():
    n = int(0.35 * SR); lp = lowpass(noise(n), 700, SR)
    return [lp[i] * math.exp(-i / (SR * 0.05)) * 2 + math.sin(TWO_PI * 60 * i / SR) * math.exp(-i / (SR * 0.08)) for i in range(n)]

write("S_Jugador_Golpe", body_hit(), SR, 0.9)

def chime(freqs, seconds, gap):
    out = [0.0] * int(seconds * SR)
    for k, f in enumerate(freqs):
        tone = [math.sin(TWO_PI * f * i / SR) * math.exp(-i / (SR * 0.12)) * min(1.0, i / (SR * 0.002)) for i in range(int((seconds - k * gap) * SR))]
        mix_into(out, tone, int(k * gap * SR))
    return out

write("S_Recoger", chime([880, 1318], 0.4, 0.07), SR, 0.6)
write("S_UI_Mover", chime([1200], 0.07, 0), SR, 0.4)
write("S_UI_Aceptar", chime([660, 990], 0.25, 0.05), SR, 0.55)
write("S_UI_Atras", chime([700, 470], 0.22, 0.05), SR, 0.5)
print("ok")
