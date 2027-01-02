## AAC-LC — tables de bandes spectrales

- Ajout des frontières de bandes spectrales longues (1024 coefficients) et courtes (128 coefficients) pour les indices de fréquence AAC 0 à 12, y compris 7,35 kHz.
- Les fréquences qui partagent la même table réutilisent les mêmes données normatives ; les indices réservés/invalides renvoient une table vide.
- Le décodeur spectral possède maintenant une surcharge qui choisit la bonne table directement à partir de l'indice de fréquence et du type de fenêtre ICS.
- Tests pour les 13 indices, les deux tailles de fenêtre, les bornes, l'ordre strict des offsets et les indices réservés.
- Limite : les coefficients sont toujours entiers Huffman bruts à cette étape ; l'inverse quantification, les traitements PNS/intensité, TNS, IMDCT et la production PCM AAC restent à réaliser.

## Version 0.37.0 — codebook spectral AAC-LC 3
- Ajout de la table normative A.4 du codebook spectral 3 (quadruplets non signés).
- Lecture d'un bit de signe pour chaque coefficient non nul ; les signes sont lus dans un lecteur temporaire afin qu'une troncature ne consomme aucun bit du flux d'origine.
- Tests du quadruplet nul et d'un quadruplet avec signe, plus rejet du codebook 4 encore non implémenté.
- Les codebooks 1 à 3 sont maintenant présents ; le décodage AAC complet n'est pas encore réalisé.

## Version 0.35.1 — atomicité du décodage spectral AAC
- Le décodeur Huffman spectral travaille désormais sur une copie du lecteur de bits et ne valide la position qu'après un symbole complet.
- Un mot tronqué ou invalide ne consomme donc plus partiellement le flux d'entrée.
- Test ajouté avec un préfixe incomplet qui vérifie que la position du lecteur reste inchangée.
- Correction de la version du projet CMake, désormais alignée sur 0.35.1.
- Limite : seul le codebook spectral 1 est implémenté ; les codebooks 2 à 11 et le décodage audio AAC complet restent à réaliser.

## Version 0.35.0 — premier codebook spectral AAC-LC
- Ajout du décodeur Huffman du codebook spectral AAC-LC 1 (quadruplets signés, valeurs -1 à +1), à partir de la table normative A.2.
- Décodage borné bit par bit, vérification compile-time que les 81 entrées sont valides et sans préfixe ambigu.
- Tests pour le quadruplet nul, le quadruplet négatif, le quadruplet positif, la troncature et le rejet explicite des autres codebooks non encore implémentés.
- Limite : les codebooks spectraux 2 à 11, les signes des codebooks non signés et les séquences d'échappement du codebook 11 restent à construire. Aucun son AAC complet n'est encore produit.

## Version 0.34.0 — décodage des scalefactors AAC-LC
- Ajout du parcours `scale_factor_data()` non résilient pour les bandes spectrales, le bruit PNS et les positions d'intensité stéréo.
- Le premier niveau PNS lit son champ PCM de 9 bits ; les niveaux suivants et les positions d'intensité utilisent le Huffman scalefactor.
- Validation de la plage normative 0–255 pour les scalefactors spectraux, des codebooks réservés et des flux tronqués.
- Vérification à la compilation du codebook Huffman : 121 symboles uniques, valeurs -60 à +60, code préfixe complet (somme de Kraft).
- Cette étape ne reconstruit toujours pas les coefficients spectraux et ne produit pas encore de son AAC.

## Version 0.33.4 — correction du test Huffman AAC
- Correction du test de troncature : un octet `0x80` contient assez de bits pour décoder le symbole `-1` ; le test utilise désormais un flux réellement vide.
- La compilation du décodeur était correcte ; l'échec venait uniquement de cette entrée de test incorrecte.

## Version 0.33.3 — premier décodeur Huffman des scalefactors AAC

- Ajout du décodeur autonome du codebook Huffman des scalefactors AAC (Table B.14), avec lecture MSB-first, longueurs jusqu'à 19 bits et delta signé.
- Les mots tronqués et les mots de code invalides sont signalés explicitement.
- Tests pour delta nul, -1, +1 et entrée tronquée.
- Cette brique décode un symbole à la fois ; elle n'est pas encore raccordée à `scale_factor_data()`, aux coefficients spectraux ou au rendu audio AAC.

## Version 0.33.2 — correction des codebooks AAC-LC

- Le parseur de sections accepte maintenant les codebooks 13 (énergie de bruit) et 14/15 (intensité), qui sont des valeurs syntaxiquement valides en AAC-LC.
- Le codebook 12 reste rejeté car il est réservé ; les valeurs supérieures à 15 restent invalides.
- Tests ajoutés pour les trois codebooks spéciaux et conservation du test de rejet du codebook 12.
- Cette correction porte sur l'analyse des sections : le décodage Huffman des scalefactors et des coefficients spectraux reste à construire.

## Version 0.33.1 — durcissement du parseur AAC

- Correction de l'inclusion standard dans l'en-tête des éléments de canal AAC.
- Validation des séquences de fenêtres, du nombre de groupes pour les fenêtres longues et des limites AAC-LC de `max_sfb`.
- Tests supplémentaires des longueurs de section avec échappement et des configurations ICS invalides.
- Cette version reste une étape d'analyse syntaxique : elle ne décode pas encore les scalefactors ni les coefficients spectraux AAC.

## Version 0.33.0 — parseur AAC-LC des sections spectrales

- Ajout d'un parseur borné de `section_data()` pour les fenêtres longues et courtes : largeur des longueurs de section adaptée à la séquence de fenêtres, extensions de longueur, groupes de fenêtres et affectation des codebooks par bande.
- Les codebooks réservés (12 à 15) et les longueurs qui dépassent `max_sfb` sont rejetés ; les entrées tronquées sont signalées explicitement.
- Tests dédiés pour sections longues, groupes courts, codebook 11, codebook réservé, troncature et dépassement.
- **Limite actuelle :** ce composant ne décode pas encore les scalefactors, TNS, prédiction, coefficients Huffman ni le son AAC. Il n'est pas encore raccordé au parcours complet SCE/CPE du raw_data_block. Aucun moteur tiers n'est utilisé.

## Pont natif C++ ↔ serveur — inspection réelle des pistes

- Le binaire `aurel-media-inspect` expose désormais un mode `--json` pour renvoyer les métadonnées MP4/Matroska (conteneur, durée, pistes, codecs, langues, dimensions, canaux et échantillons MP4).
- Le serveur Node.js appelle ce binaire local via un processus borné (délai maximal et taille de sortie limitée) après avoir validé le chemin du média dans une bibliothèque autorisée.
- `GET /api/media-info` renvoie les pistes réellement détectées par le moteur natif. Si le binaire n'est pas installé, l'API signale explicitement que le moteur manque au lieu d'inventer des pistes.
- Le workflow de l'installateur Windows compile et teste le moteur C++, puis inclut le binaire dans le paquet installé sous `native-media/build/Release`.
- Cette étape branche l'inspection des pistes, pas encore leur décodage ni leur sélection audio en lecture. Les codecs audio compressés, le démultiplexage piloté par la piste choisie, les sous-titres intégrés, le rendu vidéo et le transport synchronisé vers le navigateur restent à construire. Aucun FFmpeg/GStreamer ou moteur multimédia tiers n'est ajouté.

## Version 0.23.5 — correction du générateur de codes Rice FLAC

- Correction du générateur de bits des fixtures : le quotient unaire doit être calculé avec le paramètre Rice `k`, puis les bits de reste doivent être écrits sur `k` bits.
- Le test utilisait auparavant `folded >> 1` au lieu de `folded >> k`, ce qui encodait mal les résidus positifs et faisait échouer le prédicteur fixe malgré un décodeur Rice correct.
- Version incrémentée pour isoler cette correction ; la CI Linux et Windows doit confirmer le résultat.

## Version 0.23.4 — correction des fixtures de résidus FLAC

- Les tests de sous-trames à prédicteur fixe et LPC incluent maintenant le champ obligatoire du paramètre Rice après la méthode et l'ordre de partition.
- Le test précédent échouait parce que les bits du code Rice étaient lus à la place de ce champ ; la correction porte sur les données de test, pas sur le décodeur.
- Nouvelle validation CI requise sur Linux et Windows.

## Version 0.23.3 — correction du test FLAC Rice-0

- Correction du générateur de fixture du test de sous-trame FLAC : un paramètre Rice `k=0` ne contient aucun bit de reste. Le test ajoutait à tort un bit supplémentaire, ce qui décalait les résidus et provoquait l'échec du prédicteur fixe.
- Le code du décodeur n'a pas été modifié pour masquer l'erreur : seule la fixture de test a été corrigée.
- La compilation et les 15 tests doivent être revalidés par CI après ce changement.

## Version 0.19.1 — tests et intégration du consommateur audio

- Correction de l'intégration CMake : le nouveau fichier d'implémentation de session est désormais compilé dans la bibliothèque native (la compilation 0.19.0 ne couvrait pas encore ce fichier).
- Ajout d'un test dédié qui vérifie le filtrage des paquets vidéo et des autres pistes, la consommation FIFO de la piste PCM ciblée, l'arrêt du renderer et le caractère non redémarrable de la session.

## Version 0.19.0 — consommateur audio natif en tâche dédiée\n\n- Ajout de `PcmAudioPlaybackSession` : un thread consommateur lit la file bornée FIFO et transmet au renderer les paquets de la piste audio sélectionnée.\n- Les paquets des autres pistes et les paquets vidéo sont ignorés par ce consommateur ; les paquets de la piste audio choisie sont décodés puis soumis au backend natif.\n- La fermeture de la file réveille le consommateur, qui termine proprement après avoir vidé les paquets déjà en attente. En cas d'erreur de décodage/rendu, la file est fermée pour libérer un démultiplexeur bloqué par la contre-pression.\n- Les références au fichier, à la piste et à la file doivent rester valides pendant la session ; l'arrêt ferme définitivement cette file.\n- Limite : seul PCM S16LE non compressé est décodé à ce stade. Aucun décodage AAC/MP3/Opus/H.264/HEVC, synchronisation audio/vidéo ou lecture complète de film n'est fourni.\n\n## Version 0.17.0 — position audio matérielle Windows

- Ajout de la lecture de l'horloge matérielle WASAPI (`IAudioClock`) pour convertir les ticks du périphérique en frames réellement jouées.
- Le contrat audio portable expose la position jouée ; les plateformes sans compteur matériel l'indiquent explicitement.
- Tests du contrat de position indisponible lorsque la sortie n'est pas démarrée.
- Limite : le compteur n'est pas encore raccordé à la timeline audio ni à la synchronisation vidéo. Pas encore de lecture de films compressés ni de pont vers le player.

## Étape 0.14.0 — sortie audio native AUREL (Windows)
- Ajout d'une interface C++ portable `AudioOutput` pour envoyer des échantillons float32 entrelacés à la sortie audio du système.
- Ajout d'un backend Windows WASAPI en mode partagé : ouverture du périphérique par défaut, validation du format et soumission des échantillons par tampon.
- Les autres plateformes utilisent un backend explicite indiquant que la sortie native n'y est pas encore disponible.
- Tests du format audio et du rejet d'un format invalide.
- Limite : la sortie n'est pas encore raccordée aux paquets MKV/MP4 ni au décodeur PCM. WASAPI demande pour le moment un format float32 exactement accepté par le périphérique ; rééchantillonnage et conversion de canaux restent à faire. Aucune lecture de film n'est encore possible.

## Étape 0.13.0 — premier décodeur audio AUREL
- Ajout d'un décodeur logiciel PCM S16LE indépendant : conversion des échantillons 16 bits signés little-endian vers des flottants normalisés, avec validation des canaux et de l'alignement des trames.
- Tests dédiés pour les valeurs limites, l'endianess, les entrées vides et les données invalides.
- Il s'agit de PCM non compressé : aucun codec compressé (AAC/MP3/Opus, etc.), aucune sortie audio et aucune lecture réelle ne sont encore fournis.

