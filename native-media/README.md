# AUREL Native Media Engine

Moteur multimédia indépendant C++20. Aucun moteur multimédia tiers n'est appelé par le serveur ou l'installateur.

## Version 0.10.0 — démultiplexeur Matroska et paquets communs

- Ajout de `MediaPacket`, une représentation commune des paquets avec piste, type, codec, timestamp en nanosecondes, durée, indicateur clé et plages de frames.
- Ajout de `visit_matroska_packets` : conversion en flux d'un Cluster à la fois, association avec les métadonnées de piste et application automatique de `TimecodeScale` et `DefaultDuration` lorsqu'une durée de bloc n'est pas fournie.
- Les paquets de pistes inconnues dans les métadonnées sont ignorés ; le callback peut arrêter le traitement.

## Version 0.9.0 — temps Matroska normalisés

- Lecteur seekable thread-safe : lecture bornée des fichiers, sans charger le film entier en RAM.
- Métadonnées initiales de pistes MP4/Matroska : type, codec, langue, durée, dimensions, canaux et fréquence lorsque disponibles.
- Index MP4 : tailles d'échantillons, offsets de chunks, association sample-to-chunk, temps de décodage/composition et points de synchronisation.
- Localisation d'un échantillon MP4 par index : offset, taille, DTS, PTS, durée et indicateur de synchronisation.
- Analyse des Blocks/SimpleBlocks Matroska et plages de frames pour lacing none, Xiph, fixed et EBML.
- Lecture des Clusters Matroska : Timecode, SimpleBlock, BlockGroup, ReferenceBlock, BlockDuration et timestamps relatifs.
- Lecture de `TimecodeScale` Matroska (nanosecondes par tick) dans les métadonnées du conteneur, avec valeur EBML par défaut de 1 000 000 ns.
- Lecture de `DefaultDuration` par piste en nanosecondes.
- Fonction de normalisation des timestamps de Cluster et des durées BlockDuration vers les nanosecondes, avec contrôles de débordement.
- Nouveau visiteur visit_matroska_clusters : le moteur analyse et remet un Cluster au callback, puis passe au suivant. Le consommateur peut arrêter le scan sans conserver tous les Clusters en mémoire.
- Le helper scan_matroska_clusters reste disponible pour les usages qui souhaitent explicitement collecter les résultats.
- Six suites CTest couvrent le lecteur de fichiers, les métadonnées MP4/MKV, le lacing, les Clusters et le scan/visiteur du Segment.

**Limites :** chaque Cluster et ses paquets sont encore matérialisés le temps du callback. La conversion des timestamps de Cluster/BlockDuration est maintenant disponible en nanosecondes ; le visiteur de paquets Matroska branche maintenant automatiquement TimecodeScale et DefaultDuration. Les files bornées, les décodeurs audio/vidéo, la synchronisation A/V et la lecture ne sont pas encore implémentés. Le démultiplexeur MP4 dépend encore des tables d'échantillons déjà reconnues et ne couvre pas les MP4 fragmentés ni toutes les variantes avancées. Le démultiplexage continu complet, les décodeurs audio/vidéo, la synchronisation A/V et la lecture ne sont pas encore implémentés. Les tests synthétiques ne remplacent pas les essais avec des films réels.

## Build

    cmake -S . -B build
    cmake --build build --config Release
    ctest --test-dir build -C Release --output-on-failure

## CLI

    aurel-media-inspect chemin/vers/film.mkv

## Prochaines étapes

1. Compléter les variantes MP4 (edit lists, offsets étendus, fragments) et valider sur des fichiers réels.
3. Construire le démultiplexage continu et les files de paquets bornées.
4. Développer des décodeurs logiciels AUREL, d'abord un codec vidéo et un codec audio.
5. Ajouter sous-titres, horloge A/V, pause, recherche, sélection de pistes et sorties natives.
6. Connecter le moteur au serveur et au client AUREL.

MP4 et MKV sont des conteneurs, pas des codecs. Cette version ne lit pas encore les films.
