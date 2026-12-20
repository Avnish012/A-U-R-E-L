# AUREL Media

## Version 0.7.0 — Métadonnées TMDB dans l'interface
- Le serveur utilise maintenant le Read Access Token v4 enregistré localement pour rechercher les films et séries sur TMDB.
- Les cartes Films, les fiches détaillées, les groupes Séries et les médias récents de l'accueil affichent les titres officiels, affiches, années et genres disponibles ; les fiches montrent aussi synopsis, note et distribution.
- Les résultats sont mis en cache dans `data/tmdb-cache.json` pour éviter de répéter les recherches. Les fichiers locaux et leurs chemins de lecture ne changent pas.
- Si un titre ne correspond pas, vérifier le nom du fichier ; la recherche utilise le titre nettoyé et l'année détectée lorsqu'elle existe.


## Version 0.6.0 — Configuration TMDB dans l’administration
- Ajout d’un champ d’administration pour enregistrer le TMDB Read Access Token (v4), avec vérification réelle de la connexion avant sauvegarde.
- Le token est stocké localement dans `data/tmdb.json` (dossier déjà exclu de Git par `.gitignore`) et n’est jamais renvoyé au navigateur. Les opérations de modification/suppression sont limitées au navigateur local du PC serveur.
- Cette étape configure la connexion ; l’utilisation du service pour enrichir automatiquement les fiches, affiches et métadonnées sera ajoutée ensuite.


Serveur multimédia personnel pour organiser et lire les médias stockés sur votre PC, avec une interface web inspirée des grandes plateformes de streaming.

## Version 0.5.0 — Fiches de films\n- Chaque carte de film ouvre désormais une fiche dédiée avec le titre nettoyé depuis le nom du fichier, l'année lorsqu'elle est présente, le format et la bibliothèque.\n- Bouton Lecture sur la fiche : lancement direct du fichier correspondant, sans revenir parcourir le dossier.\n- Les affiches officielles, dates de sortie confirmées et résumés nécessitent encore la connexion à un fournisseur de métadonnées TMDB avec une clé API.\n\n## Version 0.4.1 — Grand bandeau d'accueil
- Grand bandeau panoramique façon plateforme de streaming, avec visuel graphique original AUREL, titre et accès direct aux Films et Séries.
- Mise en page adaptée aux écrans mobiles et grands écrans.

## Version 0.4.0 — Accueil, Films et Séries
- Nouvel accueil AUREL avec navigation principale, bannière éditoriale, accès rapide aux Films et Séries et section des médias récemment modifiés.
- Refonte visuelle des pages Films et Séries dans un style streaming premium : thème nuit, accents violets, grandes bannières, cartes et navigation commune.
- Nouvelle page Séries : lit les bibliothèques de type Séries, regroupe les fichiers par dossier de premier niveau et permet de lancer chaque épisode.
- Accès direct à l'administration depuis la navigation.
- Le serveur possédait déjà la prise en charge technique du type de bibliothèque `shows`, du scan des fichiers et du streaming : cette version ajoute l'interface dédiée qui manquait.

## Accès
- Accueil : http://localhost:8096/ (redirigé vers home)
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
La correspondance TMDB automatique repose sur le nom du fichier ou du dossier et peut nécessiter une correction manuelle pour les titres ambigus. La détection avancée des saisons/épisodes, progression de lecture, transcodage, sous-titres, comptes utilisateurs et accès distant sécurisé restent à développer. Le code a été modifié sur GitHub mais n'a pas encore été testé sur le PC de l'utilisateur.

## Sécurité
Usage prévu sur un réseau local de confiance. Aucun compte ni mot de passe n'est configuré. Ne redirigez pas le port 8096 sur le routeur et n'exposez pas le serveur à Internet.

## Journal
### 0.7.0 — Métadonnées TMDB dans l'interface
- Connexion des pages Films, fiches, Séries et accueil à la recherche TMDB ; cache local des métadonnées.
### 0.6.0 — Configuration TMDB
- Ajout du stockage local sécurisé du token TMDB et du test de connexion depuis l’administration.
### 0.5.0 — Fiches de films\n- Cartes de films ouvrant une fiche dédiée et lecture directe depuis cette fiche.\n### 0.4.1 — Grand bandeau d'accueil
- Bandeau principal panoramique et responsive ajouté à l'accueil.
### 0.4.0 — Accueil, Films et Séries
- Accueil de navigation et page Séries ajoutés.
- Navigation commune et nouvelle direction visuelle streaming pour Films et Séries.
- Mise à jour de la documentation et des adresses locales.
### 0.3.0 — Administration et Films
- Deux espaces web distincts, tableau de bord et gestion des bibliothèques.
- Interface cinéma dédiée aux bibliothèques de films.
### 0.2.0 — Interface multimédia
- Scan des fichiers, grille et lecture navigateur.
### 0.1.0 — Fondation
- Serveur local et gestion des bibliothèques.
