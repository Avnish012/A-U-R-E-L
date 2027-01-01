# AUREL Native Media Engine

Moteur multimédia indépendant C++20. Aucun FFmpeg/FFprobe, GStreamer, Godot ou moteur multimédia tiers.

## Version 0.3.0 — inspection des pistes

- Lecture aléatoire bornée des fichiers, sans charger le film entier en RAM.
- API de métadonnées normalisées (conteneur, durée, type de piste, codec, langue, dimensions, canaux, fréquence et piste par défaut lorsque disponible).
- Parcours initial des structures de pistes MP4 et des éléments EBML Matroska.
- Tests CTest du lecteur de fichiers.

**Limites :** ce jalon est un inspecteur de conteneurs, pas un démultiplexeur ni un lecteur. Certaines métadonnées Matroska/MP4 et variantes de fichiers ne sont pas encore prises en charge. Aucun paquet audio/vidéo n'est encore décodé.

## Build

    cmake -S . -B build
    cmake --build build --config Release
    ctest --test-dir build -C Release --output-on-failure

## CLI

    aurel-media-inspect chemin/vers/film.mkv

## Feuille de route

1. Tests de conteneurs synthétiques (MP4/MKV) et fichiers malformés.
2. Compléter les tables d'échantillons MP4, les blocs/lacing Matroska et le démultiplexage.
3. Implémenter des décodeurs logiciels AUREL, d'abord un codec vidéo et un codec audio.
4. Ajouter sous-titres, horloge A/V, pause, recherche, sélection de pistes et sorties natives.
5. Connecter le moteur au serveur et au client AUREL.

MP4 et MKV sont des conteneurs, pas des codecs. La compatibilité réelle doit être démontrée avec des échantillons et des tests de lecture ; cette version ne lit pas encore les films.