## Étape 0.12.0 — pipeline de paquets MP4/MKV
- Ajout des adaptateurs `demux_matroska_to_queue` et `demux_mp4_to_queue` pour alimenter directement la file bornée avec les paquets extraits des conteneurs.
- La contre-pression de la file est propagée au démultiplexeur ; le consommateur doit être exécuté en parallèle pour éviter de bloquer lorsque la file est pleine.
- Les tests MKV et MP4 vérifient maintenant le parcours démultiplexeur → file → consommateur. Aucun décodage ou rendu n’est encore fourni.

## Étape 0.11.0 — files de paquets bornées
- Ajout d'une file thread-safe limitée par nombre de paquets et par volume d'octets ; elle applique une contre-pression au lieu de laisser la mémoire croître sans limite.
- Arrêt propre des producteurs/consommateurs, retrait FIFO, vidage et rejet des paquets dépassant la limite configurée.
- Le raccordement du démultiplexage aux consommateurs, les décodeurs audio/vidéo et la lecture ne sont pas encore disponibles.

## Étape 0.10.0 — démultiplexage Matroska et paquets communs
- Ajout de la structure commune `MediaPacket` : identifiant/type de piste, codec, timestamp et durée en nanosecondes, indicateur de keyframe et plages de frames.
- Ajout du visiteur `visit_matroska_packets`, qui convertit les Clusters un par un, associe les paquets aux métadonnées des pistes et applique automatiquement `TimecodeScale` et `DefaultDuration`.
- Le test de parcours MKV vérifie maintenant la conversion d'un bloc en paquet commun et l'application de la durée par défaut.
- Ajout également de `visit_mp4_packets`, qui transforme les samples MP4 indexés en paquets communs avec offsets, tailles, PTS, durées et points de synchronisation.
- Les MP4 fragmentés, les files de paquets bornées, les décodeurs et le pont vers le serveur ne sont pas encore réalisés.

## Nouveau moteur multimédia natif AUREL

Le moteur multimédia tiers et ses appels ont été retirés du serveur et de l'installateur : aucune installation de FFmpeg/FFprobe n'est demandée ni utilisée. Étape 0.8.0 : analyse des métadonnées MP4/MKV, indexation des échantillons MP4, analyse des blocs Matroska et visiteur de Clusters en flux pour limiter la mémoire retenue. Cinq suites CTest couvrent les lectures concurrentes, les pistes MP4/MKV, le lacing, les timestamps et le parcours du Segment. Le serveur et le player ne disposent pas encore du pont natif ni de décodeurs audio/vidéo ; la lecture MKV/MP4 native n'est donc pas encore opérationnelle. Les sous-titres externes VTT/SRT restent pris en charge.

## Optimisation du moteur natif — Matroska en flux
- Le scanner MKV expose maintenant un visiteur qui transmet un Cluster à la fois, permettant au futur démultiplexeur d'alimenter des files bornées sans conserver l'ensemble des paquets du film.
- Le callback peut interrompre le parcours ; le scanner de collecte existant reste disponible pour les tests.
- Cette étape améliore la stratégie mémoire mais ne fournit pas encore de décodage ni de lecture vidéo. Les timecodes doivent encore être normalisés et le pont serveur/C++ reste à construire.

## Nouveau moteur multimédia natif AUREL

Le moteur multimédia tiers et ses appels ont été retirés du serveur et de l’installateur : aucune installation de FFmpeg/FFprobe n’est demandée ni utilisée. Le projet C++ indépendant se trouve dans `native-media/`. Étape 0.7.0 : analyse des métadonnées MP4/MKV, indexation des échantillons MP4, analyse des blocs Matroska et lecture des Clusters bornés. Cinq suites CTest couvrent les lectures concurrentes, les pistes MP4/MKV, le lacing, les timestamps et l’analyse du Segment Matroska. La page du player interroge maintenant l’API AUREL pour l’état des pistes audio ; elle n’affiche plus d’instruction d’installation FFmpeg. Le pont entre le serveur Node.js et la bibliothèque C++, le démultiplexage continu, les décodeurs audio/vidéo natifs, la sélection effective des pistes, la synchronisation et le rendu restent à construire. Ce code n’est donc pas encore un lecteur vidéo autonome. Les sous-titres externes VTT/SRT restent pris en charge.

## Optimisation — analyses des bibliothèques
- Les résultats du scan des dossiers médias sont maintenant conservés temporairement en mémoire pendant 15 secondes. Revenir rapidement sur une bibliothèque ne relance donc pas immédiatement une lecture complète des dossiers et un nouveau contrôle de chaque fichier.
- Les demandes simultanées pour une même bibliothèque partagent le même scan en cours au lieu de lancer plusieurs parcours disque en parallèle.
- Le cache est limité à 40 bibliothèques et reste temporaire : les fichiers nouvellement ajoutés apparaissent après l'expiration du délai, sans modifier ni déplacer les médias ni les données persistantes.
- Cette optimisation réduit les accès disque et le travail CPU lors de la navigation répétée. Elle ne modifie pas le transcodage, la qualité vidéo ou les réglages audio.
- Vérification du code à effectuer par le workflow Windows ; mesures de consommation et test réel sur le PC restent nécessaires.

## Correctif lecteur — chargement des nouveaux flux vidéo
- Le lecteur installe maintenant les écouteurs `loadedmetadata` et `error` avant de changer la source et de lancer le chargement. Cela évite de manquer un événement rapide pendant le remplacement du flux.
- Un délai maximal de 90 secondes évite qu'un changement de source reste bloqué indéfiniment ; les erreurs média incluent désormais leur code lorsque le navigateur le fournit.
- Ce correctif concerne le chargement du flux direct, le mode de conversion et le changement de piste audio. Il ne remplace pas un test réel de lecture MKV/MP4 sur Windows.

## Correctif lecteur — barre de progression après changement de langue
- Le mode compatibilité ne renvoie plus un MP4 fragmenté en flux continu sans durée finale. AUREL prépare un fichier MP4 complet pour la piste audio choisie, puis le sert avec les requêtes HTTP Range habituelles.
- La durée totale du film reste ainsi connue du lecteur et la barre de progression peut être déplacée librement après un changement de langue.
- Les conversions terminées sont mises en cache dans `data/transcodes` pour éviter de reconvertir le même film et la même piste à chaque lecture. Cela utilise de l'espace disque et la première conversion peut prendre un certain temps avant le démarrage de la lecture.
- Vérification effectuée sur le code GitHub uniquement ; test réel avec un fichier MKV et lecture sur Windows encore nécessaire.

## Historique 1.15.0 — ancienne lecture par composant externe (retirée)
- Ancienne fonction liée à un moteur multimédia externe : retirée. Son remplacement natif AUREL reste à implémenter et à valider.
- Le menu Audio conserve son bouton existant et affiche les pistes trouvées avec des libellés plus complets ; les changements de piste valident qu'il s'agit bien d'une piste audio et conservent la position de lecture.
- Le transcodage sans choix explicite utilise la piste marquée par défaut dans le fichier, ou la première piste audio si aucun marqueur n'existe.
- Ancienne fonction liée à un moteur multimédia externe : retirée. Son remplacement natif AUREL reste à implémenter et à valider.
- Ancienne fonction liée à un moteur multimédia externe : retirée. Son remplacement natif AUREL reste à implémenter et à valider.
- Ancienne fonction liée à un moteur multimédia externe : retirée. Son remplacement natif AUREL reste à implémenter et à valider.
- Vérification du code et de la configuration dans GitHub uniquement. La compilation Windows et le test avec plusieurs vrais MKV et pistes audio doivent encore réussir avant de déclarer le correctif validé sur le PC.


## Interface principale — thème Cinema Black & Electric Blue
- Première passe visuelle du thème principal : fond noir cinéma, accents bleu électrique, navigation plus contrastée, recherche affinée et commandes de bannière harmonisées.
- Les rangées de contenus restent horizontales et les cartes de l'accueil conservent un format panoramique 16:9 ; la bannière dynamique, la recherche, les liens de détails, la lecture et la progression existants ne sont pas remplacés.
- Harmonisation des accents bleus sur les pages Films, Séries et détails via des règles CSS ciblées. Aucune API, donnée utilisateur, bibliothèque ou logique de lecture n'a été modifiée.
- Les entrées « Ma liste » et « Historique » restent visuellement non actives tant que leurs fonctions ne sont pas implémentées ; elles ne sont pas présentées comme opérationnelles.
- Vérification du changement dans le dépôt uniquement. Le rendu responsive et les parcours réels doivent encore être contrôlés dans le navigateur sur le PC Windows.

## Mises à jour automatiques de AUREL Media
- AUREL Control vérifie les dernières versions publiées dans les Releases du dépôt GitHub officiel au lancement.
- Lorsqu'une version plus récente est disponible, l'application télécharge l'installateur Windows officiel et lance la mise à jour en mode silencieux, puis relance AUREL Control.
- Les versions sont publiées automatiquement par GitHub Actions avec un numéro unique ; le runtime Node.js, le serveur et l'interface web sont inclus dans chaque installateur.
- Les fichiers du programme sont remplacés dans le dossier d'installation, mais les données, le compte AUREL ID, les paramètres et les bibliothèques restent dans le dossier local AUREL Media data. Les dossiers contenant les médias ne sont pas déplacés.
- La vérification nécessite une connexion Internet. Si GitHub est inaccessible, AUREL Control continue sans installer de mise à jour.
- Cette fonction doit encore être validée sur un PC Windows réel, notamment le téléchargement, l'installation silencieuse et la conservation des données.
## Version 1.14.1 — correction du chemin de préparation de l'installateur
- Correction du workflow Windows : AUREL Control, le runtime Node.js, le serveur et l'interface web sont maintenant tous préparés dans `installer/staging`, le dossier attendu par Inno Setup.
- Le nom de sortie passe à `AUREL-Media-Setup-1.14.1.exe`.
- La correction doit être confirmée par une nouvelle compilation GitHub Actions ; l'installation et le démarrage réels sur Windows restent à tester.

## Version 1.14.0 — installation Windows complète sans fichier BAT
- Suppression de `start-aurel.bat` : AUREL Control devient le point d'entrée graphique unique. Le script PowerShell de sauvegarde historique est également retiré ; les sauvegardes ZIP sont désormais gérées directement par l'application Windows.
- Ajout de `installer/AUREL.iss` et du workflow GitHub Actions `Build AUREL Windows Installer` pour produire un installateur Windows x64 `AUREL-Media-Setup-1.14.0.exe`.
- L'installateur copie l'application AUREL Control, le serveur Node, l'interface web et un runtime Node.js 22.16.0 dans le dossier d'installation de l'utilisateur ; aucune installation séparée de Node.js ni de .NET n'est requise.
- L'installation crée automatiquement `%LOCALAPPDATA%\\AUREL Media\\data` et `Documents\\AUREL Media Backups`, puis propose de lancer AUREL Control.
- Les fichiers du programme sont installés dans `%LOCALAPPDATA%\\Programs\\AUREL Media`. Les données utilisateur restent dans `%LOCALAPPDATA%\\AUREL Media\\data`, séparées du programme ; la désinstallation ne supprime pas ce dossier de données ni les dossiers médias choisis dans les bibliothèques.
- AUREL Control utilise d'abord le runtime Node livré dans `runtime`, réalise les sauvegardes ZIP sans PowerShell, conserve les 20 plus récentes et garde la vérification de syntaxe, le suivi du processus et les journaux.
- L'installateur Windows x64 est en cours de construction via GitHub Actions. La compilation de l'EXE seule ne suffit pas : il faut confirmer la réussite du workflow installateur, puis effectuer un essai réel d'installation, de démarrage, d'arrêt, de mise à jour et de conservation des données sur Windows avant de déclarer le produit validé.

