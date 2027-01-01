# AUREL Native Media Engine

Moteur multimédia indépendant C++20. Aucun moteur multimédia tiers n'est appelé par le serveur ou l'installateur.

## Version 0.5.0 — index MP4 et blocs Matroska

- Lecteur seekable thread-safe : lecture bornée des fichiers, sans charger le film entier en RAM.
- Métadonnées normalisées initiales pour les pistes MP4 et Matroska : type, codec, langue, durée, dimensions, canaux et fréquence lorsque disponibles.
- Index MP4 : tailles d'échantillons, offsets de chunks, tables sample-to-chunk, temps de décodage/composition et points de synchronisation.
- Localisation d'un échantillon MP4 par index : offset du paquet, taille, DTS, PTS, durée et indicateur de synchronisation.
- Analyse d'un Block/SimpleBlock Matroska et découpage des plages de frames pour les liaisons sans lacing, Xiph, fixed et EBML.
- Tests synthétiques MP4/MKV, lacing et lectures concurrentes, exécutés par CTest sur Linux et Windows.

**Limites :** ces composants sont des primitives d'inspection et de localisation de paquets. Le parcours complet des clusters Matroska, la gestion de toutes les variantes de conteneurs, le démultiplexage continu, les décodeurs audio/vidéo, la synchronisation et la lecture ne sont pas encore implémentés. Les tests synthétiques ne remplacent pas les essais avec des films réels.

## Build

    cmake -S . -B build
    cmake --build build --config Release
    ctest --test-dir build -C Release --output-on-failure

## CLI

    aurel-media-inspect chemin/vers/film.mkv

## Prochaines étapes

1. Parcourir les Clusters Matroska, lire leurs timecodes et produire des paquets datés.
2. Compléter les variantes MP4 (edit lists, offsets étendus, fragments) et valider sur des fichiers réels.
3. Ajouter l'extraction/démultiplexage des paquets et leur livraison au pipeline.
4. Développer des décodeurs logiciels AUREL, d'abord un codec vidéo et un codec audio.
5. Ajouter sous-titres, horloge A/V, pause, recherche, sélection de pistes et sorties natives.
6. Connecter le moteur au serveur et au client AUREL.

MP4 et MKV sont des conteneurs, pas des codecs. Cette version ne lit pas encore les films.
