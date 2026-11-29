import numpy as np
from scipy.io import wavfile
from scipy.signal import lfilter, butter, sosfilt
from my_levinson import my_levinson
import sounddevice as sd

def lpc_excitation_mod(sig, Fs, mode, lpc_order=24, pitch_period=50):
    Horizon = 30
    Buffer = 0
    out = np.zeros_like(sig)
    Horizon = int(Horizon * Fs / 1000)
    Shift = Horizon // 2
    Win = np.hanning(Horizon)
    Lsig = len(sig)
    slice_start = 0
    tosave_start = 0
    Nfr = int(np.floor((Lsig - Horizon) / Shift) + 1) # plh8os frames

    for l in range(Nfr):
        slice_end = slice_start + Horizon
        tosave_end = tosave_start + Shift
        sigLPC = Win * sig[slice_start:slice_end] # framing 
        en = np.sum(sigLPC ** 2) # energeia tou frame

        #LPC
        r = np.correlate(sigLPC, sigLPC, mode='full')
        r = r[len(r)//2:] #mono 8etika lags
        a = my_levinson(r, lpc_order)
        G = np.sqrt(np.sum(a * r[:lpc_order+1]))

        #Excitation
        if mode == 'whisper':
            ex = np.random.randn(Horizon)  # tuxaio white noise
            ex /= np.sqrt(np.dot(ex, ex))
        elif mode == 'robot':
            ex = np.zeros(Horizon)   # arxikopoihsh me 0
            safe_pitch_period = pitch_period if pitch_period > 0 else 1
            for i in range(0, Horizon, safe_pitch_period): 
                ex[i] = 1.0   # pros8hkh impulsion se ka8e periodo
        else:
            ex = lfilter(a, 1, sigLPC)  # upologismos residual

        s = lfilter([G], a, ex) # filtrarisma me to LPC
        ens = np.dot(s, s)
        g = np.sqrt(en / (ens + 1e-12))
        s *= g
        s[:Shift] += Buffer
        out[tosave_start:tosave_end] = s[:Shift]  # apo8hkeush 1ou misou frame
        Buffer = s[Shift:Horizon]  # kratame to upoloipo gia meta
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

    #WHISPER VOICE
    print("Generating unfiltered whisper voice (LPC Order = 30)...") 
    whisper_out = lpc_excitation_mod(sig, Fs, mode='whisper', lpc_order=30)
    
    # efarmogh high pass filtrou gia pio realistiko apotelesma
    sos = butter(4, 1000, 'hp', fs=Fs, output='sos') 
    whisper_filtered = sosfilt(sos, whisper_out)
    
    print("Applying high-pass filter to create a realistic whisper...")
    whisper_filtered_filename = "speech_whisper_final.wav"
    wavfile.write(whisper_filtered_filename, Fs, np.int16(whisper_filtered / np.max(np.abs(whisper_filtered)) * 32767))
    print(f"Final whisper saved to '{whisper_filtered_filename}'")

    print("\nPlaying final (realistic) whisper voice...")
    sd.play(whisper_filtered, Fs)
    sd.wait()

  # ROBOTIC VOICE
    print("\nGenerating robotic voice (Pitch Period = 60 samples)...")  
    robot_out = lpc_excitation_mod(sig, Fs, mode='robot', lpc_order=24, pitch_period=60)
    robot_filename = "speech_robot_final.wav"
    wavfile.write(robot_filename, Fs, np.int16(robot_out / np.max(np.abs(robot_out)) * 32767))
    print(f"Final robot voice saved to '{robot_filename}'")
    print("Playing final robotic voice...")
    sd.play(robot_out, Fs)
    sd.wait()