## Version 1.13.0 — nouvelle application Windows AUREL Control
- Ajout du projet Windows Forms .NET 8 `AUREL.Control` pour fournir une interface graphique de gestion du serveur, à la place des commandes PowerShell imbriquées du lanceur historique.
- L'interface permet de démarrer, arrêter, surveiller et ouvrir AUREL Media, créer le compte AUREL ID initial, lancer une sauvegarde manuelle et consulter les journaux.
- Le démarrage vérifie la présence de Node.js 20+, contrôle la syntaxe du serveur, évite une seconde instance si l'API répond déjà et effectue la sauvegarde automatique existante avant lancement.
- Le processus lancé est suivi avec son PID, son heure de création et le chemin de l'exécutable Node afin de refuser un arrêt si le PID a été réutilisé par un autre processus.
- AUREL Control recherche automatiquement le dossier du serveur dans ses dossiers parents. Place l'EXE dans le dossier racine AUREL, à côté de `server` et `web`.
- Ajout du workflow GitHub Actions `Build AUREL Control` qui publie un EXE Windows x64 autonome .NET 8 en artefact téléchargeable. L'EXE ne nécessite pas l'installation du runtime .NET ; Node.js 20+ reste requis pour le serveur.
- Les données restent dans `%LOCALAPPDATA%\\AUREL Media\\data` et les sauvegardes dans Documents ; le projet ne déplace ni ne supprime les bibliothèques ou les médias.
- `start-aurel.bat` est conservé temporairement comme solution de secours pendant la validation de l'EXE. Le retrait du BAT ne sera envisagé qu'après un essai réel réussi sur le PC Windows.
- Validation actuelle : fichiers et workflow ajoutés au dépôt. La compilation GitHub Actions et le test de démarrage/arrêt sur Windows doivent encore être confirmés ; aucune garantie d'absence totale de bugs n'est avancée.

## Version 1.12.25 — correction robuste du diagnostic Windows
- Simplification du message de statut du processus après un délai de démarrage : suppression des guillemets imbriqués et de l’apostrophe qui pouvaient casser l’analyse de la commande PowerShell dans `cmd.exe`.
- Le diagnostic continue d’afficher les journaux du serveur et indique si le processus Node est toujours actif ou s’est terminé.
- Correction limitée au lanceur et à sa documentation ; aucune donnée, bibliothèque ou média n’est modifié. Le redémarrage doit être retesté sur le PC Windows.

## Version 1.12.24 — refonte hybride du lecteur AUREL
- Recomposition de `web/player.html` autour d'un lecteur cinéma plein écran : suppression de la grande carte d'information superposée à la vidéo et hiérarchie plus discrète pour le titre et l'état de lecture.
- Nouveau traitement Liquid Glass pour les commandes, avec surfaces translucides, flou, bordures fines, états au survol et adaptation aux zones de sécurité mobiles.
- La vidéo occupe toute la scène sans être étirée (`object-fit: contain`), tandis que les commandes restent masquées automatiquement pendant la lecture et réapparaissent à l'interaction.
- Conservation des identifiants et des scripts existants : lecture/pause, avance/recul de 10 secondes, volume, recherche, aperçu d'image, plein écran, reprise et sauvegarde de progression, pistes audio, sous-titres, vitesse et transcodage restent reliés aux mêmes fonctions.
- Aucun changement aux API serveur, aux comptes, aux bibliothèques, aux médias ou aux données persistantes.
- Vérification statique des références HTML/JavaScript et du CSS ; l'élément de compatibilité utilisé par le script de commandes est conservé hors écran pour éviter une référence DOM manquante. Test visuel et de lecture réel sur le PC Windows encore requis.

## Version 1.12.23 — correction du diagnostic d’arrêt
- Correction d’une apostrophe non échappée dans la commande PowerShell exécutée lorsque le serveur ne répond pas après 30 secondes ; cette erreur empêchait l’affichage du diagnostic.
- Le message de statut du processus utilise maintenant une chaîne PowerShell correctement délimitée.
- Correction ciblée du lanceur uniquement ; aucun fichier de données, compte, bibliothèque ou média n’est modifié. Vérification syntaxique Windows encore nécessaire sur le PC.

## Version 1.12.22 — suppression de l’ancienne interface
- Suppression de l’ancien écran multimédia historique `web/index.html` et de son script de redirection devenu inutile `web/app.js`.
- La racine du serveur (`http://localhost:8096/`) ouvre désormais directement la nouvelle interface `home.html` ; la vérification AUREL ID du serveur continue de rediriger les visiteurs non connectés vers `account.html`.
- Les pages modernes Accueil, Films, Séries et Administration sont conservées. La feuille `style.css` reste en place car elle contient aussi les styles utilisés par la nouvelle interface.
- Vérification du changement dans le code GitHub ; le rendu doit encore être confirmé sur le PC après redémarrage du serveur et actualisation du navigateur.

## Version 1.12.21 — fiabilisation du lancement Windows
- Le lanceur résout maintenant explicitement le chemin de `node.exe` et du fichier `server/server.mjs`, puis démarre le serveur avec le dossier du dépôt comme répertoire de travail.
- Les fichiers `server.log` et `server-error.log` sont créés/vidés avant le lancement afin que leur présence ne dépende pas de la première sortie du processus.
- Les erreurs PowerShell de création du processus sont affichées directement ; le contrôle après 30 secondes affiche aussi si le PID enregistré est toujours actif.
- La vérification de syntaxe utilise le chemin absolu du serveur. Le menu et le point d'entrée unique `start-aurel.bat` sont conservés.
- Modification vérifiée statiquement dans le dépôt ; le test de démarrage doit être confirmé sur le PC Windows.

## Version 1.12.20 — correction du démarrage Windows
- Suppression d'une déclaration en double de `copyMissing` dans `server/server.mjs`, qui provoquait `SyntaxError: Identifier 'copyMissing' has already been declared` et empêchait Node.js de démarrer.
- Le lanceur conserve la vérification syntaxique et les journaux ajoutés en version 1.12.19.

## Version 1.12.19 — diagnostic du démarrage Windows
- Le lanceur vérifie la syntaxe de `server/server.mjs` avant de lancer Node.js.
- Les sorties standard et erreurs du serveur sont conservées dans `server.log` et `server-error.log` dans le dossier de données AUREL.
- Le délai de contrôle de disponibilité passe de 15 à 30 secondes ; en cas d'échec, les dernières lignes des journaux sont affichées directement dans la console du lanceur.
- Le processus est lancé en arrière-plan sans fenêtre console séparée, pour que les erreurs restent consultables dans les journaux.
- Cette correction améliore le diagnostic ; il reste nécessaire de lire les journaux produits sur le PC concerné pour identifier une éventuelle erreur propre à son environnement.

## Version 1.12.18 — sauvegardes automatiques des données
- Ajout d'une sauvegarde ZIP automatique du dossier de données avant chaque démarrage du serveur, lorsque des données existent et que le serveur est arrêté.
- Ajout d'une option de sauvegarde manuelle dans le menu du lanceur unique ; elle refuse de copier les données pendant que le serveur fonctionne afin d'éviter une archive incohérente.
- Les archives contiennent le compte AUREL ID, ses sessions/appareils, les bibliothèques configurées, le token TMDB, le cache et la progression de lecture. Les fichiers média eux-mêmes restent dans leurs dossiers d'origine et ne sont pas inclus.
- Emplacement par défaut : « Documents\\AUREL Media Backups » ; le dossier peut être déplacé via la variable d'environnement `AUREL_BACKUP_DIR`.
- Conservation des 20 sauvegardes ZIP les plus récentes ; une erreur de sauvegarde automatique bloque le démarrage du serveur pour éviter de continuer sans protection.
- La sauvegarde locale protège contre la suppression du dossier de l'application, mais pas contre une panne du disque ou la perte du PC : copier périodiquement les ZIP sur un disque externe reste recommandé.
- Le script PowerShell est un helper interne appelé par `start-aurel.bat` ; aucun second lanceur utilisateur n'est ajouté.

## Version 1.12.17 — données préservées lors des mises à jour
- Déplacement du stockage persistant hors du dossier de l'application : sous Windows, les données sont enregistrées dans `%LOCALAPPDATA%\\AUREL Media\\data` ; sur les autres systèmes, dans le répertoire de données utilisateur standard.
- Le lanceur unique `start-aurel.bat` définit explicitement ce répertoire pour chaque démarrage ; les lancements directs utilisent le même emplacement par défaut.
- Migration automatique et non destructive de l'ancien dossier `data/` du projet vers le nouveau stockage : les fichiers déjà présents dans la destination ne sont jamais écrasés.
- Le compte AUREL ID, les sessions/appareils, les chemins des bibliothèques, le token TMDB, le cache de métadonnées et la progression de lecture utilisent désormais ce stockage persistant.
- Les dossiers de films/séries eux-mêmes ne sont ni déplacés ni copiés : AUREL conserve les chemins des dossiers que l'utilisateur a sélectionnés.
- Une mise à jour des fichiers de l'application ne doit donc plus supprimer la configuration. Une sauvegarde indépendante du dossier de données reste recommandée avant une réinstallation Windows ou un changement de PC.
- Vérification statique des chemins et de la migration ; essai réel de mise à jour sur Windows encore nécessaire.

## Version 1.12.16 — affiche à droite, texte à gauche
- Correction de la composition du bandeau d'accueil : le texte, le titre et les boutons restent à gauche ; la petite affiche du film est replacée à droite.
- Bannière encadrée et plus équilibrée, avec profondeur légère sur l'affiche et dégradés pour garder la lisibilité du texte.
- Adaptation mobile : affiche en haut à droite et texte en bas, sans inverser les côtés sur grand écran.
- Correction CSS uniquement ; le carrousel et les données TMDB ne changent pas. Vérification visuelle réelle encore nécessaire.

## Version 1.12.15 — bannière d'accueil rééquilibrée
- Repositionnement du contenu principal de la bannière vers la droite sur grand écran, avec une composition plus équilibrée entre le texte et l'affiche.
- Bannière plus large visuellement, encadrée avec des coins arrondis, une profondeur discrète et des dégradés qui gardent le texte lisible.
- Adaptation spécifique aux tablettes et téléphones : contenu en bas, visuel secondaire en haut à droite et commandes accessibles.
- Aucun changement aux données TMDB, au carrousel, aux boutons Lecture/Informations ou aux routes de lecture.
- Modification CSS uniquement ; rendu réel à vérifier après actualisation du navigateur.

## Version 1.12.14 — jumelage Android TV plus clair
- Amélioration de l'écran de jumelage existant : code à six chiffres affiché en grand, compte à rebours actualisé chaque seconde et indication explicite après expiration.
- Ajout d'une action pour générer un nouveau code et d'un retour direct à la médiathèque ; le code reste à usage unique et sa validité est toujours contrôlée par le serveur (cinq minutes).
- Aucun second système de jumelage n'est ajouté : les routes AUREL ID existantes sont réutilisées.
- Compilation Android TV déclenchée par GitHub Actions ; le test sur un téléviseur physique reste nécessaire.

