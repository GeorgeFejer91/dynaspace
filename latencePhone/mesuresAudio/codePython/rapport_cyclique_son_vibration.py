import librosa
import numpy as np
import scipy.signal

# Charger le fichier audio
filename = '../mesureSonVib500ms.wav'  # Remplacez par le chemin de votre fichier audio
y, sr = librosa.load(filename, sr=None)

# Détection des impulsions audio (pics)
# Utilisation de scipy pour détecter les pics
peaks, _ = scipy.signal.find_peaks(y, height=0.0075)  # Ajustez le seuil de hauteur selon votre fichier

# Calcul des intervalles de temps en secondes
time_intervals = np.diff(peaks) / sr

# Appliquer un filtre pour ne garder que les pics espacés d'au moins 5 ms
min_time_interval = 0.400  # 5 ms en secondes
filtered_peaks = [peaks[0]]  # Toujours garder le premier pic

for i in range(1, len(peaks)):
    if (peaks[i] - filtered_peaks[-1]) / sr >= min_time_interval:
        filtered_peaks.append(peaks[i])

filtered_peaks = np.array(filtered_peaks)

# Sélectionner les pics par paires successives
paired_intervals = []
for i in range(0, len(filtered_peaks) - 1, 2):
    interval = (filtered_peaks[i+1] - filtered_peaks[i]) / sr
    paired_intervals.append(interval)

paired_intervals = np.array(paired_intervals)

# Calcul des statistiques des intervalles par paires
mean_interval = np.mean(paired_intervals)
min_interval = np.min(paired_intervals)
max_interval = np.max(paired_intervals)
std_interval = np.std(paired_intervals)

# Affichage des résultats
print(f"Temps moyen entre les impulsions (paires): {mean_interval:.6f} secondes")
print(f"Intervalle le plus court (paires): {min_interval:.6f} secondes")
print(f"Intervalle le plus long (paires): {max_interval:.6f} secondes")
print(f"Écart type des intervalles (paires): {std_interval:.6f} secondes")
