import numpy as np
from scipy.io import wavfile
from part3 import lpc_excitation_mod          
from part4 import lpc_vocal_tract_mod         
import sounddevice as sd

def to_int16(x):
    x = x / (np.max(np.abs(x)) + 1e-12)
    return (x * 32767).astype(np.int16)

def main():
    in_wav = "xania_hrakleio.wav"
    Fs, sig = wavfile.read(in_wav)
    if sig.ndim > 1:
        sig = sig[:, 0]
    sig = sig.astype(np.float64)
    sig /= np.max(np.abs(sig)) + 1e-12

    # rompotikh fwnh 
    target_f0 = 110.0                         
    pitch_period = max(1, int(round(Fs / target_f0)))
    robot = lpc_excitation_mod(sig, Fs, mode="robot",
                               lpc_order=24, pitch_period=pitch_period)
    wavfile.write("xania_hrakleio_robot.wav", Fs, to_int16(robot))

    # nearh fwnh 
    younger = lpc_vocal_tract_mod(sig, Fs,
                                  modification_factor=1.2,  # to anevazoyme kata 12%
                                  lpc_order=24)
    wavfile.write("xania_hrakleio_younger.wav", Fs, to_int16(younger))

    if sd:
        sd.play(robot, Fs); sd.wait()
        sd.play(younger, Fs); sd.wait()

if __name__ == "__main__":
    main()