## Version 1.12.13 — connexion réelle au site AUREL
- Ajout de `/account.html` et `/account.js` : page dédiée à la création initiale du compte propriétaire et à la connexion AUREL ID.
- Formulaires avec validation de l'identifiant, mot de passe de 12 caractères minimum et confirmation du mot de passe.
- Connexion via les routes AUREL ID existantes ; session de navigateur conservée dans `sessionStorage` et déconnexion disponible.
- Après connexion, raccourcis vers la médiathèque et le panneau d'administration.
- Ajout du lien « Mon compte » à la navigation Films et Séries ; l'accueil possédait déjà ce lien.
- Important : AUREL ID actuel prend en charge un seul compte propriétaire. La création initiale reste limitée au PC serveur ; ce n'est pas encore un système d'inscription publique multi-utilisateurs ni de profils familiaux.
- La connexion web reçoit un cookie de session `HttpOnly` et `SameSite=Lax`, inaccessible au JavaScript du site ; il expire avec la session AUREL ID.
- Le serveur accepte ce cookie pour les API protégées et les flux vidéo du navigateur. Les pages HTML de la médiathèque redirigent vers `/account.html` si le navigateur distant n'est pas connecté ; le PC local conserve son accès d'administration.
- La déconnexion révoque la session côté serveur et efface le cookie. Les jetons Bearer Android TV restent pris en charge.
- Les tests automatisés AUREL ID repassent avec succès sur GitHub Actions après correction de la compatibilité du cookie avec les tests ; l'essai réel Windows/navigateur et la vérification réseau restent à effectuer.
- Sur le PC serveur, ouvrir `http://localhost:8096/account.html`. Ne pas exposer directement le port 8096 sur Internet ; utiliser le VPN privé prévu.

## Version 1.12.11 — centre d'administration AUREL ID
- Ajout au panneau local `/admin.html` d'une section AUREL ID : création initiale du compte propriétaire, connexion administrateur et affichage de l'état du compte.
- Ajout de la génération d'un code de jumelage à six chiffres avec compte à rebours de cinq minutes et copie du code.
- Ajout de la liste des appareils autorisés, de leur dernière activité et de la révocation individuelle des sessions.
- Le jeton d'administration du navigateur est conservé dans `sessionStorage` pour la session de l'onglet, puis effacé à la déconnexion ; aucun mot de passe n'est conservé dans le navigateur.
- Les routes AUREL ID existantes sont réutilisées ; aucune nouvelle base de comptes ni aucun service externe n'est ajouté.
- Interface adaptée aux écrans mobiles. Tests visuels et essais réels sur PC Windows encore nécessaires.

## Version 1.12.10 — tests automatisés AUREL ID
- Ajout de tests Node.js couvrant la création initiale locale, le refus d'une seconde création, la persistance après redémarrage, la connexion, le jumelage à usage unique et la révocation d'un téléviseur.
- Ajout de la commande `npm test` et d'un workflow GitHub Actions dédié qui exécute les tests à chaque modification du serveur ou de ses tests.
- Renforcement de la création initiale pour empêcher deux requêtes simultanées de créer/remplacer le compte propriétaire.
- Validation stricte du code de jumelage : exactement six chiffres.
- La file d'écriture JSON récupère maintenant après une erreur ponctuelle au lieu de rester bloquée pour toutes les sauvegardes suivantes.
- Les tests automatisés sont ajoutés ; leur résultat GitHub Actions doit être vérifié avant de considérer cette étape validée. Les tests sur PC Windows et téléviseur physique restent nécessaires.

## Version 1.12.9 — correction du lanceur unique
- Correction du retour des sous-routines du menu : le démarrage du serveur rend maintenant correctement la main au menu, y compris lorsqu'il est déclenché automatiquement pendant la configuration AUREL ID.
- Le choix « Démarrer le serveur » utilise le même lanceur central ; la configuration AUREL ID continue après le démarrage réussi au lieu d'être interrompue.
- Suppression du saut de menu redondant. Le dépôt conserve un seul point d'entrée Windows : `start-aurel.bat`; les anciens scripts séparés AUREL ID restent absents.
- Vérification statique du flux de commandes et de la documentation. Le test réel doit encore être effectué sur Windows avec Node.js installé.

## Version 1.12.8 — un seul lanceur Windows
- Regroupement du démarrage du serveur, de la création initiale AUREL ID, du contrôle d'état, de l'ouverture locale et de l'arrêt dans `start-aurel.bat`.
- Le lanceur vérifie Node.js 20+, démarre le serveur dans une fenêtre réduite, attend sa disponibilité et évite de lancer une seconde instance si l'API répond déjà.
- La configuration AUREL ID est intégrée directement au lanceur : le mot de passe est demandé en saisie masquée et aucun deuxième compte n'est créé si AUREL ID est déjà configuré.
- Suppression des anciens lanceurs séparés `setup-aurel-id.bat` et `setup-aurel-id.ps1` pour ne garder qu'un seul fichier de démarrage à utiliser.
- Choix du format BAT pour cette étape : il ne nécessite pas de compilation ni de dépendance supplémentaire. Un EXE autonome et signé pourra être produit séparément si une vraie installation Windows est souhaitée.
- Vérification statique du script et de la documentation ; exécution réelle sur Windows du poste utilisateur à confirmer.

## Version 1.12.7 — reconnexion automatique et session protégée sur TV
- Après une première connexion ou un jumelage, l'application conserve l'adresse du serveur et le jeton AUREL ID dans le stockage chiffré Android Keystore via AndroidX Security Crypto.
- Au prochain démarrage, elle vérifie la session auprès du serveur puis rouvre directement la médiathèque sans demander à nouveau identifiant, mot de passe ou code si la session est encore valide.
- Une session expirée ou révoquée efface les informations locales et ramène à l'écran de connexion ; la déconnexion efface également les données chiffrées.
- Le serveur reste l'autorité pour l'expiration (30 jours) et la révocation des appareils ; aucun service de compte externe n'est utilisé.
- Compilation Android TV à confirmer par GitHub Actions ; test réel sur téléviseur non effectué.

## Version 1.12.6 — précision de la reprise Android TV
- Correction de la conversion de la position sauvegardée : le serveur stocke les secondes, tandis qu'ExoPlayer attend des millisecondes ; la reprise conserve maintenant aussi les fractions de seconde.
- Vérification statique du format envoyé et relu par les deux côtés ; compilation CI à confirmer.

## Version 1.12.5 — reprise de lecture sur Android TV
- Le lecteur Android TV consulte maintenant la progression déjà enregistrée par le serveur avant de lancer un média et reprend à la dernière position sauvegardée.
- La progression est envoyée périodiquement pendant la lecture, puis lors du retour au catalogue, de la mise en arrière-plan et de la fermeture de l'activité.
- Réutilisation des routes `/api/playback` et du fichier de progression déjà présents : aucun second système d'historique ni nouvelle base n'est créé.
- La progression reste partagée dans la médiathèque AUREL actuelle, comme sur l'interface existante ; la séparation par profils n'est pas encore implémentée.
- Vérification statique des appels et du cycle de vie ; compilation et essai réel sur Android TV à confirmer.

## Version 1.12.4 — alignement de la compilation Android TV
- Correction de la cible JVM : Java et Kotlin compilent maintenant tous deux en version 21, comme le JDK utilisé par le workflow Android TV.
- Le premier build GitHub Actions avait atteint la compilation Kotlin puis échoué uniquement sur une incompatibilité de cibles JVM (Java 8 contre Kotlin 21) ; ce réglage corrige cette cause.
- La progression de lecture existe déjà côté serveur (`/api/playback`) mais n'est pas encore intégrée dans le lecteur Android TV ; cette synchronisation reste à ajouter.
- Compilation à relancer pour confirmer la génération de l'APK.

## Version 1.12.3 — jumelage et gestion des téléviseurs
- Ajout dans l'application Android TV d'une commande pour générer un code de jumelage à six chiffres valable cinq minutes afin d'autoriser un autre téléviseur.
- Ajout d'un écran de gestion des appareils connectés avec possibilité de révoquer un appareil ; la révocation supprime ses sessions AUREL ID.
- Le téléviseur peut toujours se connecter directement avec l'identifiant et le mot de passe du compte propriétaire.
- Vérification statique des appels API et de la structure Kotlin ; compilation et test réel sur téléviseur à effectuer.

## Version 1.12.2 — préparation de compilation et accès distant privé
- Ajout d'un workflow GitHub Actions manuel/automatique pour compiler l'APK Android TV et publier le fichier comme artefact de build.
- Ajout du guide `docs/REMOTE-ACCESS.md` pour une architecture WireGuard auto-hébergée, sans compte cloud AUREL ni exposition du port 8096.
- Harmonisation de l'encodage du sel scrypt entre la création et la vérification du mot de passe AUREL ID.
- Le VPN reste à configurer sur le routeur et le PC ; l'adresse publique/CGNAT doit être vérifiée avant de générer la configuration. Aucun port Internet n'est ouvert par ce dépôt.
- Compilation Android et tests sur appareils réels non exécutés dans cette étape.

## Version 1.12.1 — première application Android TV native
- Création du projet Android natif dans `android-tv/` (Kotlin, lancement Android TV/Google TV, navigation à la télécommande et lecteur Media3/ExoPlayer).
- L'application peut se connecter au serveur AUREL avec AUREL ID, ou réclamer un code de jumelage à six chiffres généré depuis un appareil déjà connecté.
- Ajout de l'affichage des bibliothèques, du catalogue de fichiers et du démarrage de la lecture en envoyant le jeton AUREL ID également à la requête vidéo.
- Ajout de `setup-aurel-id.bat` et `setup-aurel-id.ps1` pour créer le premier compte propriétaire directement sur le PC Windows, sans service externe.
- Cette version est une base native à compiler et tester : APK de production, QR code, reprise de lecture synchronisée par compte, profils multiples et interface TV complète restent à finaliser.
- Accès distant : les API distantes sont protégées par AUREL ID, mais le tunnel VPN WireGuard et sa configuration routeur ne sont pas encore installés. Ne pas ouvrir le port 8096 directement sur Internet.
- Vérifications statiques du backend et de la structure du projet Android ; compilation Gradle, test sur Android TV réel et lecture vidéo à valider.

## Version 1.12.0 — première base privée AUREL ID
- Ajout du module serveur `server/aurel-id.mjs` : création locale du compte propriétaire, mots de passe hachés avec scrypt et sel aléatoire, sessions opaques à durée limitée et stockage des empreintes de jetons uniquement.
- Ajout des routes AUREL ID : état du compte, configuration initiale depuis le PC, connexion, déconnexion, identité de session, liste/révocation des appareils et codes de jumelage à six chiffres à usage unique (validité de cinq minutes).
- Les API de bibliothèque, catalogue, progression et lecture exigent désormais un jeton AUREL ID depuis un appareil distant. Le PC local conserve son accès d'administration pour ne pas interrompre l'interface actuelle.
- Les données d'identité sont conservées dans `data/aurel-id.json`, hors du dépôt grâce à l'exclusion du dossier `data/`. Aucun service de compte cloud ni base externe n'est ajouté.
- Sécurité : limitation des tentatives de connexion/jumelage, comparaison de hachage en temps constant, sessions expirables et fichiers écrits de manière atomique.
- Important : cette étape fournit le backend AUREL ID et la protection des API distantes, pas encore l'application Android TV native, l'écran de connexion TV ni le tunnel réseau distant. Ne pas exposer directement le port HTTP 8096 sur Internet ; le réseau privé sécurisé sera traité dans l'étape de déploiement.
- Vérification statique du code ; installation, connexion réelle, jumelage multi-appareils et tests réseau restent à valider sur le PC serveur.

## Version 1.11.7 — accueil AUREL plus cinématographique
- Clarification du bandeau principal : remplacement de « AUREL ORIGINAL » par « VOTRE MÉDIATHÈQUE », pour ne pas laisser croire que les contenus sont des productions originales.
- Renforcement de la hiérarchie visuelle du héros : titre et résumé mieux cadrés, affiche mise en relief avec profondeur et ombre, tout en conservant les commandes, la navigation et les actions existantes.
- Harmonisation des rangées de l’accueil : cartes panoramiques 16:9, titres et années plus lisibles, espacements et flèches de défilement affinés.
- Ajustements dédiés aux écrans tactiles et aux petits écrans ; aucune route API ni logique de lecture n’est modifiée.
- Vérification statique du HTML et des règles CSS ; rendu réel à confirmer sur le PC et le téléphone.

