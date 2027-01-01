# AUREL Native Media Engine

Moteur multimédia indépendant C++20. Aucun moteur multimédia tiers n'est appelé par le serveur ou l'installateur.

## Version 0.4.0 — inspection des pistes et index MP4

- Lecture aléatoire bornée des fichiers, sans charger le film entier en RAM.
- Lectures seekable protégées pour les accès concurrents des futurs workers.
- API normalisée : conteneur, durée, type de piste, codec, langue, dimensions, canaux, fréquence et piste par défaut lorsque disponible.
- Première lecture des métadonnées de pistes MP4 et des éléments EBML Matroska.
- Index MP4 initial : tailles d'échantillons, offsets de chunks, association sample-to-chunk, temps de décodage/composition et points de synchronisation ; localisation d'un paquet par index avec son offset, sa taille et ses timestamps.
- Tests synthétiques de fichiers MP4/MKV et tests du lecteur de fichiers.
- CI CMake/CTest sur Linux et Windows.

**Limites :** ce jalon est un inspecteur de conteneurs, pas un démultiplexeur ni un lecteur. Les tables d'échantillons MP4, les blocs/lacing Matroska, les variantes complexes de conteneurs et les décodeurs audio/vidéo restent à implémenter. Les tests synthétiques ne remplacent pas une validation sur des films réels.

## Build

    cmake -S . -B build
    cmake --build build --config Release
    ctest --test-dir build -C Release --output-on-failure

## CLI

    aurel-media-inspect chemin/vers/film.mkv

## Feuille de route

1. Stabiliser les tests synthétiques et couvrir les conteneurs malformés.
2. Compléter les métadonnées de toutes les variantes MP4/MKV et les tables d'échantillons.
3. Implémenter le démultiplexage des paquets MP4 et Matroska.
4. Développer des décodeurs logiciels AUREL, d'abord un codec vidéo et un codec audio.
5. Ajouter sous-titres, horloge A/V, pause, recherche, sélection de pistes et sorties natives.
6. Connecter le moteur au serveur et au client AUREL.

MP4 et MKV sont des conteneurs, pas des codecs. La compatibilité réelle doit être démontrée avec des fichiers de test légaux et des validations de lecture. Cette version ne lit pas encore les films.
