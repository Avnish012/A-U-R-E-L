# AUREL Native Media Engine

Moteur multimédia indépendant C++20. Aucun moteur multimédia tiers n'est appelé par le serveur ou l'installateur.

## Version 0.6.0 — index MP4 et paquets Matroska horodatés

- Lecteur seekable thread-safe : lecture bornée des fichiers, sans charger le film entier en RAM.
- Métadonnées initiales de pistes MP4/Matroska : type, codec, langue, durée, dimensions, canaux et fréquence lorsque disponibles.
- Index MP4 : tailles d'échantillons, offsets de chunks, association sample-to-chunk, temps de décodage/composition et points de synchronisation.
- Localisation d'un échantillon MP4 par index : offset, taille, DTS, PTS, durée et indicateur de synchronisation.
- Analyse des Blocks/SimpleBlocks Matroska et plages de frames pour lacing none, Xiph, fixed et EBML.
- Lecture des Clusters Matroska bornés : Timecode, SimpleBlock, BlockGroup, ReferenceBlock, BlockDuration et timestamps relatifs.
- Quatre suites CTest couvrent le lecteur de fichiers, les métadonnées MP4/MKV, le lacing et les timecodes de Cluster.

**Limites :** ces composants sont des primitives de parsing et de localisation de paquets. Le parcours automatique de tous les Clusters du Segment, les variantes complexes de conteneurs, le démultiplexage continu, les décodeurs audio/vidéo, la synchronisation A/V et la lecture ne sont pas encore implémentés. Les tests synthétiques ne remplacent pas les essais avec des films réels.

## Build

    cmake -S . -B build
    cmake --build build --config Release
    ctest --test-dir build -C Release --output-on-failure

## CLI

    aurel-media-inspect chemin/vers/film.mkv

## Prochaines étapes

1. Parcourir automatiquement les Clusters d'un Segment et exposer les paquets de toutes les pistes.
2. Compléter les variantes MP4 (edit lists, offsets étendus, fragments) et valider sur des fichiers réels.
3. Construire le démultiplexage continu et les files de paquets.
4. Développer des décodeurs logiciels AUREL, d'abord un codec vidéo et un codec audio.
5. Ajouter sous-titres, horloge A/V, pause, recherche, sélection de pistes et sorties natives.
6. Connecter le moteur au serveur et au client AUREL.

MP4 et MKV sont des conteneurs, pas des codecs. Cette version ne lit pas encore les films.