## Version 1.11.6 — récupération des affiches et bannières TMDB
- Amélioration de l'identification TMDB : les résultats sont classés selon la proximité du titre et l'année, au lieu de prendre systématiquement le premier résultat.
- Récupération de plusieurs affiches et images panoramiques disponibles dans les images TMDB, avec priorité au français, à l'anglais puis aux visuels sans langue.
- Ajout de listes d'images alternatives dans les métadonnées mises en cache ; la version du cache est renouvelée pour recalculer les anciennes fiches.
- Sur l'accueil et le catalogue Films, AUREL essaie automatiquement une autre image si la première URL ne répond pas, puis affiche un visuel AUREL de secours.
- Le bandeau d'accueil essaie les images panoramiques suivantes si la première ne charge pas ; l'affiche du bandeau dispose également de solutions de repli.
- Vérification statique du code et de la syntaxe ; disponibilité des images TMDB, vitesse réelle et rendu à confirmer sur le PC avec le token TMDB configuré.

## Version 1.11.5 — barre de navigation supérieure affinée
- Réduction de la hauteur de la barre noire d’accueil à 58 px sur grand écran et 52 px sur mobile.
- Réduction et réalignement du logo AUREL, des menus et du champ de recherche pour une navigation plus légère et équilibrée.
- Conservation du fond noir translucide, du flou discret et du soulignement violet de la page active.
- Vérification statique des règles CSS ; rendu réel à confirmer après redémarrage et actualisation forcée.

## Version 1.11.4 — grand bandeau d’accueil plus cinématographique
- Agrandissement du bandeau panoramique pour qu’il occupe davantage la hauteur de l’écran, avec l’image TMDB en couverture plutôt qu’en image contenue.
- Amélioration du cadrage, du contraste et des dégradés pour conserver une image immersive tout en gardant le texte lisible.
- Repositionnement du titre, du résumé et des boutons dans la partie basse gauche du visuel, avec adaptation aux téléphones.
- Conservation du carrousel de titres, des commandes et des liens de lecture existants.
- Vérification statique du CSS ; cadrage réel à confirmer sur le PC et le téléphone après actualisation.

## Version 1.11.3 — Top 10 horizontal et déplacé plus bas
- Déplacement de la rangée Top 10 après les rangées de contenu de l’accueil, au lieu de l’afficher juste sous le grand bandeau.
- Remplacement des affiches verticales du Top 10 par des visuels horizontaux au format paysage 16:9, avec classement et note TMDB conservés.
- Conservation du défilement horizontal, des liens vers les fiches locales et adaptation aux écrans mobiles.
- Vérification statique de la structure HTML et des règles CSS ; rendu réel à confirmer après redémarrage et actualisation forcée sur le PC.

## Version 1.11.2 — Refonte de la rangée Top 10
- Correction de la disposition des cartes : les affiches, titres et années sont maintenant empilés verticalement et alignés.
- Refonte des numéros de classement pour qu'ils restent lisibles derrière les affiches, avec une bordure lavande assortie à AUREL.
- Affinage des badges de note TMDB, des espacements, des effets au survol et du défilement horizontal.
- Adaptation spécifique aux petits écrans ; le classement, les notes et les liens vers les fiches restent inchangés.
- Vérification statique du CSS et des sélecteurs ; rendu réel à confirmer après actualisation sur le PC.

## Version 1.11.1 — Refonte visuelle AUREL
- Harmonisation visuelle de l’accueil, des catalogues Films/Séries et des fiches autour d’une interface cinéma sombre, noire et violette.
- Barre de navigation vitrée et fixe, grand bandeau plus cinématographique, boutons et indicateurs affinés.
- Affiches, Top 10, cartes de progression, grilles et fiches bénéficient d’espacements, bordures, ombres et animations cohérents.
- Ajustements responsive pour les petits écrans et prise en compte de `prefers-reduced-motion`.
- Les fonctionnalités existantes et les routes de lecture ne sont pas modifiées ; refonte principalement CSS pour limiter les risques de régression.
- Vérification statique des sélecteurs et de la structure CSS ; rendu à contrôler sur PC et téléphone après actualisation.

## Version 1.11.0 — Top 10 des films de la bibliothèque
- Ajout sur l’accueil d’une rangée Top 10 calculée à partir des notes TMDB des films réellement présents dans les bibliothèques AUREL ; les séries sont exclues.
- Classement par note décroissante, avec affichage du rang et de la note sur chaque affiche ; un clic ouvre la fiche locale du film.
- Les 60 médias récents sont enrichis en priorité pour afficher rapidement l’accueil, puis les autres films sont évalués en arrière-plan avec une concurrence limitée à trois requêtes simultanées. Les métadonnées déjà en cache sont réutilisées côté serveur.
- Les films sans correspondance TMDB ou sans note positive ne sont pas classés. Le classement peut prendre du temps lors du premier chargement d’une grande bibliothèque.
- Vérification syntaxique statique et contrôle des éléments HTML/CSS/JS ; classement réel à confirmer sur le PC avec un token TMDB configuré.

## Version 1.10.9 — Protection des bibliothèques
- Les opérations d’ajout (`POST /api/libraries`) et de retrait (`DELETE /api/libraries/:id`) exigent maintenant une connexion locale au PC serveur, comme la configuration TMDB.
- Une requête provenant d’un autre appareil du réseau reçoit HTTP 403 pour ces deux opérations ; la consultation des bibliothèques et la lecture des médias restent accessibles.
- L’administration des bibliothèques doit être ouverte sur le PC serveur via `http://localhost:8096/admin.html`.
- Cette protection limite les modifications à la machine hôte ; elle ne remplace pas un système de comptes et ne rend pas le serveur sûr pour une exposition sur Internet.
- Vérification syntaxique statique et contrôle des gardes d’accès ; test réseau réel à effectuer sur le PC serveur.

- Ancienne fonction liée à un moteur multimédia externe : retirée. Son remplacement natif AUREL reste à implémenter et à valider.
- Limitation à deux générations d'aperçus simultanées pour éviter que les déplacements rapides ou plusieurs lecteurs ne saturent le PC.
- Arrêt forcé d'une génération qui dépasse 15 secondes ; une demande trop volumineuse est interrompue au-delà de 2 Mo.
- Ancienne fonction liée à un moteur multimédia externe : retirée. Son remplacement natif AUREL reste à implémenter et à valider.
- Ancienne fonction liée à un moteur multimédia externe : retirée. Son remplacement natif AUREL reste à implémenter et à valider.

## Version 1.10.7 — Recherche élargie des bandes-annonces
- Les requêtes TMDB des films et séries demandent maintenant les vidéos en français, en anglais et sans langue indiquée, au lieu de dépendre uniquement de la langue de la fiche.
- Sélection prioritaire d'une bande-annonce YouTube en français, puis en anglais, puis sans langue ; une autre bande-annonce YouTube reste utilisée en dernier recours.
- Invalidation ciblée des anciennes métadonnées de films/séries en cache afin de récupérer à nouveau leurs vidéos avec les nouveaux critères.
- Vérification syntaxique statique et contrôle des paramètres TMDB ; disponibilité réelle des bandes-annonces à confirmer avec la clé TMDB et les titres du serveur.

## Version 1.10.6 — Actualisation de « Continuer à regarder »
- Actualisation des progressions même lorsque le catalogue de films et séries n'a pas changé, sans relancer inutilement l'enrichissement TMDB.
- Rafraîchissement de la rangée au retour sur l'accueil (retour de page, visibilité de l'onglet ou reprise du focus).
- Le bouton « Recommencer » vérifie maintenant la réponse du serveur et affiche une erreur si la progression n'a pas pu être remise à zéro.
- Vérification syntaxique statique du JavaScript et contrôle des chemins d'actualisation ; comportement réel à confirmer sur le PC serveur.

## Version 1.10.5 — Fiches films et séries enrichies
- Ajout des bandes-annonces YouTube sur les fiches de films ; conservation du lien déjà présent sur les fiches de séries.
- Enrichissement des fiches films avec date de sortie, durée, langue originale, pays, statut, studios, budget et recettes lorsque TMDB fournit ces données.
- Les acteurs, leurs rôles et les réalisateurs restent accessibles depuis leurs portraits ; la section de recommandations est renommée « Films similaires » et les affiches ouvrent les pages TMDB correspondantes.
- Ajout d'informations complémentaires aux fiches séries : créateurs, dates de diffusion, langue, pays, chaînes et durée habituelle des épisodes.
- Extension des données TMDB et invalidation des anciennes entrées du cache qui ne contiennent pas encore la bande-annonce.
- Vérifications syntaxiques statiques des scripts navigateur et contrôles de cohérence ; rendu réel et disponibilité des bandes-annonces à confirmer sur le PC serveur.

## Version 1.10.4 — Continuer à regarder
- Ajout sur l’accueil d’une rangée « Continuer à regarder », alimentée par les progressions déjà sauvegardées par le lecteur AUREL.
- Affichage de l’affiche du film/de la série, du titre, de l’épisode en cours pour les séries, du pourcentage regardé et du temps restant, avec une barre de progression.
- Bouton « Reprendre » qui ouvre directement le fichier/épisode exact dans le lecteur AUREL.
- Bouton « Recommencer » qui remet la progression de ce média à zéro avant d’ouvrir le lecteur.
- La rangée masque les médias terminés ou presque terminés et ne s’affiche pas lorsqu’aucun média n’est en cours ; elle est masquée pendant une recherche.
- Ajout d’un endpoint de lecture des progressions existantes ; aucun nouvel historique parallèle n’est créé.
- Vérification syntaxique statique et contrôles de cohérence du code ; affichage et navigation réels à valider sur le PC serveur.

## Version 1.10.3 — Lecteur AUREL plus robuste
- Fiabilisation de la sauvegarde de progression : les enregistrements sont maintenant mis en file et exécutés dans l’ordre, afin qu’une sauvegarde en cours ne bloque pas la position la plus récente.
- Ancienne fonction liée à un moteur multimédia externe : retirée. Son remplacement natif AUREL reste à implémenter et à valider.
- Ancienne fonction liée à un moteur multimédia externe : retirée. Son remplacement natif AUREL reste à implémenter et à valider.
- Ajout du réglage du volume au clavier avec les flèches haut/bas ; les flèches gauche/droite continuent de reculer/avancer de 10 secondes.
- Les fonctions déjà présentes de reprise, de choix des pistes et de conversion manuelle sont conservées.
- Ancienne fonction liée à un moteur multimédia externe : retirée. Son remplacement natif AUREL reste à implémenter et à valider.

## Version 1.10.2 — Lecture directe avec le player AUREL
- Le bouton « Lecture » du grand bandeau ouvre maintenant directement `player.html`, le lecteur cinéma AUREL plein cadre, au lieu de l’ancienne fenêtre vidéo intégrée à l’accueil.
- Pour une série, la lecture démarre sur le premier épisode local disponible ; pour un film, elle démarre sur le fichier local correspondant.
- Suppression de l’ancien lecteur compact avec contrôles natifs du navigateur dans la page d’accueil.
- Le plein écran de la fenêtre reste géré par le bouton dédié du lecteur AUREL ; le lecteur occupe déjà toute la page.
- Vérification syntaxique statique et contrôle des liens de lecture ; lecture réelle à confirmer sur le PC serveur.

## Version 1.10.1 — logo discret dans les rangées de l’accueil
- Correction des règles CSS qui agrandissaient le monogramme AUREL comme s’il s’agissait de l’affiche du film.
- Le zoom au survol s’applique désormais uniquement à l’affiche ; le monogramme reste petit, fixe et placé en bas à droite.
- Taille adaptée aux écrans mobiles.
- Vérification statique des sélecteurs CSS ; rendu réel à confirmer sur le PC.

