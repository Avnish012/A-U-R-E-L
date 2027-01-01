# AUREL Native Media Engine

Première fondation C++20 du moteur multimédia indépendant d’AUREL.

## État actuel

- Inspection des boîtes de premier niveau ISO BMFF (famille MP4), y compris les tailles étendues.
- Inspection des éléments EBML de premier niveau (Matroska/MKV), y compris les tailles inconnues.
- Vérification des limites de lecture pour éviter de parcourir des éléments hors du fichier.

**Ce n’est pas encore un lecteur vidéo.** Le prototype n’identifie pas encore les codecs/pistes de manière complète et ne décode ni audio ni vidéo. Il n’utilise aucune bibliothèque multimédia tierce.

## Compilation

Nécessite un compilateur C++20 et CMake 3.20 ou plus récent.

```sh
cmake -S . -B build
cmake --build build --config Release
```

## Utilisation

```sh
aurel-media-inspect chemin/vers/video.mp4
```

Sous Windows, l’exécutable se trouve généralement dans `build/Release/aurel-media-inspect.exe`.

## Étapes suivantes

1. Ajouter les tests unitaires avec des fichiers MP4/MKV synthétiques.
2. Lire les métadonnées des pistes (durée, codec, langue, dimensions, fréquence).
3. Ajouter le démultiplexage.
4. Développer les décodeurs audio/vidéo puis la sortie audio et l’affichage.
5. Connecter le moteur au serveur AUREL via une interface locale stable.

Le code doit être validé avec des corpus de fichiers réels avant d’être utilisé sur la bibliothèque personnelle.

Prototype milestone: the initial container-inspection executable is now part of the repository and is built by the native-media CI workflow on Windows and Linux.
