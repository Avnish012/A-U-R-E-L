# AUREL Native Media Engine

Moteur multimédia indépendant C++20. Aucun moteur multimédia tiers n'est appelé par le serveur ou l'installateur.

## Version 0.8.0 — parcours Matroska en flux

- Lecteur seekable thread-safe : lecture bornée des fichiers, sans charger le film entier en RAM.
- Métadonnées initiales de pistes MP4/Matroska : type, codec, langue, durée, dimensions, canaux et fréquence lorsque disponibles.
- Index MP4 : tailles d'échantillons, offsets de chunks, association sample-to-chunk, temps de décodage/composition et points de synchronisation.
- Localisation d'un échantillon MP4 par index : offset, taille, DTS, PTS, durée et indicateur de synchronisation.
- Analyse des Blocks/SimpleBlocks Matroska et plages de frames pour lacing none, Xiph, fixed et EBML.
- Lecture des Clusters Matroska : Timecode, SimpleBlock, BlockGroup, ReferenceBlock, BlockDuration et timestamps relatifs.
- Nouveau visiteur visit_matroska_clusters : le moteur analyse et remet un Cluster au callback, puis passe au suivant. Le consommateur peut arrêter le scan sans conserver tous les Clusters en mémoire.
- Le helper scan_matroska_clusters reste disponible pour les usages qui souhaitent explicitement collecter les résultats.
- Cinq suites CTest couvrent le lecteur de fichiers, les métadonnées MP4/MKV, le lacing, les Clusters et le scan/visiteur du Segment.

**Limites :** chaque Cluster et ses paquets sont encore matérialisés le temps du callback. Les timecodes sont encore exprimés en ticks Matroska, pas en temps réel normalisé. Le démultiplexage continu complet, les décodeurs audio/vidéo, la synchronisation A/V et la lecture ne sont pas encore implémentés. Les tests synthétiques ne remplacent pas les essais avec des films réels.

## Build

    cmake -S . -B build
    cmake --build build --config Release
    ctest --test-dir build -C Release --output-on-failure

## CLI

    aurel-media-inspect chemin/vers/film.mkv

## Prochaines étapes

1. Lire Info/TimecodeScale et DefaultDuration pour normaliser les timestamps et calculer les durées des paquets.
2. Construire une abstraction commune de paquet média pour MP4 et Matroska.
3. Compléter les variantes MP4 (edit lists, offsets étendus, fragments) et valider sur des fichiers réels.
4. Construire le démultiplexage continu et les files de paquets bornées.
5. Développer des décodeurs logiciels AUREL, d'abord un codec vidéo et un codec audio.
6. Ajouter sous-titres, horloge A/V, pause, recherche, sélection de pistes et sorties natives.
7. Connecter le moteur au serveur et au client AUREL.

MP4 et MKV sont des conteneurs, pas des codecs. Cette version ne lit pas encore les films.