## Version 1.10.0 — Correction des cartes Films et des clics
- Suppression du redessin complet de la grille à chaque réponse TMDB : les cartes ne sont plus détruites/recréées pendant le chargement des métadonnées, ce qui pouvait interrompre un clic.
- Animation de zoom limitée à l’affiche du film ; le petit monogramme AUREL ne zoome plus et ne clignote plus au survol.
- Position, taille et animation du monogramme fixées indépendamment de l’image du film.
- Vérification statique de la syntaxe JavaScript et des sélecteurs CSS ; test réel à confirmer sur le PC.

## Version 1.9.9 — Chargement des logos SVG
- Correction du type MIME des fichiers SVG : le serveur les distribue maintenant avec `image/svg+xml`.
- Cette correction règle l’icône d’image cassée sur les logos AUREL (wordmark et monogramme), qui étaient servis comme fichiers binaires génériques.
- Vérification statique de la déclaration MIME ; redémarrage du serveur nécessaire pour charger le correctif.

## Version 1.9.8 — Logos corrigés et navigation plus discrète
- Agrandissement et amélioration du contraste du logo AUREL dans l’en-tête et l’administration pour qu’il reste lisible sur le fond sombre, y compris sur mobile.
- Déplacement du monogramme des cartes d’accueil à l’intérieur de l’affiche : il reste maintenant ancré au coin inférieur droit de l’image pendant le survol et les animations.
- Suppression des signatures CSS en doublon sur les affiches Films/Séries ; une seule signature contrôlée par carte est affichée, sans chevauchement.
- Réduction des flèches de défilement horizontal : boutons plus fins, semi-transparents et visibles surtout au survol ou au focus.
- Vérifications statiques du JavaScript et des sélecteurs CSS ; rendu visuel réel à confirmer sur le PC et les écrans mobiles.

## Version 1.9.7 — Identité AUREL Liquid Glass
- Création de deux ressources SVG originales et redimensionnables : le logo complet AUREL (monogramme + nom) et le monogramme compact.
- Direction visuelle violette premium avec transparence, reflets, contours lumineux et profondeur inspirés du Liquid Glass, sans dépendance à une image matricielle.
- Remplacement de l'ancien symbole de navigation par le logo AUREL sur les pages principales, fiches, administration et pages de contenu ; monogramme harmonisé dans le lecteur cinéma.
- Ajout d'une signature AUREL discrète en bas à droite des affiches de l'accueil, des films et des séries, ainsi que des visuels de mise en avant et des fiches de séries.
- Vérifications statiques du code et des références d'assets ; rendu réel à confirmer sur le PC serveur et les différents écrans.

## Version 1.9.6 — Rangées avec flèches, catalogue élargi et recherche améliorée\n- Ajout de boutons gauche/droite à chaque rangée de l’accueil pour parcourir les affiches par déplacement horizontal fluide, avec désactivation automatique aux extrémités.\n- Suppression des limites initiales de 20 films et 12 séries : les rangées principales utilisent maintenant l’ensemble du catalogue local (jusqu’à 80 cartes par rangée pour préserver les performances).\n- Enrichissement TMDB des 60 médias les plus récents pour alimenter les genres et le bandeau sans lancer une requête pour chaque fichier de la bibliothèque.\n- Amélioration de la recherche de l’accueil : recherche dans le titre TMDB, le nom du fichier et son chemin, sans accents sensibles ; les résultats sont regroupés dans une rangée dédiée. Échap efface la recherche.\n- Vérifications statiques du JavaScript et des modifications ; navigation réelle, volume du catalogue et recherche à confirmer sur le PC serveur.\n\n## Version 1.9.5 — Aperçu des scènes sur la barre de progression
- Ajout d'une vignette de prévisualisation au survol de la barre de progression : l'image et le temps correspondant s'affichent avant de cliquer pour avancer.
- Ancienne fonction liée à un moteur multimédia externe : retirée. Son remplacement natif AUREL reste à implémenter et à valider.
- Les demandes sont temporisées et annulées lorsque le curseur quitte la barre ou que l'utilisateur commence à déplacer la lecture.
- Ancienne fonction liée à un moteur multimédia externe : retirée. Son remplacement natif AUREL reste à implémenter et à valider.
- Vérification syntaxique statique à effectuer ; rendu et génération réelle des images à valider sur le PC serveur.

## Version 1.9.4 — Correction du player qui n’occupait qu’une petite zone
- Verrouillage de la page du lecteur sur toute la fenêtre, sur ordinateur et mobile, pour empêcher les marges ou styles hérités de réduire la scène vidéo.
- La vidéo est explicitement étirée sur toute la surface du player et reste centrée avec `object-fit: contain` : l’image entière est conservée sans découpage, avec des bandes noires si le ratio de l’écran diffère.
- Les commandes AUREL restent superposées à la vidéo et les fonctions de lecture ne sont pas modifiées.
- Vérification du code et des règles CSS statiquement ; rendu réel à confirmer sur le PC serveur et le téléphone.

## Version 1.9.3 — Accès direct aux fiches de séries depuis l’accueil
- Correction du lien des cartes de séries sur l’accueil : un clic ouvre directement la fiche de la série correspondante, avec son identifiant TMDB et sa bibliothèque, au lieu de renvoyer vers la page générale Séries.
- Correction du lien « Plus d’informations » du bandeau à la une : pour une série, il ouvre également sa fiche individuelle.
- Si TMDB n’a pas encore fourni d’identifiant, le titre et la bibliothèque sont transmis à la fiche pour identifier la série sans recherche manuelle dans la bibliothèque.
- Vérification de syntaxe JavaScript ; parcours visuel et navigation à confirmer sur le PC serveur.

## Version 1.9.2 — Séries avec épisodes intégrés et chargement progressif
- Les fiches de séries affichent maintenant les saisons sous forme de sélecteur et les épisodes directement sur la même page, avec images, résumés, dates, durées et bouton Lire si le fichier existe localement.
- Ajout d'une action de lecture directe du premier épisode local disponible de la saison sélectionnée ; le guide des épisodes reste sur la fiche de la série.
- La bibliothèque Films actualise les cartes à chaque métadonnée reçue au lieu d'attendre la fin de toutes les recherches TMDB ; les cartes locales restent visibles immédiatement.
- Ajout d'un cache mémoire de session pour éviter de redemander plusieurs fois les mêmes métadonnées d'un film pendant la navigation.
- Les visuels d'épisodes hors écran sont chargés progressivement ; le chargement des visuels visibles n'est pas retardé.
- Vérification statique uniquement ; vitesse réelle et lecture des fichiers locaux à confirmer sur le PC serveur.

