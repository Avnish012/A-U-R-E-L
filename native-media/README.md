# AUREL Native Media Engine

Moteur multimédia indépendant C++20. Aucun moteur multimédia tiers n'est appelé par le serveur ou l'installateur.

## Version 0.7.0 — scan des Clusters Matroska

- Lecteur seekable thread-safe : lecture bornée des fichiers, sans charger le film entier en RAM.
- Métadonnées initiales de pistes MP4/Matroska : type, codec, langue, durée, dimensions, canaux et fréquence lorsque disponibles.
- Index MP4 : tailles d'échantillons, offsets de chunks, association sample-to-chunk, temps de décodage/composition et points de synchronisation.
- Localisation d'un échantillon MP4 par index : offset, taille, DTS, PTS, durée et indicateur de synchronisation.
- Analyse des Blocks/SimpleBlocks Matroska et plages de frames pour lacing none, Xiph, fixed et EBML.
- Lecture des Clusters Matroska : Timecode, SimpleBlock, BlockGroup, ReferenceBlock, BlockDuration et timestamps relatifs.
- Scan du Segment Matroska, y compris les tailles inconnues du Segment et des Clusters, avec détection de la frontière au prochain élément de niveau Segment.
- Cinq suites CTest couvrent le lecteur de fichiers, les métadonnées MP4/MKV, le lacing, les Clusters et le scan du Segment.

**Limites :** ces composants sont des primitives de parsing et de localisation de paquets. La normalisation de toutes les variantes de conteneurs, le démultiplexage continu complet, les décodeurs audio/vidéo, la synchronisation A/V et la lecture ne sont pas encore implémentés. Les tests synthétiques ne remplacent pas les essais avec des films réels.

## Build

    cmake -S . -B build
    cmake --build build --config Release
    ctest --test-dir build -C Release --output-on-failure

## CLI

    aurel-media-inspect chemin/vers/film.mkv

## Prochaines étapes

1. Connecter le scan des paquets aux pistes et normaliser les timecodes avec TimecodeScale.
2. Compléter les variantes MP4 (edit lists, offsets étendus, fragments) et valider sur des fichiers réels.
3. Construire le démultiplexage continu et les files de paquets.
4. Développer des décodeurs logiciels AUREL, d'abord un codec vidéo et un codec audio.
5. Ajouter sous-titres, horloge A/V, pause, recherche, sélection de pistes et sorties natives.
6. Connecter le moteur au serveur et au client AUREL.

MP4 et MKV sont des conteneurs, pas des codecs. Cette version ne lit pas encore les films.
