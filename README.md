# AUREL Media

AUREL Media est un serveur multimédia personnel inspiré des bibliothèques de Jellyfin, avec une identité et une interface originales.

## Première version — socle du serveur

- Serveur Node.js sans dépendance externe.
- Interface web en français, servie directement par le PC.
- Création de bibliothèques Films, Séries, Musique, Photos et Autre.
- Association d'une bibliothèque à un dossier existant du PC serveur.
- Retrait d'une bibliothèque sans supprimer les fichiers médias.
- Données des bibliothèques enregistrées localement dans `data/libraries.json`.
- Démarrage Windows par double-clic sur `start-aurel.bat`.

## Prérequis

- Windows 10 ou Windows 11.
- Node.js 20 ou plus récent.

## Démarrer sur Windows

1. Télécharge ou clone ce dépôt sur le PC qui hébergera les médias.
2. Installe Node.js 20+ si nécessaire : https://nodejs.org/
3. Double-clique sur `start-aurel.bat`.
4. Ouvre http://localhost:8096 dans ton navigateur.

Le serveur écoute sur le réseau local. Depuis un autre appareil du même Wi-Fi, ouvre `http://ADRESSE-IP-DU-PC:8096`. Autorise Node.js dans le pare-feu Windows uniquement sur le réseau privé si Windows le demande.

## Ajouter une bibliothèque

Dans le tableau de bord, choisis « Nouvelle bibliothèque », donne un nom, sélectionne un type et indique le chemin d'un dossier existant sur le PC serveur (par exemple `D:\Medias\Films`).

Le chemin est interprété sur la machine qui exécute le serveur, pas sur le téléphone ou l'ordinateur qui consulte le site.

## Sécurité et limites de cette première version

- Cette version est prévue pour un réseau local de confiance.
- Elle ne comporte pas encore de comptes, de mots de passe ni d'accès Internet distant. Ne redirige pas le port 8096 sur ton routeur et ne publie pas ce serveur sur Internet.
- Les bibliothèques sont enregistrées, mais l'indexation des films, séries, pochettes, la lecture vidéo/audio et la gestion des utilisateurs restent à développer.
- Les applications Android, Android TV et Windows seront étudiées après validation du serveur et du site.

## Vérification

Lancer `npm start`, puis ouvrir http://localhost:8096. Le point de contrôle du serveur est disponible sur `/api/health`.

## Journal des modifications

### 0.1.0 — Fondation
- Création du serveur local et du tableau de bord AUREL.
- Gestion initiale des bibliothèques et de leurs chemins de dossiers.
- Retrait sans suppression des fichiers sources.
