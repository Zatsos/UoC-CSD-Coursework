import os
import glob
import numpy as np
import librosa
import matplotlib.pyplot as plt
from sklearn.mixture import GaussianMixture
from sklearn.metrics import accuracy_score
import pickle

TRAIN_PATH = os.path.join("TIMIT", "train")
TEST_PATH = os.path.join("TIMIT", "test")
MODEL_SAVE_PATH = "speaker_models.pkl"

SAMPLE_RATE = 16000
N_MFCC = 13  

N_FFT = int(0.020 * SAMPLE_RATE)  

HOP_LENGTH = int(0.005 * SAMPLE_RATE)  

N_COMPONENTS = 16 
COVARIANCE_TYPE = 'diag' 

def extract_mfcc(file_path):
    """
    Extracts MFCC features from a speech signal.
    """
    try:

        y, sr = librosa.load(file_path, sr=SAMPLE_RATE)

        yt, _ = librosa.effects.trim(y, top_db=20)

        mfcc = librosa.feature.mfcc(y=yt, sr=sr, n_mfcc=N_MFCC, 
                                    n_fft=N_FFT, hop_length=HOP_LENGTH)

        return mfcc.T

    except Exception as e:
        print(f"Error processing {file_path}: {e}")
        return None

def load_data(directory):
    """
    Traverses the TIMIT directory structure and aggregates features per speaker.
    Returns: Dictionary {speaker_id: np.array(features)}
    """
    dataset = {}
    print(f"Loading data from {directory}...")

    speaker_folders = [f for f in os.listdir(directory) if os.path.isdir(os.path.join(directory, f))]

    for speaker in speaker_folders:
        speaker_path = os.path.join(directory, speaker)
        features_list = []

        wav_files = glob.glob(os.path.join(speaker_path, "*.wav"))

        for wav in wav_files:
            mfccs = extract_mfcc(wav)
            if mfccs is not None:
                features_list.append(mfccs)

        if features_list:

            dataset[speaker] = np.vstack(features_list)

    return dataset

def train_gmm_synthetic():
    """
    Trains a GMM on synthetic data to demonstrate the EM algorithm.
    Plots the resulting clusters.
    """
    print("\n--- Running Synthetic GMM Experiment ---")

    np.random.seed(42)
    n_samples = 500

    shifted_gaussian_1 = np.random.randn(n_samples, 2) + np.array([5, 5])
    shifted_gaussian_2 = np.random.randn(n_samples, 2) + np.array([0, 5])
    shifted_gaussian_3 = np.random.randn(n_samples, 2) + np.array([0, 0])

    X_synth = np.vstack([shifted_gaussian_1, shifted_gaussian_2, shifted_gaussian_3])

    gmm = GaussianMixture(n_components=3, covariance_type='full', max_iter=100, random_state=42)
    gmm.fit(X_synth)

    labels = gmm.predict(X_synth)
    plt.figure(figsize=(8, 6))
    plt.scatter(X_synth[:, 0], X_synth[:, 1], c=labels, s=10, cmap='viridis', alpha=0.6)
    plt.title("GMM Clustering on Synthetic Data (EM Algorithm)")
    plt.xlabel("Feature 1")
    plt.ylabel("Feature 2")

    plt.scatter(gmm.means_[:, 0], gmm.means_[:, 1], c='red', s=100, marker='X', label='Centroids')
    plt.legend()
    plt.grid(True)
    plt.savefig("synthetic_gmm_plot.png")
    print("Synthetic experiment complete. Plot saved to 'synthetic_gmm_plot.png'.")

def train_speaker_models(train_data):
    """
    Trains a separate GMM for each speaker in the training set.
    """
    models = {}
    total_speakers = len(train_data)

    print(f"\n--- Training GMMs for {total_speakers} Speakers ---")
    print(f"Parameters: Components={N_COMPONENTS}, Covariance={COVARIANCE_TYPE}")

    for i, (speaker_id, features) in enumerate(train_data.items()):

        gmm = GaussianMixture(n_components=N_COMPONENTS, 
                              covariance_type=COVARIANCE_TYPE, 
                              max_iter=200, 
                              n_init=1, 

                              reg_covar=1e-2,
                              random_state=42)

        gmm.fit(features)
        models[speaker_id] = gmm

        if (i+1) % 5 == 0:
            print(f"Trained {i+1}/{total_speakers} speakers...")

    return models

def identify_speaker(signal_features, models):
    """
    Identifies the speaker using Maximum Likelihood / MAP.
    Returns the speaker_id with the highest log-likelihood.
    """
    best_score = -float('inf')
    best_speaker = None

    for speaker_id, model in models.items():

        score = model.score(signal_features)

        if score > best_score:
            best_score = score
            best_speaker = speaker_id

    return best_speaker

def evaluate_system(models, test_directory):
    """
    Evaluates the system on the test set.
    """
    print(f"\n--- Evaluating on Test Data: {test_directory} ---")

    y_true = []
    y_pred = []

    test_speakers = [f for f in os.listdir(test_directory) if os.path.isdir(os.path.join(test_directory, f))]

    for speaker_true in test_speakers:
        speaker_path = os.path.join(test_directory, speaker_true)
        wav_files = glob.glob(os.path.join(speaker_path, "*.wav"))

        for wav in wav_files:
            features = extract_mfcc(wav)
            if features is not None:

                speaker_pred = identify_speaker(features, models)

                y_true.append(speaker_true)
                y_pred.append(speaker_pred)

    acc = accuracy_score(y_true, y_pred)
    print(f"\nFinal Identification Accuracy: {acc * 100:.2f}%")
    return acc

if __name__ == "__main__":

    train_gmm_synthetic()

    if os.path.exists(TRAIN_PATH):
        train_features = load_data(TRAIN_PATH)

        speaker_models = train_speaker_models(train_features)

        with open(MODEL_SAVE_PATH, 'wb') as f:
            pickle.dump(speaker_models, f)
        print(f"Models saved to {MODEL_SAVE_PATH}")

        if os.path.exists(TEST_PATH):
            evaluate_system(speaker_models, TEST_PATH)
        else:
            print(f"Test directory not found: {TEST_PATH}")
    else:
        print(f"Training directory not found: {TRAIN_PATH}")

