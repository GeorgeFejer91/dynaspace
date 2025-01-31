import librosa
import numpy as np
import scipy.signal

def load_audio(filename):
    y, sr = librosa.load(filename, sr=None, mono=False)
    return y, sr

def separate_channels(y):
    y_left = y[0, :]
    y_right = y[1, :]
    return y_left, y_right

def detect_peaks(y, height_threshold):
    peaks, _ = scipy.signal.find_peaks(y, height=height_threshold)
    return peaks

def calculate_statistics(diffs):
    stats = {
        "mean": np.mean(diffs),
        "std": np.std(diffs),
        "min": np.min(diffs),
        "max": np.max(diffs)
    }
    return stats

def main():
    filenames = ['../Sync1.wav', '../Sync2.wav']
    height_thresholds = [0.003, 0.003]  # Seuils pour Sync1 et Sync2
    max_time_difference = 0.5  # 500 ms en secondes

    results = []

    for filename, height_threshold in zip(filenames, height_thresholds):
        # Charger et traiter l'audio
        y, sr = load_audio(filename)
        y_left, y_right = separate_channels(y)

        # Détecter les pics
        peaks_left = detect_peaks(y_left, height_threshold)
        peaks_right = detect_peaks(y_right, height_threshold)

        # Identifier les segments
        vibrations_gauche = peaks_left
        bruit_droite = peaks_right

        # S'assurer que les tableaux ont la même longueur
        min_length = min(len(vibrations_gauche), len(bruit_droite))
        vibrations_gauche = vibrations_gauche[:min_length]
        bruit_droite = bruit_droite[:min_length]

        # Comparer vibrations avec bruit en tenant compte du seuil maximal de décalage
        start_diff = (bruit_droite - vibrations_gauche) / sr
        start_diff = start_diff[np.abs(start_diff) <= max_time_difference]

        end_diff = (vibrations_gauche[1:] - bruit_droite[:-1]) / sr
        end_diff = end_diff[np.abs(end_diff) <= max_time_difference]

        # Calculer les statistiques
        start_stats = calculate_statistics(start_diff)
        end_stats = calculate_statistics(end_diff)

        # Mesurer la durée des segments
        segment_lengths = (bruit_droite - vibrations_gauche) / sr
        segment_lengths = segment_lengths[np.abs(segment_lengths) <= max_time_difference]
        length_stats = calculate_statistics(segment_lengths)

        result = {
            "filename": filename,
            "start_diff_stats": start_stats,
            "end_diff_stats": end_stats,
            "length_stats": length_stats
        }

        results.append(result)

    # Afficher les résultats
    for result in results:
        print(f" ")

        print(f"Résultats pour {result['filename']}:")
        print(f"Moyenne des différences de début: {result['start_diff_stats']['mean']:.6f} secondes")
        print(f"Écart type des différences de début: {result['start_diff_stats']['std']:.6f} secondes")
        print(f"Différence minimale de début: {result['start_diff_stats']['min']:.6f} secondes")
        print(f"Différence maximale de début: {result['start_diff_stats']['max']:.6f} secondes")
        print(f"Moyenne des différences de fin: {result['end_diff_stats']['mean']:.6f} secondes")
        print(f"Écart type des différences de fin: {result['end_diff_stats']['std']:.6f} secondes")
        print(f"Différence minimale de fin: {result['end_diff_stats']['min']:.6f} secondes")
        print(f"Différence maximale de fin: {result['end_diff_stats']['max']:.6f} secondes")
        print(f"Moyenne des longueurs de segments: {result['length_stats']['mean']:.6f} secondes")
        print(f"Écart type des longueurs de segments: {result['length_stats']['std']:.6f} secondes")
        print(f"Longueur minimale des segments: {result['length_stats']['min']:.6f} secondes")
        print(f"Longueur maximale des segments: {result['length_stats']['max']:.6f} secondes")

if __name__ == "__main__":
    main()
