import librosa
import numpy as np
import scipy.signal

# Charger le fichier audio
filename = '../5minSyncVib.wav'  # Remplacez par le chemin correct de votre fichier audio
y, sr = librosa.load(filename, sr=None, mono=False)

# Séparer les canaux gauche et droit
y_left = y[0, :]
y_right = y[1, :]

# Détection des impulsions audio (pics) pour chaque canal
peaks_left, _ = scipy.signal.find_peaks(y_left, height=0.001)  # Ajustez le seuil de hauteur selon votre fichier
peaks_right, _ = scipy.signal.find_peaks(y_right, height=0.001)  # Ajustez le seuil de hauteur selon votre fichier

# Appliquer un filtre pour ne garder que les pics espacés d'au moins 100 ms
min_time_interval = 0.100  # 100 ms en secondes
filtered_peaks_left = [peaks_left[0]]  # Toujours garder le premier pic
filtered_peaks_right = [peaks_right[0]]  # Toujours garder le premier pic

for i in range(1, len(peaks_left)):
    if (peaks_left[i] - filtered_peaks_left[-1]) / sr >= min_time_interval:
        filtered_peaks_left.append(peaks_left[i])

for i in range(1, len(peaks_right)):
    if (peaks_right[i] - filtered_peaks_right[-1]) / sr >= min_time_interval:
        filtered_peaks_right.append(peaks_right[i])

filtered_peaks_left = np.array(filtered_peaks_left)
filtered_peaks_right = np.array(filtered_peaks_right)

# Identification des segments correspondants
dirac_gauche = filtered_peaks_left[::3]
vibrations_droite = filtered_peaks_right[1::3]
dirac_droit = filtered_peaks_right[2::3]

# S'assurer que les tableaux ont la même longueur
min_length = min(len(dirac_gauche), len(vibrations_droite), len(dirac_droit))
dirac_gauche = dirac_gauche[:min_length]
vibrations_droite = vibrations_droite[:min_length]
dirac_droit = dirac_droit[:min_length]

# Comparaison des vibrations avec les dirac
start_diff = (vibrations_droite - dirac_gauche) / sr
end_diff = (dirac_droit - vibrations_droite) / sr

# Calcul des statistiques
mean_start_diff = np.mean(start_diff)
std_start_diff = np.std(start_diff)
mean_end_diff = np.mean(end_diff)
std_end_diff = np.std(end_diff)
min_start_diff = np.min(start_diff)
max_start_diff = np.max(start_diff)
min_end_diff = np.min(end_diff)
max_end_diff = np.max(end_diff)

# Affichage des résultats
print(f"Temps moyen entre le début de la vibration et le premier dirac: {mean_start_diff:.6f} secondes")
print(f"Écart type du temps entre le début de la vibration et le premier dirac: {std_start_diff:.6f} secondes")
print(f"Temps minimum entre le début de la vibration et le premier dirac: {min_start_diff:.6f} secondes")
print(f"Temps maximum entre le début de la vibration et le premier dirac: {max_start_diff:.6f} secondes")
print(f"Temps moyen entre la fin de la vibration et le dirac suivant: {mean_end_diff:.6f} secondes")
print(f"Écart type du temps entre la fin de la vibration et le dirac suivant: {std_end_diff:.6f} secondes")
print(f"Temps minimum entre la fin de la vibration et le dirac suivant: {min_end_diff:.6f} secondes")
print(f"Temps maximum entre la fin de la vibration et le dirac suivant: {max_end_diff:.6f} secondes")
