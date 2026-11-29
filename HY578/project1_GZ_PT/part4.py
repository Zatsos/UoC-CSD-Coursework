import numpy as np
from scipy.io import wavfile
from scipy.signal import lfilter
from my_levinson import my_levinson
import sounddevice as sd

def lpc_vocal_tract_mod(sig, Fs, modification_factor=1.0, lpc_order=24):
    Horizon = 30
    Buffer = 0
    out = np.zeros_like(sig)
    Horizon = int(Horizon * Fs / 1000)
    Shift = Horizon // 2
    Win = np.hanning(Horizon)
    Lsig = len(sig)
    slice_start = 0
    tosave_start = 0
    Nfr = int(np.floor((Lsig - Horizon) / Shift) + 1)

    for l in range(Nfr):
        slice_end = slice_start + Horizon
        tosave_end = tosave_start + Shift
        sigLPC = Win * sig[slice_start:slice_end]
        en = np.sum(sigLPC ** 2)

        # LPC opws kai sta prohgoumena
        r = np.correlate(sigLPC, sigLPC, mode='full')
        r = r[len(r)//2:]
        a = my_levinson(r, lpc_order)
        all_poles = np.roots(a) # briskoume olous tous polous tou filtroy LPC
        real_poles = all_poles[np.isclose(np.imag(all_poles), 0)].real
        complex_poles = all_poles[np.imag(all_poles) > 0.001]  # monon oi poloi me mikrh 8etikh fantastikh timh
        
        
        complex_poles = complex_poles[np.abs(complex_poles) < 1.0]#  kratame mono polous entos tou monadiaiou kuklou
           
        if len(complex_poles) > 0:    # gwnies polwn
            angles = np.angle(complex_poles)   
            sorted_indices = np.argsort(angles)
            complex_poles = complex_poles[sorted_indices]# ta3inomhsh me bash th gwnia
            num_formants_to_modify = min(3, len(complex_poles)) # Peirazoume ta prwta 3 formants
            for i in range(num_formants_to_modify):
                pole = complex_poles[i]
                angle = np.angle(pole)
                magnitude = np.abs(pole)
                new_angle = angle * modification_factor  # allagh gwnias me vash ton factor
                if 0 < new_angle < np.pi:
                    complex_poles[i] = magnitude * np.exp(1j * new_angle)

        new_poles = np.concatenate((complex_poles, np.conj(complex_poles), real_poles))# epanasygkrothsh olwn twn polwn
        new_a = np.poly(new_poles).real

        ex = lfilter(a, 1, sigLPC) # excitation
        G = np.sqrt(np.sum(a * r[:lpc_order+1]))
        s = lfilter([G], new_a, ex)
        ens = np.dot(s, s)
        g = np.sqrt(en / (ens + 1e-12))
        s *= g

        s[:Shift] += Buffer
        out[tosave_start:tosave_end] = s[:Shift]
        Buffer = s[Shift:Horizon]
        slice_start += Shift
        tosave_start += Shift

    return out

if __name__ == "__main__":
    try:
        Fs, sig = wavfile.read('speechsample.wav')
        sig = sig.astype(float) / np.max(np.abs(sig))
    except FileNotFoundError:
        print("Error: 'speechsample.wav' not found.")
        exit()

    #YOUNGER VOICE
    print("Generating younger voice...")
    younger_out = lpc_vocal_tract_mod(sig, Fs, modification_factor=1.12) # upswnoyme ta formants kata 12%
    younger_filename = "speech_younger.wav"
    wavfile.write(younger_filename, Fs, np.int16(younger_out / np.max(np.abs(younger_out)) * 32767))
    print(f"Younger voice saved to '{younger_filename}'")
    print("Playing younger voice...")
    sd.play(younger_out, Fs)
    sd.wait()

    #OLDER VOICE
    print("\nGenerating older voice...")
    older_out = lpc_vocal_tract_mod(sig, Fs, modification_factor=0.82) # xamhlwnoyme ta formants kata 18%
    older_filename = "speech_older.wav"
    wavfile.write(older_filename, Fs, np.int16(older_out / np.max(np.abs(older_out)) * 32767))
    print(f"Older voice saved to '{older_filename}'")
    print("Playing older voice...")
    sd.play(older_out, Fs)
    sd.wait()

