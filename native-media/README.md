# AUREL Native Media Engine

Fondation C++20 indépendante. Aucun FFmpeg, FFprobe, GStreamer, Godot ou moteur multimédia externe n'est utilisé.

## État de cette étape (0.2.0)

- Lecteur de fichiers seekable : lecture bornée à une plage demandée, sans charger le film entier en RAM.
- Détection MP4/ISO-BMFF et lecture des boîtes de premier niveau, avec inspection structurelle bornée des niveaux internes de moov et des boîtes de piste.
- Détection EBML/Matroska et lecture des éléments directs du Segment ; inspection des entrées TrackEntry et de quelques champs de piste.
- Vérification des tailles et limites des conteneurs avant les lectures.
- Ce programme n'est pas encore un démultiplexeur ni un décodeur. Les identifiants des champs MKV sont affichés pour diagnostic ; l'extraction complète des métadonnées normalisées et des paquets reste à faire.

## Compilation

CMake 3.20+ et compilateur C++20 :

    cmake -S . -B build
    cmake --build build --config Release

## Utilisation

    aurel-media-inspect chemin/vers/video.mkv

## Prochaines étapes

1. Tests automatisés avec fichiers synthétiques MP4/MKV et cas malformés.
2. Décodage complet des structures MP4 (moov/trak/mdia/stbl) et EBML (Info/Tracks/TrackEntry), avec métadonnées normalisées.
3. Tables d'échantillons MP4, blocs/lacing MKV et démultiplexage.
4. Décodeurs logiciels natifs développés par AUREL, en commençant par un codec vidéo et un codec audio.
5. Horloge audio/vidéo, sortie audio/vidéo, sous-titres, pause, recherche et sélection de pistes.
6. Interface locale stable entre le moteur C++ et le serveur AUREL.

MP4 et MKV sont des conteneurs, pas des codecs. La prise en charge réelle dépendra des codecs présents et des décodeurs AUREL effectivement implémentés et validés. Cette version ne prétend pas encore lire les films.
