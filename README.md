# AUREL Media

Serveur multimédia personnel avec deux espaces web : administration du serveur et interface cinéma.

## Version 0.3.0 — Administration + Films
- La page principale ouvre le centre d'administration.
- Tableau de bord : état du serveur, nombre de bibliothèques et total de fichiers détectés.
- Gestion des bibliothèques : ajout, consultation et retrait sans supprimer les fichiers originaux.
- Interface Films séparée : navigation cinéma, recherche, filtres par bibliothèque, grille de médias et lecteur vidéo.
- Scan à la demande, maximum 3 000 éléments par bibliothèque.
- Visuels de remplacement en attendant les affiches et métadonnées automatiques.

## Accès
- Administration : http://localhost:8096/ ou http://localhost:8096/admin.html
- Interface Films : http://localhost:8096/movies.html

## Installation Windows
1. Télécharge le dépôt et extrais-le sur le PC serveur.
2. Installe Node.js 20+ : https://nodejs.org/
3. Double-clique sur `start-aurel.bat`.
4. Ouvre l'une des adresses ci-dessus. Depuis un autre appareil du même Wi-Fi, remplace localhost par l'adresse IP locale du PC serveur.

## Bibliothèques
Dans l'administration, ajoute un nom, un type et le chemin d'un dossier existant sur le PC (ex. `D:\Medias\Films`). Les bibliothèques de type Films apparaissent dans l'interface Films.

Formats vidéo reconnus : MP4, M4V, MKV, AVI, MOV, WebM, MPG et MPEG. La lecture dépend des codecs pris en charge par le navigateur.

## Limites actuelles
Les visuels sont des placeholders. Les affiches TMDB, fiches détaillées, regroupement des sagas, saisons/épisodes, transcodage, sous-titres, comptes utilisateurs et accès distant sécurisé restent à développer.

## Sécurité
Usage prévu sur un réseau local de confiance. Aucun compte ni mot de passe n'est configuré. Ne redirige pas le port 8096 sur le routeur et n'expose pas le serveur à Internet.

## Journal
### 0.3.0 — Administration et Films
- Deux espaces web distincts.
- Tableau de bord et gestion des bibliothèques.
- Interface cinéma dédiée aux bibliothèques de films.
### 0.2.0 — Interface multimédia
- Scan des fichiers, grille et lecture navigateur.
### 0.1.0 — Fondation
- Serveur local et gestion des bibliothèques.