## Version 1.9.1 — Lecteur plein cadre et commandes intelligentes
- Correction du masquage automatique : les commandes et l'en-tête disparaissent après le démarrage de la lecture, puis reviennent au mouvement de souris, au toucher ou au clavier.
- Suppression des boutons de réglages et de plein écran en double ; un seul accès Audio & sous-titres et un seul bouton Plein écran restent visibles.
- Le lecteur occupe maintenant toute la fenêtre, sans cadre ni marges. La vidéo reste entière et centrée (sans découpage de l'image) ; les bandes noires restent possibles lorsque le ratio du film diffère de celui de l'écran.
- Logo AUREL redessiné avec monogramme géométrique et boutons améliorés : icônes cohérentes, effets lumineux et états interactifs.
- Conservation du choix de sous-titres après changement de source audio/transcodage ; sélection des pistes audio et sous-titres intégrés ou fichiers externes conservée.
- Le lecteur n'active pas le plein écran automatiquement : l'utilisateur le choisit avec le bouton dédié.
- Ancienne fonction liée à un moteur multimédia externe : retirée. Son remplacement natif AUREL reste à implémenter et à valider.

## Version 1.9.0 — AUREL Player Premium Cinema
- Refonte du lecteur selon le concept validé : mélange Premium Glass et cinéma immersif, noir profond, violet lumineux et panneaux translucides.
- Remplacement des contrôles natifs visibles du navigateur par des commandes AUREL : lecture/pause, retour/avance de 10 secondes, volume, progression et plein écran.
- Les commandes se masquent pendant la lecture et réapparaissent au mouvement de la souris ou au toucher ; raccourcis clavier ajoutés.
- Ancienne fonction liée à un moteur multimédia externe : retirée. Son remplacement natif AUREL reste à implémenter et à valider.
- Conservation de la reprise et de la sauvegarde de progression, de la sélection audio/sous-titres et du transcodage existants.
- Interface adaptée aux ordinateurs et aux téléphones. Le décodage reste assuré par le moteur média du système ; l'interface de contrôle est personnalisée.
- Vérification syntaxique statique du nouveau script ; test réel de lecture et rendu à valider sur le PC serveur.

## Version 1.8.2 — Bande noire de navigation affinée
- Réduction de la hauteur de la bande noire supérieure sur Accueil, Films, Séries et les fiches médias.
- Conservation de la taille du logo, des icônes et des textes de navigation ; seul l'espace vertical de la barre est réduit.
- Sur mobile, la navigation reste sur sa deuxième ligne compacte, avec les mêmes tailles de texte qu'avant la correction.
- Correction de la version 1.8.1 qui avait réduit les textes alors que la demande concernait uniquement le fond noir.


## Version 1.8.0 — Pages individuelles pour les séries
- Un clic sur une carte de série ouvre maintenant une fiche dédiée au lieu de dérouler les épisodes dans la grille.
- Nouvelle présentation cinéma : grande image de fond, titre, année, note, genres, résumé, affiche et bande-annonce si disponible.
- La fiche présente les saisons en cartes avec le nombre d'épisodes TMDB et le nombre de fichiers détectés localement, puis la distribution et des recommandations.
- Les cartes de saison continuent d'ouvrir le guide des épisodes existant ; la lecture locale et le lecteur ne sont pas remplacés.
- Si une série n'a pas encore d'identifiant TMDB dans la carte, la fiche tente une recherche à partir de son titre.
- Vérification syntaxique statique des scripts ; affichage réel à valider sur le PC serveur.

## Version 1.7.1 — Nettoyage renforcé des tags vidéo
- Détection supplémentaire des mentions HDRip, HD-Rip, BD-Rip, BR-Rip, BluRay, Web-DL, HDCAM, CAMRip, Telesync et Screener dans les noms affichés.
- Correctif appliqué de façon uniforme à l’accueil, aux films, aux fiches de films, aux séries/épisodes et au lecteur.
- Les noms réels des fichiers et les chemins de lecture restent inchangés.
- Vérification syntaxique statique des scripts après modification ; test visuel à effectuer sur le PC serveur.

## Version 1.7.0 — Nettoyage automatique des noms affichés
- Nettoyage uniforme des titres sur Accueil, Films, fiches de films, listes d’épisodes et lecteur : retrait des tags de qualité, codecs, années techniques, noms de release comme YTS/YIFY/RARBG et autres suffixes parasites.
- Les titres TMDB restent prioritaires ; le nom nettoyé sert de solution de secours si aucune fiche n’est trouvée.
- La fiche d’un film n’affiche plus le nom technique complet ni le chemin du fichier sous le titre : elle montre seulement le titre propre.
- Les fichiers sur le disque, leurs noms réels et leurs chemins de lecture ne sont jamais renommés ; seul le texte visible change.
- Vérification syntaxique statique des scripts modifiés ; validation visuelle à faire sur le PC serveur.

## Version 1.6.9 — Fiches de films et lecteur modernisés
- La fiche individuelle d’un film reprend maintenant la navigation horizontale, les couleurs et les composants de la nouvelle interface AUREL ; elle ne renvoie plus vers l’ancien design.
- Présentation cinéma avec image de fond TMDB, affiche, titre, année, note, genres, synopsis et bouton Lecture.
- Les sections distribution, réalisation, recommandations et informations du fichier local sont conservées.
- Refonte visuelle du lecteur : en-tête AUREL, retour vers la fiche, scène vidéo panoramique, contrôles audio/sous-titres/vitesse, plein écran et mode compatibilité.
- Ancienne fonction liée à un moteur multimédia externe : retirée. Son remplacement natif AUREL reste à implémenter et à valider.
- Vérification statique du code uniquement ; le rendu et la lecture réelle doivent encore être validés sur le PC serveur avec les fichiers et codecs installés.

## Version 1.6.8 — Navigation horizontale et page Séries harmonisée
- Navigation commune en haut des pages Accueil, Films et Séries : Accueil, Films, Séries, Ma liste, Historique et Paramètres.
- Retrait du menu latéral redondant sur les pages principales ; la navigation horizontale défile sur téléphone.
- Refonte de la page Séries avec des cartes panoramiques 16:9 et les mêmes couleurs, espacements et grilles que la page Films.
- Le fonctionnement existant est conservé : regroupement des épisodes, saisons, recherche, actualisation automatique, fiches TMDB et lecture des épisodes.
- « Ma liste » et « Historique » sont affichés comme fonctionnalités à venir tant que leurs fonctions dédiées ne sont pas développées ; ils ne redirigent plus vers Films.

## Version 1.6.7 — Accueil avec grand bandeau façon Netflix
- Réactivation du grand bandeau panoramique « À la une » sur l'accueil, avec image de fond, titre/logo TMDB, résumé et boutons Lecture / Plus d'informations.
- Hauteur du bandeau augmentée pour retrouver une vraie zone de mise en avant, avec un cadrage et des dégradés légers qui laissent l'image visible.
- Les rangées horizontales de films et séries restent immédiatement sous le bandeau, avec défilement horizontal et cartes 16:9.
- Adaptation de la hauteur, du texte et des commandes du bandeau aux écrans mobiles.

## Version 1.6.6 — Page Films avec la nouvelle interface
- Refonte de la page Films avec la même navigation latérale sur ordinateur, barre supérieure et navigation inférieure sur téléphone que l'accueil.
- Suppression de l'ancien grand sous-bandeau éditorial de la page Films ; la bibliothèque apparaît directement sous le titre compact.
- Les films sont présentés dans une grille de cartes horizontales 16:9, avec les images de fond TMDB en priorité et l'affiche en solution de repli.
- Recherche, sélection des bibliothèques, métadonnées TMDB, ouverture des fiches individuelles et actualisation automatique sont conservées.

## Version 1.6.5 — Accueil compact sans grande bannière
- Suppression visuelle du grand bandeau « À la une » sur l'accueil : les rangées de films et séries apparaissent directement sous la navigation.
- Conservation des rangées horizontales (Ajouts récents, Films, Séries, Noël et genres), de la recherche et des cartes ouvrant les fiches médias.
- Espacement supérieur ajusté pour un accueil plus compact, inspiré de la présentation de bibliothèque de Plex.
- Le carrousel reste présent dans le code mais n'occupe plus d'espace à l'écran ; les pages Films, Séries, fiches et lecteur ne sont pas modifiées.

## Version 1.6.4 — Bandeau plus lumineux et dégradés discrets
- L'image principale conserve sa luminosité et reste visible sur une plus grande partie du bandeau.
- Les couches sombres sont réduites et concentrées sur les bords et derrière le texte, avec un fondu plus léger en bas.
- Le rendu est ajusté pour les écrans mobiles.

## Version 1.6.3 — Bandeau fondu dans le fond
- Le grand visuel utilise maintenant un cadrage panoramique qui remplit la bannière, au lieu de laisser des zones vides autour de l'image.
- Ajout de dégradés sombres, d'ombres douces et d'une légère harmonisation des couleurs sur les bords pour fondre l'image dans le fond de l'accueil, sur ordinateur et mobile.

## Moteur multimédia natif — AAC spectral Huffman
- Codebooks spectraux 1 à 11 intégrés : quadruplets signés/non signés et paires signées/non signées.
- Codebooks 7 à 10 utilisent les tables de paires non signées et leurs bits de signe ; le codebook 11 gère aussi les valeurs d'échappement jusqu'à 8191.
- Vérifications de préfixe à la compilation et tests ciblés des tables et de la séquence d'échappement.
- Cette étape couvre le décodage Huffman spectral uniquement. L'inverse quantification, le traitement stéréo, TNS, l'IMDCT et la reconstruction/sortie audio restent à compléter : AUREL ne possède donc pas encore un décodeur AAC complet.


## Version 1.6.2 — Vignettes réellement horizontales
- Retour des cartes d'accueil au format panoramique 16:9, plus larges que hautes.
- Les cartes utilisent maintenant l'image de fond TMDB (backdrop) lorsqu'elle existe, au lieu de toujours reprendre l'affiche verticale (poster). L'affiche reste un recours si aucune image de fond n'est disponible.
- Ajustement de la largeur des cartes sur ordinateur et téléphone pour rendre clairement le format horizontal.
- Le cadrage amélioré du grand bandeau et les autres éléments de l'accueil sont conservés.

## Version 1.6.1 — Cadrage du bandeau et cartes carrées
- Le visuel du grand bandeau est affiché en entier (sans recadrage forcé), centré dans la zone et avec un fond sombre pour conserver une présentation propre lorsque le ratio de l'image diffère de celui du bandeau.
- Les vignettes des films et séries sur l'accueil passent au format carré 1:1, sur ordinateur comme sur mobile.
- Les autres éléments de navigation, le carrousel, les rangées et le lecteur restent inchangés.

## Version 1.6.0 — Accueil aligné sur la maquette AUREL
- Refonte de l'accueil avec une barre supérieure, une navigation latérale sur grand écran et une barre de navigation inférieure sur téléphone.
- Bandeau principal panoramique avec commandes de carrousel, titre TMDB, résumé et boutons Lecture / Plus d'informations.
- Rangées de contenus conservées (Ajouts récents, Films, Séries, Noël et genres), avec vignettes horizontales au format 16:9, défilement horizontal et navigation verticale entre les rangées.
- Le changement concerne la présentation de l'accueil ; les pages de fiches, les bibliothèques, les métadonnées TMDB et le lecteur existants sont conservés.

## Version 1.5.1 — Accueil en rangées comme Netflix
- Remplacement des boutons/filtres à sélectionner par des rangées de contenus visibles directement en faisant défiler la page vers le bas.
- Rangées générées automatiquement : Ajouts récents, Tous les films, Vos séries, Films de Noël et une rangée par genre TMDB disponible dans la collection.
- Chaque rangée possède son propre défilement horizontal à la souris ou au doigt ; les cartes ouvrent directement les pages de médias existantes.
- La recherche en haut filtre les titres dans toutes les rangées sans obliger à choisir une catégorie.
- Les rangées sans résultat ne sont pas affichées. La sélection Noël reste fondée sur les mots-clés présents dans les titres et résumés TMDB.

## Version 1.5.0 — Accueil avec catégories et navigation tactile
- Ajout de filtres sur l’accueil : Tout, Nouveautés, Films, Séries et genres disponibles dans les métadonnées TMDB.
- Ajout d’une collection « Films de Noël » basée sur les titres et résumés contenant des références explicites à Noël/Christmas.
- Les affiches de la sélection s’affichent dans une rangée horizontale défilable à la souris ou au doigt, avec accrochage carte par carte.
- Le grand bandeau conserve ses flèches et ses points de navigation ; sur téléphone, un balayage gauche/droite permet aussi de passer au média précédent/suivant.
- Les filtres utilisent les genres retournés par TMDB ; la collection Noël est une détection textuelle et peut donc ne pas reconnaître tous les films saisonniers.

## Version 1.4.4 — Nouveautés du bandeau à chaque actualisation
- Le grand bandeau continue de privilégier les médias les plus récemment modifiés/ajoutés dans les bibliothèques.
- À chaque rechargement de l'accueil, AUREL choisit un titre différent parmi les 12 médias récents éligibles, en évitant de reprendre celui affiché lors de la visite précédente lorsque plusieurs choix sont disponibles.
- Le défilement automatique et les commandes manuelles du bandeau sont conservés.


## Version 1.4.3 — Boutons du bandeau toujours visibles
- Le résumé du grand bandeau est limité à trois lignes sur ordinateur et deux sur mobile afin qu'il ne pousse plus les actions hors écran.
- Le titre et le logo sont contenus dans une hauteur maximale ; les boutons « Lecture » et « Plus d'informations » conservent leur espace et restent au premier plan.
- La disposition s'adapte aux petits écrans, y compris les téléphones étroits.


## Version 1.4.2 — Bandeau cinéma plus élégant
- Les titres longs du grand bandeau sont automatiquement réduits et équilibrés pour éviter qu'ils prennent toute la place.
- Lorsque TMDB fournit un logo officiel du film ou de la série, AUREL l'affiche à la place du grand titre ; sinon le titre reste affiché avec une taille adaptée.
- Les logos sont recherchés en français puis en anglais, avec une solution de repli si aucun logo n'est disponible.
- Mise en page ajustée pour les écrans mobiles et les grands écrans.

## Version 1.4.1 — Fiabilité du lecteur
- Refonte de la gestion des changements de source : le lecteur attend maintenant les métadonnées du nouveau flux avant de reprendre à la position demandée.
- Le changement de piste audio et le retour à la piste par défaut conservent la position et l'état lecture/pause.
- Amélioration de la sauvegarde de progression, avec confirmation de l'enregistrement avant mise à jour du dernier point sauvegardé.
- Messages d'erreur plus explicites pour les erreurs réseau, les codecs non pris en charge et le mode compatibilité.
- Ancienne fonction liée à un moteur multimédia externe : retirée. Son remplacement natif AUREL reste à implémenter et à valider.
- Ces améliorations ont été vérifiées statiquement ; elles doivent encore être testées sur le PC serveur avec de vrais fichiers et les codecs installés.

## Version 1.4.0 — Fiches de saison enrichies
- La page d'une saison présente maintenant son affiche, son synopsis, son numéro, sa date de première diffusion et le nombre d'épisodes.
- Chaque épisode possède une carte avec image TMDB (si disponible), titre, numéro, date de diffusion, résumé et durée.
- Depuis une carte, ouverture de la fiche complète de l'épisode ou lecture directe du fichier local correspondant.
- La détection locale prend en charge les noms SxxExx ainsi que les dossiers Season/Saison avec un numéro d'épisode.
- Les données de saison et d'épisodes sont récupérées depuis TMDB ; aucun fichier vidéo n'est déplacé.

## Version 1.3.0 — Lecteur avancé
- Nouveau lecteur dédié ouvert depuis les fiches de films et d'épisodes.
- Reprise de lecture enregistrée côté serveur dans `data/playback.json`, par bibliothèque et chemin de fichier ; la progression est restaurée au prochain lancement.
- Contrôle de vitesse (0,5× à 2×), plein écran et choix des sous-titres.
- Ancienne fonction liée à un moteur multimédia externe : retirée. Son remplacement natif AUREL reste à implémenter et à valider.
- Ancienne fonction liée à un moteur multimédia externe : retirée. Son remplacement natif AUREL reste à implémenter et à valider.
- Bouton « Lire en mode compatibilité » : transcodage à la volée vers MP4 fragmenté (H.264/AAC) lorsque le navigateur ne lit pas directement le fichier.
- Ancienne fonction liée à un moteur multimédia externe : retirée. Son remplacement natif AUREL reste à implémenter et à valider.
- La lecture directe reste prioritaire et conserve les requêtes HTTP Range pour la navigation dans les fichiers compatibles.

## Version 1.2.0 — Fiches médias complètes
- Fiches individuelles de séries avec affiche, synopsis, note, genres, bande-annonce YouTube si disponible, distribution, créateurs, saisons et recommandations TMDB.
- Pages dédiées aux saisons et épisodes avec résumés, images, dates, durées et navigation entre les fiches.
- Un épisode local correspondant au numéro SxxExx peut être lancé depuis sa fiche.
- Les fiches de films exposent aussi réalisateurs et recommandations dans les données TMDB ; les profils d'acteurs existants sont conservés.

## Version 1.1.0 — Bibliothèques intelligentes
- Les dossiers déjà enregistrés sont rescannés automatiquement toutes les 30 secondes lorsque les pages Accueil, Films ou Séries sont ouvertes : les nouveaux fichiers vidéo sont ajoutés sans recréer ni reconfigurer les bibliothèques.
- Les pages évitent de reconstruire inutilement le catalogue lorsqu'aucun fichier n'a changé.
- La page Séries regroupe les épisodes par série et détecte les saisons/numéros d'épisodes à partir des formats S01E02, Season 1 et Saison 1 ; les épisodes sont triés naturellement.
- Le scan du serveur reste à la demande de l'interface et parcourt jusqu'à 3 000 fichiers vidéo par bibliothèque.

## Version 1.0.1 — Titres TMDB sur l'accueil
- Correction de la récupération des métadonnées de l'accueil : les noms de fichiers/dossiers sont nettoyés avant la recherche TMDB, et l'année détectée est transmise pour améliorer l'identification.
- Les cartes « Ajouts récents » et le grand bandeau affichent en priorité le titre officiel TMDB ; le nom local nettoyé sert uniquement de solution de secours si TMDB ne trouve aucune correspondance.
- Le bandeau ne sélectionne plus de médias sans résultat TMDB lorsqu'aucune affiche ou image de fond n'est disponible ; un message explique alors qu'aucune correspondance n'a été trouvée.

## Version 1.0.0 — Accueil dynamique
- Le grand bandeau d'accueil sélectionne automatiquement des films et séries réellement présents dans les bibliothèques locales.
- Le titre à la une change toutes les 5 secondes, avec affiche/fond TMDB, résumé, boutons Lecture et Plus d'informations, ainsi que commandes manuelles.
- Lecture lance le fichier local du film ou le premier épisode trouvé pour une série ; Plus d'informations ouvre la page de film ou la page Séries.
- Les médias du bandeau sont limités aux éléments récents enrichis depuis TMDB pour réduire le temps de chargement. Le bandeau reste sans contenu fictif.


## Version 0.9.0 — Profils des acteurs
- Les fiches de films affichent la distribution sous forme de portraits ronds cliquables avec le nom et le rôle.
- Chaque portrait ouvre une page acteur dédiée avec photo, biographie, date/lieu de naissance et filmographie TMDB (films et séries, affiches et rôles).
- Les profils et filmographies sont mis en cache dans `data/tmdb-cache.json` pour limiter les requêtes. Les informations sont fournies par TMDB.


## Version 0.8.0 — Distribution visible sur les cartes et chargement des fiches
- Les petites cartes de films affichent maintenant les deux premiers acteurs fournis par TMDB, en plus du titre, de l'année et des genres.
- La fiche détaillée affiche immédiatement un message de chargement pendant la récupération du fichier et de ses métadonnées, au lieu de laisser une page vide.
- Les informations complètes de distribution restent visibles sur la fiche du film.
- Cette amélioration utilise la connexion TMDB et le cache local déjà ajoutés en version 0.7.0 ; elle ne demande pas de nouvelle clé.

## Version 0.7.0 — Métadonnées TMDB dans l'interface
- Le serveur utilise le Read Access Token v4 enregistré localement pour rechercher les films et séries sur TMDB.
- Les cartes Films, les fiches détaillées, les groupes Séries et les médias récents de l'accueil affichent les titres officiels, affiches, années et genres disponibles ; les fiches montrent aussi synopsis, note et distribution.
- Les résultats sont mis en cache dans `data/tmdb-cache.json` pour éviter de répéter les recherches. Les fichiers locaux et leurs chemins de lecture ne changent pas.
- Si un titre ne correspond pas, vérifier le nom du fichier ; la recherche utilise le titre nettoyé et l'année détectée lorsqu'elle existe.

## Version 0.6.0 — Configuration TMDB dans l'administration
- Ajout d’un champ d’administration pour enregistrer le TMDB Read Access Token (v4), avec vérification réelle de la connexion avant sauvegarde.
- Le token est stocké localement dans `data/tmdb.json` (dossier déjà exclu de Git par `.gitignore`) et n’est jamais renvoyé au navigateur. Les opérations de modification/suppression sont limitées au navigateur local du PC serveur.

Serveur multimédia personnel pour organiser et lire les médias stockés sur votre PC, avec une interface web inspirée des grandes plateformes de streaming.

## Accès
- Accueil : http://localhost:8096/
- Films : http://localhost:8096/movies.html
- Séries : http://localhost:8096/series.html
- Administration : http://localhost:8096/admin.html

## Installation Windows
1. Téléchargez le dépôt et extrayez-le sur le PC serveur.
2. Installez Node.js 20+ : https://nodejs.org/
3. Double-cliquez sur `start-aurel.bat`.
4. Ouvrez l'une des adresses ci-dessus. Sur un autre appareil du même Wi-Fi, remplacez localhost par l'adresse IP locale du PC serveur.

## Bibliothèques
Dans l'administration, ajoutez une bibliothèque avec un nom, un type et le chemin d'un dossier existant sur le PC (ex. `D:\\Medias\\Films` ou `D:\\Medias\\Series`). Pour les séries, placez idéalement chaque série dans son propre dossier, puis ses saisons et épisodes à l'intérieur. L'interface regroupe actuellement les épisodes selon le premier dossier sous la bibliothèque.

Formats vidéo reconnus : MP4, M4V, MKV, AVI, MOV, WebM, MPG et MPEG. La lecture dépend des codecs pris en charge par le navigateur.

## Limites actuelles
- Ancienne fonction liée à un moteur multimédia externe : retirée. Son remplacement natif AUREL reste à implémenter et à valider.

## Sécurité
Usage prévu sur un réseau local de confiance. Aucun compte ni mot de passe n'est configuré. Ne redirigez pas le port 8096 sur le routeur et n'exposez pas le serveur à Internet.

## Journal
### 1.4.0 — Fiches de saison enrichies
- Refonte de la page saison en guide visuel avec images, dates, résumés et durées des épisodes.
- Ajout du bouton de lecture directe lorsque le fichier local est identifié.
### 1.3.0 — Lecteur avancé
- Ajout de la reprise de lecture, des contrôles de vitesse et de plein écran.
- Ancienne fonction liée à un moteur multimédia externe : retirée. Son remplacement natif AUREL reste à implémenter et à valider.

### 1.2.0 — Fiches médias complètes
- Ajout des pages série, saison et épisode ainsi que des recommandations et informations de réalisation.
### 1.1.0 — Bibliothèques intelligentes
- Ajout du rafraîchissement automatique des catalogues toutes les 30 secondes sans nouvelle configuration des dossiers.
- Classement des épisodes par saison et détection des numéros depuis les noms de fichiers et dossiers.
### 1.0.1 — Titres TMDB sur l'accueil
- Correction du nettoyage des noms de fichiers/dossiers et ajout de l'année à la recherche TMDB sur l'accueil.
- Les titres des cartes et du bandeau privilégient désormais les titres TMDB.
### 1.0.0 — Accueil dynamique
- Ajout d'un carrousel automatique de films et séries du serveur, rotation de cinq secondes, commandes, résumé et lecture locale.
### 0.9.0 — Profils des acteurs
- Ajout des portraits ronds cliquables, fiches biographiques et filmographies.
### 0.8.0 — Distribution sur les cartes et chargement des fiches
- Ajout des acteurs sur les cartes de films et d'un indicateur de chargement de la fiche.
### 0.7.0 — Métadonnées TMDB
- Connexion des pages Films, fiches, Séries et accueil à la recherche TMDB ; cache local des métadonnées.
### 0.6.0 — Configuration TMDB
- Ajout du stockage local sécurisé du token TMDB et du test de connexion depuis l’administration.
### 0.5.0 — Fiches de films
- Cartes de films ouvrant une fiche dédiée et lecture directe depuis cette fiche.
### 0.4.1 — Grand bandeau d'accueil
- Bandeau principal panoramique et responsive ajouté à l'accueil.
### 0.4.0 — Accueil, Films et Séries
- Accueil de navigation et page Séries ajoutés.
- Navigation commune et nouvelle direction visuelle streaming pour Films et Séries.
### 0.3.0 — Administration et Films
- Deux espaces web distincts, tableau de bord et gestion des bibliothèques.
### 0.2.0 — Interface multimédia
- Scan des fichiers, grille et lecture navigateur.
### 0.1.0 — Fondation
- Serveur local et gestion des bibliothèques.


## Moteur multimédia natif — FLAC 0.23.6
- Ajout du décodeur de trames FLAC complètes : lecture de l'en-tête, décodage de chaque sous-trame, alignement octet et vérification CRC-16.
- Reconstruction stéréo pour les affectations indépendantes, left/side, side/right et mid/side.
- Les échantillons sont produits en PCM entier entrelacé, avec le nombre d'octets consommés pour enchaîner les trames.
- Un test de trame complète vérifie le décodage mono, le CRC-16 et le rejet des trames tronquées/corrompues.
- Cette étape ne signifie pas encore que les pistes FLAC de films MKV/MP4 sont branchées au lecteur AUREL : l'intégration au pipeline audio et les tests sur fichiers réels restent à faire.


## Moteur multimédia natif — version 0.23.6
- Connexion du décodeur FLAC natif au pipeline audio : Matroska `A_FLAC` et MP4 `fLaC`.
- Lecture des paramètres STREAMINFO depuis CodecPrivate / `dfLa`, décodage des trames complètes et conversion des échantillons entiers en PCM flottant pour la sortie audio native.
- Limites de sécurité sur la taille des paquets et le nombre d'échantillons décodés.
- Tests du pipeline avec une trame FLAC mono valide et rejet d'une trame dont le CRC est incorrect.
- Cela couvre maintenant une voie de décodage audio FLAC réelle dans le moteur. Les tests avec des fichiers FLAC réels, les flux stéréo variés, et l'intégration du moteur au lecteur AUREL restent nécessaires.


## Mise à jour automatique Windows — renforcement
- AUREL Control vérifie les mises à jour au lancement puis toutes les six heures tant que l'application reste ouverte.
- L'état de la vérification est écrit dans `%LOCALAPPDATA%\\AUREL Media\\data\\update-status.json` et affiché dans la fenêtre AUREL Control ; il reste donc visible après fermeture et redémarrage.
- L'installateur téléchargé doit correspondre à l'empreinte SHA-256 publiée par GitHub Releases. En cas d'empreinte absente ou différente, l'installation est refusée.
- Une sauvegarde ZIP des données AUREL est créée immédiatement avant l'installation. Le programme utilise ensuite l'installateur silencieux et demande à Inno Setup de redémarrer AUREL Control.
- Limite de validation : le code est poussé, mais le workflow Windows doit encore compiler l'application et l'installateur. Le téléchargement, la mise à jour silencieuse, le redémarrage et la conservation des données doivent ensuite être testés sur un vrai PC Windows.


## Moteur multimédia natif — intégration des données spectrales AAC
- Ajout du parcours `spectral_data()` : les sections et leurs codebooks pilotent maintenant la lecture des tuples Huffman dans l'ordre des bandes et des groupes de fenêtres.
- Le décodeur accepte les offsets de bandes (longue fenêtre 1024 coefficients, courte fenêtre 128 coefficients) fournis par la table de bandes correspondant à la fréquence d'échantillonnage.
- Les coefficients des huit fenêtres courtes sont replacés dans le bloc de 1024 positions ; les codebooks 0 et 13–15 ne consomment pas de données Huffman (PNS/intensité restent des traitements distincts).
- Ajout de tests pour une fenêtre longue, les huit fenêtres courtes, les données tronquées, les largeurs incompatibles et le codebook réservé.
- Limite : cette brique ne calcule pas encore les offsets normalisés par fréquence, l'inverse quantification, PNS/intensité, TNS, IMDCT ni le PCM final. Le décodeur AAC complet n'est pas encore terminé.
