"""
Project 1 - HY578 - Speech Processing
AM : CSD4876 - CSDP1438
Onomata : Gewrgios Zacharakis (Xania oeo) - Pantelhs Tsagkarakhs (Hrakleio iouu)
"""


import numpy as np
from scipy.io import wavfile
from scipy.signal import lfilter
from my_levinson import my_levinson
import sounddevice as sd
import matplotlib.pyplot as plt

def lpc_as_toyou(sig, Fs):
    """
    INPUT:
        sig: input signal
        Fs: sampling frequency
    OUTPUT:
        out: a vector containing the output signal
    Example:
        Fs, sig = wavfile.read('speechsample.wav')
        sig = sig / np.max(np.abs(sig))  # normalize the signal
        out = lpc_as(sig, Fs)
        sounddevice.play(out, Fs)
        sounddevice.play(sig, Fs)
        sounddevice.play(np.concatenate((out, np.zeros(2000), sig[:-2000])), Fs) # create echo
    
    Yannis Stylianou (Python version by Alex Angelakis, 2025)
    CSD - CS 578
    """
    
    Horizon = 30   # mhkos para8urou 
    OrderLPC = 24   
    Buffer = 0      
    out = np.zeros_like(sig)  # arxikopoihsh eksodou

    Horizon = int(Horizon * Fs / 1000) # metatroph ms se deigmata
    Shift = int(Horizon / 2)    # megethos bhmatos
    Win = np.hanning(Horizon)   # analush frame

    Lsig = len(sig)
    slice_start = 0
    tosave_start = 0
    Nfr = int(np.floor((Lsig - Horizon) / Shift) + 1)  

    # analush ana frame
    for l in range(Nfr):
        slice_end = slice_start + Horizon
        tosave_end = tosave_start + Shift

        sigLPC = Win * sig[slice_start:slice_end]
        en = np.sum(sigLPC ** 2)  

        #LPC
        r = np.correlate(sigLPC, sigLPC, mode='full')  
        r = r[len(r)//2:]  # krata mono 8etikous paragwntes
        a = my_levinson(r, OrderLPC)   # LPC suntelestes
        G = np.sqrt(np.sum(a * r[:OrderLPC+1]))
        ex = lfilter(a, 1, sigLPC) # upologismos residual

        s = lfilter([G], a, ex)  # anaparagwgh me to filtro LPC
        ens = np.sum(s ** 2)            # energeia eksodou
        g = np.sqrt(en / (ens + 1e-12)) # kanonikopoihsh energeias
        s = s * g                 # efarmogh kanonikopoihshs
        
        s[:Shift] = s[:Shift] + Buffer            
        out[tosave_start:tosave_end] = s[:Shift]  # apo8hkeush tou 1ou frame
        Buffer = s[Shift:Horizon]       # kratame to ypoloipo gia epomeno frame

        slice_start += Shift    # metakinhsh tou frame
        tosave_start += Shift

    return out


if __name__ == "__main__":
    # paradeigma
    Fs, sig = wavfile.read('speechsample.wav')
    sig = sig / np.max(np.abs(sig))  # kanonikopoihsh tou shmatos

    out = lpc_as_toyou(sig, Fs)
    # plotting
    plt.figure()
    plt.subplot(2,1,1)
    plt.plot(sig)
    plt.title('Original Signal')
    plt.subplot(2,1,2)
    plt.plot(out)
    plt.title('LPC Synthesized Signal')
    plt.tight_layout()
    plt.show()
    
    sd.play(out, Fs)
    sd.wait()
    sd.play(sig, Fs)
    sd.wait()
    sd.play(np.concatenate((out, np.zeros(2000), sig[:-2000])), Fs) # create echo
    sd.wait()