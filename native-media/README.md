## Version 0.40.0 — codebook spectral AAC-LC 7

- Ajout de la table Huffman des paires non signées (LAV=7), avec lecture des bits de signe après le symbole pour chaque coefficient non nul.
- La validation compile-time vérifie maintenant l’unicité des indices de symbole même lorsque la table est ordonnée par codeword.
- **Limite :** les codebooks 8–11 (dont l’échappement du 11), l’assemblage des bandes spectrales et le décodage AAC complet restent à faire.

## Version 0.39.0 — codebooks spectraux AAC-LC 5 et 6

- Ajout des tables Huffman normatives A.6 et A.7 pour les codebooks 5 et 6 (paires signées, 81 symboles chacune).
- Décodage des paires signées dans les deux premières positions du tuple public ; les deux positions restantes sont mises à zéro.
- Validation à la compilation de l'ordre des symboles et de l'absence de préfixes ambigus ; tests des symboles nuls et conservation du refus du codebook réservé 12.
- **Limite :** les codebooks 7–11, dont le codebook 11 à échappement, restent à intégrer. Le décodage AAC complet n'est pas encore disponible.

## Version 0.38.0 — quatrième codebook spectral AAC-LC

- Ajout du codebook spectral AAC-LC numéro 4, avec quadruplets non signés et lecture d'un bit de signe pour chaque coefficient non nul.
- Table de 81 symboles ajoutée depuis la table normative A.5 d'ISO/IEC 13818-7:2004 ; validation à la compilation de l'ordre des indices et de l'absence de préfixes ambigus.
- Tests du symbole nul et d'un quadruplet avec trois coefficients positifs ; les codebooks non encore implémentés restent refusés.
- **Limite :** les codebooks 5–11 (dont les paires et le codebook à échappement), l'assemblage complet des bandes spectrales, l'inverse quantification, l'IMDCT, le fenêtrage et la sortie audio AAC restent à réaliser. Aucun son AAC complet n'est encore décodé.

## Version 0.37.0 — troisième codebook spectral AAC-LC

- Ajout du codebook spectral AAC-LC numéro 3 : quadruplets non signés, avec lecture d'un bit de signe pour chaque coefficient non nul.
- Décodage Huffman borné et transactionnel : une entrée tronquée ne consomme aucun bit.
- Validation à la compilation de la structure préfixe des tables 1, 2 et 3 ; tests dédiés au symbole nul et à un quadruplet signé du codebook 3.
- Compilation et tests natifs réussis sur Linux et Windows via GitHub Actions.
- **Limite :** les codebooks 4–11, l'assemblage des coefficients spectraux, les outils TNS/PNS/intensité complets, l'IMDCT, le fenêtrage et le raccordement à la sortie audio restent à réaliser. Le décodage AAC complet n'est pas encore disponible.

## Version 0.36.0 — deuxième codebook spectral AAC-LC

- Ajout de la table Huffman spectrale AAC-LC numéro 2 (quadruplets signés), en complément du codebook 1.
- Décodage partagé des deux tables avec lecture MSB-first, curseur transactionnel et refus explicite des codebooks non encore implémentés.
- Vérification à la compilation de l'ordre des 81 symboles et de l'absence de préfixes ambigus dans chacune des tables.
- Test du symbole nul du codebook 2 et vérification de sa longueur de 3 bits ; les tests précédents du codebook 1 restent actifs.
- **Limite :** les codebooks 3–11, les paires, les signes des codebooks non signés, les échappements du codebook 11 et l'assemblage des coefficients spectraux restent à implémenter. Ce n'est pas encore un décodeur AAC complet et aucun son AAC n'est encore décodé.

## Version 0.32.0 — préfixe CPE et masque stéréo AAC-LC

