# AUREL Media

Serveur multimédia personnel avec interface web pour parcourir et lire les médias stockés sur le PC serveur.

## Version 0.2.0
- Navigation Accueil, Films, Séries, Musique, Photos et gestion des bibliothèques.
- Scan à la demande des dossiers associés (maximum 3 000 fichiers par bibliothèque).
- Détection des formats vidéo, audio et image courants.
- Grille de médias, recherche dans les éléments chargés et actualisation.
- Lecture audio/vidéo dans le navigateur avec requêtes HTTP Range pour avancer dans les vidéos.
- Affichage des photos. Les fichiers restent dans leurs dossiers d'origine.

## Installation Windows
1. Télécharge ou clone le dépôt sur le PC serveur.
2. Installe Node.js 20+ : https://nodejs.org/
3. Double-clique sur `start-aurel.bat`.
4. Ouvre http://localhost:8096.

Depuis un autre appareil du même Wi-Fi, ouvre `http://ADRESSE-IP-DU-PC:8096`.

## Ajouter des médias
Dans « Gérer les bibliothèques », crée une bibliothèque, choisis son type et indique un dossier existant sur le PC (ex. `D:\Medias\Films`). Ensuite, ouvre Films, Séries, Musique ou Photos dans le menu. Le scan se fait à la demande.

Formats reconnus : MP4, M4V, MKV, AVI, MOV, WebM, MP3, M4A, AAC, FLAC, OGG, OPUS, WAV, JPG, PNG, WebP, GIF, AVIF et BMP. La compatibilité de lecture dépend du navigateur et de ses codecs : certains fichiers MKV/AVI/FLAC peuvent ne pas être lus nativement.

## Limites actuelles
Les affiches et métadonnées automatiques, le regroupement intelligent des saisons/épisodes, les sous-titres, le transcodage, les comptes et les applications natives restent à développer. Le scan est effectué à la demande, sans index persistant.

## Sécurité
Usage prévu sur un réseau local de confiance. Aucun compte ni mot de passe n'est encore configuré. Ne redirige pas le port 8096 sur le routeur et n'expose pas ce serveur à Internet. N'ajoute que les dossiers que tu souhaites partager sur ton réseau local.

## Journal
### 0.2.0 — Interface multimédia
- Ajout de l'accueil et de la navigation par catégories.
- Ajout du scan des fichiers locaux, de la grille et de la recherche.
- Ajout du lecteur audio/vidéo et de l'affichage des photos.
- Ajout du streaming HTTP avec prise en charge des plages d'octets.

### 0.1.0 — Fondation
- Serveur local et gestion des bibliothèques.
