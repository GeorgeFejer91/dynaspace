import librosa
import numpy as np
import scipy.signal

# Charger le fichier audio
filename = '../5minVib3.wav'  # Remplacez par le chemin de votre fichier audio
y, sr = librosa.load(filename, sr=None)

# Détection des impulsions audio (pics)
# Utilisation de scipy pour détecter les pics
peaks, _ = scipy.signal.find_peaks(y, height=0.0075)  # Ajustez le seuil de hauteur selon votre fichier

# Calcul des intervalles de temps en secondes
time_intervals = np.diff(peaks) / sr

# Appliquer un filtre pour ne garder que les pics espacés d'au moins 5 ms
min_time_interval = 0.100  # 5 ms en secondes
filtered_peaks = [peaks[0]]  # Toujours garder le premier pic

for i in range(1, len(peaks)):
    if (peaks[i] - filtered_peaks[-1]) / sr >= min_time_interval:
        filtered_peaks.append(peaks[i])

filtered_peaks = np.array(filtered_peaks)

# Recalculer les intervalles de temps et en samples avec les pics filtrés
filtered_time_intervals = np.diff(filtered_peaks) / sr
filtered_sample_intervals = np.diff(filtered_peaks)

# Calcul des statistiques des intervalles filtrés
mean_interval = np.mean(filtered_time_intervals)
min_interval = np.min(filtered_time_intervals)
max_interval = np.max(filtered_time_intervals)
std_interval = np.std(filtered_time_intervals)



# Affichage des résultats
print(f"Temps moyen entre les impulsions: {mean_interval:.6f} secondes")
print(f"Intervalle le plus court: {min_interval:.6f} secondes")
print(f"Intervalle le plus long: {max_interval:.6f} secondes")
print(f"Écart type des intervalles: {std_interval:.6f} secondes")

