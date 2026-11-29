import numpy as np
from scipy.io import wavfile
from scipy.signal import freqz
from my_levinson import my_levinson
import matplotlib.pyplot as plt

def analyze_and_plot_frame(sig, Fs, frame_num, order):
    # framing
    Horizon_ms = 30
    Horizon = int(Horizon_ms * Fs / 1000)  # mege8os para8urou se deigmata
    Shift = Horizon // 2  # 50% overlap
    Win = np.hanning(Horizon) # Hanning para8uro

    slice_start = frame_num * Shift  #arxh frame
    slice_end = slice_start + Horizon #kai telos
    if slice_end > len(sig):
        print(f"Frame {frame_num} out of bounds.")
        return

    sig_frame = sig[slice_start:slice_end]
    sigLPC = Win * sig_frame

    #LPC
    r_full = np.correlate(sigLPC, sigLPC, mode='full')
    r = r_full[len(sigLPC)-1 : len(sigLPC)-1 + (order + 1)]  #8etika  r[0..order]

    a_raw = my_levinson(r, order) #levinson-durbin

    if len(a_raw) == order:                 # predictor mono
        pred = np.asarray(a_raw, dtype=float)      # a1..ap
        A = np.concatenate(([1.0], -pred))          # A(z)
    elif len(a_raw) == order + 1:           # plhres poluwnhmo 
        A = np.asarray(a_raw, dtype=float)     # A(z)
        pred = -A[1:order+1]# predictor
    else:
        raise ValueError("my_levinson returned unexpected length.")

    G = np.sqrt(max(r[0] - np.dot(pred, r[1:order+1]), 1e-12))# gain me bash ton predictor


    nfft = 512 #fasmata
    eps = 1e-12

    fft_frame = np.fft.rfft(sigLPC, n=nfft) # RFFT
    fft_mag_db = 20 * np.log10(np.abs(fft_frame) + eps)  # FFT se dB
    freq_axis_fft = np.linspace(0, Fs/2, len(fft_mag_db))  # a3onas syxnothtas

    # LPC apokrish se dB
    w, h = freqz(G, A, worN=nfft, fs=Fs)
    lpc_mag_db = 20 * np.log10(np.abs(h) + eps)

    plt.figure(figsize=(12, 6))
    plt.plot(freq_axis_fft, fft_mag_db, 'gray', label='FFT of Speech Frame')
    plt.plot(w, lpc_mag_db, 'r', linewidth=2, label='LPC Filter Spectrum')
    plt.title(f'Frame {frame_num} (LPC Order = {order})')
    plt.xlabel('Frequency (Hz)')
    plt.ylabel('Magnitude (dB)')
    plt.legend()
    plt.grid(True, linestyle='--', alpha=0.6)
    plt.xlim(0, Fs/2)
    top = max(np.max(fft_mag_db), np.max(lpc_mag_db))
    plt.ylim(top - 60, top + 5)
    plt.show()

if __name__ == "__main__":
    Fs, sig = wavfile.read('speechsample.wav')
    if sig.ndim > 1:
        sig = sig[:, 0]
    sig = sig.astype(np.float64)
    sig /= np.max(np.abs(sig)) + 1e-12

    VOICED_FRAME = 70
    UNVOICED_FRAME = 150

    print("--- Voiced vs Unvoiced (Order = 24) ---")
    analyze_and_plot_frame(sig, Fs, VOICED_FRAME, order=24)
    analyze_and_plot_frame(sig, Fs, UNVOICED_FRAME, order=24)

    print("\n--- Effect of LPC Order on a Voiced Frame ---")
    analyze_and_plot_frame(sig, Fs, VOICED_FRAME, order=10)
    analyze_and_plot_frame(sig, Fs, VOICED_FRAME, order=40)