- Ajout de l'analyse du début d'un Channel Pair Element (CPE) : identifiant, indicateur `common_window`, informations ICS partagées et `ms_mask_present`.
- Lecture bornée du masque explicite `ms_used` pour chaque groupe de fenêtres et chaque bande scalefactor ; prise en charge des modes sans masque et toutes-bandes.
- Rejet du code réservé du masque et des données tronquées.
- Tests pour une paire stéréo à fenêtre commune, masque explicite, absence de fenêtre commune et masque réservé.
- **Limite :** les deux flux de canal CPE (sections, facteurs d'échelle, TNS et coefficients spectraux) ne sont pas encore analysés ni décodés. Le parseur reste un analyseur de préfixe, pas un décodeur AAC complet.

## Version 0.31.0 — préfixe des éléments audio AAC-LC SCE

- Ajout d'un parseur borné du début d'un élément Single Channel Element (SCE) : identifiant d'instance, `global_gain` et en-tête ICS.
- Réutilisation de l'analyseur ICS AAC-LC de la version 0.30.0 ; les paramètres de fenêtres et de groupes sont retournés dans une structure typée.
- Les données tronquées et les fonctions ICS non prises en charge sont distinguées explicitement.
- Tests dédiés pour un SCE long valide, les données vides/tronquées et la prédiction non prise en charge.
- **Limite :** le parseur s'arrête après l'en-tête ICS. Il ne consomme pas encore les sections, facteurs d'échelle, outils de canal ni données spectrales. Le SCE n'est donc pas encore intégré au parcours complet de `raw_data_block` et aucun son AAC n'est décodé.

## Version 0.30.0 — analyseur des en-têtes ICS AAC-LC

- Ajout d'un analyseur borné des informations ICS AAC-LC : séquence de fenêtres, forme de fenêtre, nombre maximal de bandes scalefactor et regroupement des huit fenêtres courtes.
- Reconstruction des longueurs de groupes de fenêtres à partir des sept bits de regroupement, avec validation du bit réservé.
- Le bitstream est lu directement par le lecteur borné existant ; les données tronquées sont signalées sans lecture hors limites.
- Les flux qui activent la prédiction sont explicitement signalés comme non pris en charge à cette étape.
- Tests dédiés pour les fenêtres longues, les fenêtres courtes et leurs groupes, le bit réservé, la troncature et la prédiction non prise en charge.
- **Limite :** ce composant ne parse que l'en-tête ICS. Les éléments SCE/CPE complets, les sections, facteurs d'échelle, données spectrales Huffman, IMDCT et la sortie audio AAC restent à construire. Aucun son AAC n'est encore décodé.

## Version 0.29.0 — analyseur des éléments de trame AAC

- Ajout d'un parseur C++ natif borné des éléments de premier niveau de `raw_data_block`.
- Reconnaissance de `ID_END`, lecture des éléments `ID_DSE` (données auxiliaires) et `ID_FIL` (remplissage), y compris leurs longueurs étendues.
- Gestion correcte des octets de données même lorsque leur début n'est pas aligné sur une frontière d'octet.
- Les éléments audio `SCE`, `CPE`, `CCE`, `LFE` et `PCE` sont explicitement signalés comme non pris en charge pour le moment : le parseur ne prétend pas les décoder ni les ignorer.
- Tests : trame contenant DSE/FIL, octets non alignés, élément audio encore non pris en charge et données tronquées.
- **Limite :** cette étape analyse la structure extérieure de la trame seulement. Le décodage AAC-LC des canaux, sections, facteurs d'échelle, Huffman, IMDCT et sortie audio reste à construire.

## Version 0.28.0 — lecteur de bits AAC borné

- Ajout de AacBitReader, un lecteur MSB-first sans allocation dynamique pour lire les champs des trames AAC.
- Lecture, prélecture, saut de bits, lecture signée et alignement octet avec contrôle strict des limites.
- Les opérations échouées ne déplacent pas le curseur, pour éviter de désynchroniser le parseur sur une trame malformée.
- Tests : champs traversant les frontières d'octets, valeurs signées, alignement, données tronquées et limite 32 bits.
- **Limite :** fondation du parseur de trames AAC-LC, pas encore un décodeur audio complet. Les éléments AAC, Huffman, IMDCT et le traitement stéréo restent à implémenter.

## Version 0.27.0 — raccordement des paramètres AAC aux conteneurs

- MP4 : lecture bornée des descripteurs ESDS et extraction du seul DecoderSpecificInfo (AudioSpecificConfig), sans scanner arbitrairement les octets.
- Matroska : interprétation directe du CodecPrivate AAC.
- Les pistes AAC reconnues exposent maintenant le profil (Main/LC/SSR/LTP), la fréquence réelle et le nombre de canaux issus de la configuration AAC.
- Tests d'intégration sur des pistes MP4 et MKV synthétiques, avec vérification de l'extraction et des paramètres AAC.
- **Limite :** le moteur sait maintenant identifier et configurer les pistes AAC, mais ne décode toujours pas les trames AAC. Aucun son AAC n'est encore lu.

## Version 0.26.0 — analyseur de configuration AAC

- Ajout d'un analyseur C++ natif et borné du bitstream AudioSpecificConfig : profil AAC General Audio (Main, LC, SSR et LTP), fréquence d'échantillonnage, configuration/nombre de canaux et indicateurs de trame.
- Prise en charge des fréquences standard et des fréquences explicites ; les configurations tronquées, réservées, les canaux PCE non interprétés et les profils non encore pris en charge sont refusés.
- Tests dédiés pour AAC-LC 44,1 kHz stéréo, AAC-LC 48 kHz mono et les entrées invalides.
- **Limite :** ceci analyse les paramètres AAC seulement. Il n'y a pas encore de décodeur de trames AAC, et aucun son AAC n'est encore décodé. L'extraction automatique de l'AudioSpecificConfig depuis les descripteurs MP4 ESDS et son raccordement au lecteur restent à faire.

## Version 0.25.0 — décodeur PCM flottant IEEE-754

- Ajout d'un décodeur natif C++ pour PCM flottant IEEE-754 32 et 64 bits, little-endian ou big-endian, converti vers float32 entrelacé.
- Intégration dans le pipeline audio pour Matroska `A_PCM/FLOAT/IEEE` et les échantillons QuickTime/MP4 `fl32` et `fl64`.
- Rejet explicite des valeurs NaN/Inf, des valeurs hors plage audio [-1, 1], des profondeurs non prises en charge et des trames incomplètes.
- Tests dédiés pour float32/float64, les deux ordres d'octets et les entrées invalides.
- Le moteur décode maintenant FLAC, PCM entier et PCM flottant ; AAC, AC-3/E-AC-3, DTS, Opus et les codecs vidéo restent à développer. Cela ne constitue pas encore une lecture complète de films.

## Version 0.24.0 — décodeur PCM entier multi-profondeur

- Ajout d'un décodeur C++ natif générique pour les échantillons PCM entiers signés 8, 16, 24 et 32 bits, avec ordre des octets little-endian ou big-endian.
- Normalisation vers float32 entrelacé, avec validation du nombre de canaux, de la profondeur et de l'alignement des trames.
- Le démultiplexage expose maintenant la profondeur PCM des pistes Matroska (`BitDepth`) et MP4 (`AudioSampleEntry`).
- Le pipeline audio utilise ce décodeur pour Matroska `A_PCM/INT/LIT` et `A_PCM/INT/BIG`, MP4 `sowt`, `twos`, `in24` et `in32`, tout en conservant le décodeur FLAC existant.
- Tests dédiés couvrant les valeurs extrêmes, les deux ordres d'octets, les profondeurs 8/16/24/32 bits et les entrées invalides.
- Cette étape élargit le PCM non compressé ; elle ne décode toujours pas AAC, AC-3, E-AC-3, DTS, Opus, H.264 ou HEVC. Le décodage complet d'un film n'est pas encore disponible.

## Version 0.23.2 — validation des sous-trames FLAC

- Ajout du décodage des sous-trames constantes et verbatim.
- Ajout de la reconstruction des prédicteurs fixes d'ordre 0 à 4 et des prédicteurs LPC.
- Prise en charge des échantillons warm-up, des résidus Rice/échappement, des bits inutilisés (*wasted bits*) et des sous-trames commençant à un décalage arbitraire en bits.
- Vérifications des champs réservés, tailles, entrées tronquées et débordements arithmétiques.
- Tests dédiés pour les sous-trames constante, verbatim, prédicteur fixe d'ordre 1, LPC et décalage en bits ; correction des bits de partition résiduelle dans les fixtures de prédicteur fixe et LPC.

**Limite :** le décodeur traite maintenant une sous-trame isolée. Il reste à assembler toutes les sous-trames d'une trame FLAC, gérer la stéréo décorrelée, contrôler le CRC-16 de trame et convertir les échantillons vers la sortie audio.

## Version 0.22.0 — décodage des résidus FLAC

- Ajout du décodage des résidus FLAC avec les méthodes Rice-4 et Rice-5.
- Prise en charge du codage d'échappement (valeurs signées de largeur fixe), du découpage en partitions et de l'exclusion des échantillons prédicteurs.
- Contrôles des méthodes réservées, des partitions incompatibles, des entrées tronquées et des codes unary excessifs.
- Tests dédiés pour Rice, échappement signé et paramètres invalides.

**Limite :** cette étape produit les résidus entiers, pas encore les échantillons audio finaux. Le parseur des sous-trames doit encore lire les échantillons warm-up, appliquer les prédicteurs fixes/LPC et reconstruire les canaux avant la conversion PCM.

## Version 0.21.1 — analyseur d'en-têtes de trames FLAC

- Ajout d'un analyseur natif des en-têtes de trames FLAC : numéro de trame/échantillon, mode de blocage, taille du bloc, fréquence, affectation des canaux et profondeur sonore.
- Prise en charge des codes de taille de bloc et de fréquence, y compris les valeurs étendues intégrées dans l'en-tête.
- Validation du CRC-8 de l'en-tête et rejet des en-têtes tronqués, réservés ou incohérents.
- Les valeurs absentes peuvent être reprises depuis STREAMINFO.
- Tests dédiés pour un en-tête valide, un CRC incorrect et une entrée tronquée.

**Limite :** cet analyseur ne décode pas encore les sous-trames FLAC ni les échantillons PCM. La lecture complète FLAC et vidéo n'est pas encore disponible.

## Version 0.21.0 — analyseur FLAC STREAMINFO

- Ajout d'un parseur C++ natif du bloc FLAC STREAMINFO : taille des blocs/trames, fréquence, canaux, profondeur en bits, nombre total d'échantillons et empreinte MD5.
- Accepte un bloc STREAMINFO brut, un flux de métadonnées natif commençant par `fLaC`, et les données FullBox `dfLa` de MP4.
- Vérifie les tailles et les valeurs techniques avant de retourner les paramètres.
- Tests dédiés pour les trois formes d'entrée et pour une fréquence invalide.
- Ce composant analyse les paramètres du flux : il ne décode pas encore les trames audio FLAC.

## Version 0.20.0 — extraction des données d'initialisation des codecs

- `TrackInfo::codec_private_data` conserve maintenant les données binaires d'initialisation des codecs.
- Matroska : lecture complète et bornée de l'élément `CodecPrivate` (EBML `0x63A2`).
- MP4 : extraction des boîtes de configuration présentes dans l'entrée d'échantillon, dont `dfLa` (FLAC), `esds` (AAC), `dOps`, `avcC`, `hvcC` et autres configurations reconnues.
- Taille de configuration limitée à 1 Mio ; les entrées mal formées ou trop grandes ne sont pas copiées.
- Tests du contenu exact extrait depuis un fichier MKV synthétique et une entrée audio MP4 synthétique.
- Cette étape prépare les décodeurs logiciels AUREL ; elle ne décode pas encore FLAC/AAC et ne rend pas les films lisibles.

## Version 0.19.1 — intégration et test de la session audio PCM

- Ajout effectif de `pcm_audio_playback_session.cpp` à la bibliothèque CMake (la source avait été créée en 0.19.0 mais n'était pas encore compilée).
- Test d'intégration de la session : filtrage de la piste audio choisie, exclusion des paquets vidéo et des autres pistes, soumission PCM, arrêt et rejet d'un second démarrage.
- Compilation et tests CI Windows et Linux réussis.

## Version 0.18.0 — position de lecture audio raccordée à l'horloge matérielle

- `PcmAudioRenderer` interroge maintenant `AudioOutput::get_played_frames` et convertit les frames réellement jouées en timestamp média via `AudioSampleClock`.
- Le timestamp initial du premier paquet sert d'origine ; les lectures successives n'ajoutent que les nouvelles frames confirmées, sans double comptage.
- Les positions matérielles qui reculent, les horloges indisponibles et les dépassements sont signalés explicitement.
- Tests : progression de 4 frames à 48 kHz (83 333 ns), intégration avec le timestamp du paquet et rejet d'une horloge qui recule.
- Limites : ce raccordement concerne le pipeline PCM natif uniquement. Aucun décodeur AAC/MP3/Opus/AC-3/DTS, moteur vidéo, synchronisation A/V complète, pause ou recherche n'est encore fourni.

## Version 0.17.1 — compatibilité des macros Windows

- Définition protégée de `NOMINMAX` avant `windows.h` dans le backend WASAPI : empêche les macros Windows `min`/`max` de casser les appels `std::numeric_limits<...>::max()` sous MSVC.
- Aucun changement au calcul de l'horloge matérielle ni au comportement audio ; correction limitée à la compilation Windows.
- Vérification CI à relancer sur Windows et Linux.

## Version 0.17.0 — horloge matérielle WASAPI

- L'interface `AudioOutput` expose maintenant `get_played_frames`, qui doit renvoyer les frames effectivement jouées et non celles simplement envoyées.
- Sous Windows, WASAPI récupère `IAudioClock`, établit son origine au premier envoi audio (et non au démarrage du périphérique, qui peut précéder les données) puis convertit les ticks matériels écoulés en frames audio.
- Les erreurs et dépassements sont signalés ; les plateformes sans horloge matérielle renvoient explicitement « indisponible » au lieu d'inventer une position.
- Test du contrat portable : une sortie arrêtée ne peut pas fournir une position de lecture fictive.
- Limites : la position matérielle n'est pas encore reliée à `AudioSampleClock`, au démultiplexeur ou au rendu vidéo. Pause, recherche, synchronisation A/V et décodage des codecs compressés restent à construire. Le backend WASAPI doit encore être essayé sur un PC Windows réel.

## Version 0.15.0 — liaison des paquets PCM à la sortie audio

- Ajout de `decode_pcm_audio_packet` : lit les plages de frames Matroska ou l'échantillon MP4 depuis le fichier, puis décode PCM S16LE.
- Formats reconnus à ce stade : Matroska `A_PCM/INT/LIT` et MP4 `sowt`. Les autres codecs sont explicitement refusés.
- Limite de sécurité de 64 Mio par paquet avant allocation ; contrôle des canaux, de la fréquence, de l'identité de piste et de l'alignement des trames.
- Ajout de `PcmAudioRenderer` : démarre la sortie native au premier paquet, transmet les échantillons décodés et vérifie que le format reste identique.
- Tests avec une fausse sortie audio : lecture des octets du paquet, conversion PCM, démarrage unique, envoi des échantillons, arrêt et rejet d'un codec compressé.
- Limites : ce pipeline ne décode pas AAC/MP3/Opus/AC-3/DTS ; la sortie WASAPI réelle n'a pas encore été testée sur un PC avec haut-parleurs. Pas encore d'horloge audio, de synchronisation vidéo, de recherche ou de raccordement au lecteur web. Les fichiers compressés courants ne sont donc pas encore lisibles par ce chemin natif.

## Version 0.14.0 — sortie audio native Windows (WASAPI)

- Ajout d'une interface C++ portable `AudioOutput` pour soumettre des échantillons float32 entrelacés à la sortie audio du système.
- Ajout d'un backend Windows WASAPI en mode partagé : ouverture du périphérique de sortie par défaut, validation du format, gestion du tampon et soumission des échantillons.
- Les autres plateformes compilent avec un backend explicite « non disponible » plutôt que de simuler une lecture.
- Tests du contrat de format audio (fréquence et nombre de canaux).
- Limite importante : cette sortie n'est pas encore raccordée au démultiplexeur ni au décodeur PCM. Le backend WASAPI exige actuellement que le périphérique accepte exactement le format demandé ; aucun rééchantillonnage ni conversion de canaux n'est encore fait. Aucun son de film ne peut donc être lu à ce stade.

## Version 0.13.0 — premier décodeur audio PCM

- Ajout de `decode_pcm_s16le` : conversion des échantillons PCM signés 16 bits little-endian entrelacés vers des échantillons `float` normalisés dans [-1, 1).
- Validation du nombre de canaux et de l'alignement des trames ; les entrées vides sont acceptées.
- Tests dédiés : silence, valeurs négatives/positives, ordre little-endian, entrée mal alignée et nombre de canaux invalide.
- Limite importante : PCM S16LE est un format audio non compressé. Ce décodeur ne décode pas AAC, MP3, Opus, Vorbis, AC-3 ni DTS et n'est pas encore relié à la sortie audio ou au lecteur.

## Version 0.13.0 — premier décodeur audio PCM

- Ajout de `decode_pcm_s16le` : conversion des échantillons PCM signés 16 bits little-endian entrelacés vers des échantillons `float` normalisés dans [-1, 1).
- Validation du nombre de canaux et de l'alignement des trames ; les entrées vides sont acceptées.
- Tests dédiés : silence, valeurs négatives/positives, ordre little-endian, entrée mal alignée et nombre de canaux invalide.
- Limite importante : PCM S16LE est un format audio non compressé. Ce décodeur ne décode pas AAC, MP3, Opus, Vorbis, AC-3 ni DTS et n'est pas encore relié à la sortie audio ou au lecteur.

## Version 0.12.0 — raccordement des démultiplexeurs aux files

- Ajout de `packet_pipeline.hpp` : `demux_matroska_to_queue` et `demux_mp4_to_queue` alimentent directement la file bornée depuis les visiteurs de paquets.
- La contre-pression de `MediaPacketQueue` remonte jusqu’au démultiplexeur ; un consommateur doit fonctionner en parallèle lorsque la file peut se remplir.
- Le code appelant garde la responsabilité de fermer la file ; un arrêt de file ou une erreur de parsing fait retourner `false`.
- Les tests MKV et MP4 vérifient maintenant le passage effectif des paquets dans la file et leur ordre.

## Version 0.11.0 — files de paquets bornées

- Ajout de `MediaPacketQueue`, une file thread-safe limitée par nombre de paquets et par octets.
- `push` applique une contre-pression lorsque la file est pleine ; les paquets trop volumineux sont rejetés plutôt que de dépasser la limite mémoire.
- `pop` conserve l'ordre FIFO ; `close` réveille les producteurs/consommateurs bloqués et permet de vider les éléments déjà en attente ; `clear` libère immédiatement la file.
- Un test couvre les limites en octets/éléments, la contre-pression, l'ordre FIFO, le rejet des paquets trop volumineux et l'arrêt pendant une attente.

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
- Sept suites CTest couvrent le lecteur de fichiers, les métadonnées MP4/MKV, le lacing, les Clusters et le scan/visiteur du Segment.

**Limites :** chaque Cluster et ses paquets sont encore matérialisés le temps du callback. La conversion des timestamps de Cluster/BlockDuration est maintenant disponible en nanosecondes ; le visiteur de paquets Matroska branche maintenant automatiquement TimecodeScale et DefaultDuration. Les démultiplexeurs MP4/MKV peuvent maintenant alimenter la file bornée ; les consommateurs audio/vidéo, les décodeurs, la synchronisation A/V et la lecture ne sont pas encore implémentés. Le démultiplexeur MP4 dépend encore des tables d'échantillons déjà reconnues et ne couvre pas les MP4 fragmentés ni toutes les variantes avancées. Le démultiplexage continu complet, les décodeurs audio/vidéo, la synchronisation A/V et la lecture ne sont pas encore implémentés. Les tests synthétiques ne remplacent pas les essais avec des films réels.

## Build

    cmake -S . -B build
    cmake --build build --config Release
    ctest --test-dir build -C Release --output-on-failure

## CLI

    aurel-media-inspect chemin/vers/film.mkv

## Prochaines étapes

1. Compléter les variantes MP4 (edit lists, offsets étendus, fragments) et valider sur des fichiers réels.
3. Créer les consommateurs audio/vidéo et les interfaces de décodeurs.
4. Développer des décodeurs logiciels AUREL, d'abord un codec vidéo et un codec audio.
5. Ajouter sous-titres, horloge A/V, pause, recherche, sélection de pistes et sorties natives.
6. Connecter le moteur au serveur et au client AUREL.

MP4 et MKV sont des conteneurs, pas des codecs. Cette version ne lit pas encore les films.
