# pip install soundfile sounddevice numpy
import numpy as np
import soundfile as sf
from scipy.signal import stft, istft, get_window

try:
    import sounddevice as sd   # optional (for playback)
    HAVE_SD = True
except Exception:
    HAVE_SD = False

def rms_energy(x):
    """Total signal energy (sum of squares) across all channels."""
    return np.sum(x.astype(np.float64)**2)

def add_noise_at_snr(signal, snr_db, rng=None):
    """
    Add zero-mean unit-variance Gaussian noise scaled to achieve the desired (global) SNR in dB.
    SNR = 10*log10(E_signal / E_noise).
    """
    if rng is None:
        rng = np.random.default_rng()
    noise = rng.standard_normal(size=signal.shape)

    Es = rms_energy(signal)
    En = rms_energy(noise)

    # Scale factor for noise amplitude to hit target SNR:
    a = np.sqrt(Es / En) * 10 ** (-snr_db / 20.0)

    noisy = signal + a * noise
    return noisy

def normalize_for_wav(x, margin=1.1):
    """Normalize to keep headroom before saving to 16-bit PCM."""
    peak = np.max(np.abs(x))
    if peak == 0:
        return x
    return x / (margin * peak)

# --- Parameters ---
in_wav  = "furelise-1000z.wav"
out_wav = "furelise-1000z-noise.wav"
SNR_DB  = 10  # target global SNR in dB

# --- Read (soundfile returns float in [-1, 1] when possible) ---
s, fs = sf.read(in_wav, always_2d=False)  # shape: (N,) or (N, C)

# --- (Optional) Listen to the clean audio ---
if HAVE_SD:
    print("Playing clean audio...")
    sd.play(s, fs)
    sd.wait()

# --- Add white Gaussian noise at target SNR ---
sn = add_noise_at_snr(s, SNR_DB)
#
# --- (Optional) Listen to the noisy audio ---
if HAVE_SD:
    print("Playing noisy audio...")
    sd.play(sn, fs)
    sd.wait() 

# --- Normalize and save as 16-bit PCM ---
sn_norm = normalize_for_wav(sn, margin=1.1)
sf.write(out_wav, sn_norm, fs, subtype="PCM_16")

print(f"Saved noisy file to: {out_wav}")

# --- Next steps :
# 1) Spectral subtraction
# 2) Wiener filtering
# You can process `sn_norm` with those methods and save additional outputs.

def spectral_subtraction(noisy, fs, noise_samples=1000, n_fft=1024, hop=512, alpha=40, beta=0.001):
    """Standard Spectral Subtraction logic."""
    window = get_window("hann", n_fft)
    f, t, Zxx = stft(noisy, fs=fs, window=window, nperseg=n_fft, noverlap=n_fft - hop)
    magnitude = np.abs(Zxx)
    phase = np.angle(Zxx)

    # Estimate noise from the silence at the beginning
    frame_starts = (t * fs).astype(int)
    noise_frames = np.where(frame_starts < noise_samples)[0]
    noise_power = np.mean(magnitude[:, noise_frames] ** 2, axis=1, keepdims=True)

    # Subtraction with over-subtraction (alpha) and floor (beta)
    clean_power = np.maximum(magnitude ** 2 - alpha * noise_power, beta * noise_power)
    Zxx_clean = np.sqrt(clean_power) * np.exp(1j * phase)

    _, enhanced = istft(Zxx_clean, fs=fs, window=window, nperseg=n_fft, noverlap=n_fft - hop)
    return enhanced

def wiener_filter(noisy, fs, noise_samples=1000, n_fft=1024, hop=256, 
                  alpha_dd=0.98, gain_floor=0.005, p=1.4):
    """Improved Wiener Filter using Decision-Directed (DD) SNR estimation."""
    window = get_window("hann", n_fft)
    f, t, Zxx = stft(noisy, fs=fs, window=window, nperseg=n_fft, noverlap=n_fft - hop)
    mag_noisy = np.abs(Zxx)
    phase = np.angle(Zxx)
    
    # Noise Power Estimate
    frame_starts = (t * fs).astype(int)
    noise_frames = np.where(frame_starts < noise_samples)[0]
    Pn = np.mean(mag_noisy[:, noise_frames]**2, axis=1, keepdims=True)
    
    # Decision-Directed Loop
    num_frames = Zxx.shape[1]
    G = np.zeros_like(mag_noisy)
    prev_clean_mag2 = Pn 
    
    for m in range(num_frames):
        snr_post = (mag_noisy[:, [m]]**2) / (Pn + 1e-12)
        # DD logic for smooth A Priori SNR
        snr_prior = alpha_dd * (prev_clean_mag2 / (Pn + 1e-12)) + \
                    (1 - alpha_dd) * np.maximum(0, snr_post - 1)
        
        # Gain calculation with floor and power exponent
        current_gain = np.maximum(snr_prior / (snr_prior + 1), gain_floor)
        G[:, [m]] = current_gain ** p
        
        # Update for next frame
        prev_clean_mag2 = (G[:, [m]] * mag_noisy[:, [m]])**2

    Zxx_enhanced = G * mag_noisy * np.exp(1j * phase)
    _, enhanced = istft(Zxx_enhanced, fs=fs, window=window, nperseg=n_fft, noverlap=n_fft - hop)
    return enhanced

PROC_PARAMS = {
    'n_fft': 1024,
    'hop': 256,
    'gain_floor': 0.005,
    'alpha_dd': 0.98,
    'p': 1.4
}

def play(data, fs, label):
    if HAVE_SD:
        print(f"Playing {label}")
        sd.play(data, fs)
        sd.wait()

# --- PART A: FURELISE ---
f_clean, fs_f = sf.read("furelise-1000z.wav", always_2d=False)
f_noisy = normalize_for_wav(add_noise_at_snr(f_clean, 10))
f_ss = normalize_for_wav(spectral_subtraction(f_noisy, fs_f))
f_wiener = normalize_for_wav(wiener_filter(f_noisy, fs_f))

play(f_ss, fs_f, "Spectral Subtraction audio...")
play(f_wiener, fs_f, "Wiener Filter audio...")

# --- PART B: VOICE ---
v_clean, fs_v = sf.read("6ohxhtiko.wav", always_2d=False)
v_noisy = normalize_for_wav(add_noise_at_snr(v_clean, 10))
v_ss = normalize_for_wav(spectral_subtraction(v_noisy, fs_v))
v_wiener = normalize_for_wav(wiener_filter(v_noisy, fs_v))

play(v_clean, fs_v, "clean voice...")
play(v_noisy, fs_v, "noisy voice...")
play(v_ss, fs_v, "Spectral Subtraction voice...")
play(v_wiener, fs_v, "Wiener Filter voice...")

# Save all results
sf.write("furelise-1000z-ss.wav", f_ss, fs_f)
sf.write("furelise-1000z-wiener.wav", f_wiener, fs_f)
sf.write("6ohxhtiko-ss.wav", v_ss, fs_v)
sf.write("6ohxhtiko-wiener.wav", v_wiener, fs_v)

print("\nAll files processed, played, and saved.")
