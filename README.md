# AUREL Media

**Votre cinéma privé. Chez vous.**

AUREL Media est un projet indépendant composé d'un serveur multimédia auto-hébergé et d'une application Android. Le serveur fonctionne sur l'ordinateur privé de l'utilisateur et diffuse les vidéos depuis les dossiers choisis par celui-ci. Les fichiers ne sont pas téléversés sur GitHub ni sur un hébergement cloud.

## Architecture actuelle

- `server/server.mjs` : serveur HTTP Node.js sans dépendance externe.
- `server/start-windows.ps1` : assistant Windows pour choisir le dossier vidéo, générer une clé d'accès et démarrer le serveur.
- `lib/main.dart` : application Flutter Android en français.
- Le téléphone se connecte au serveur par son adresse IP locale et une clé d'accès.
- Le serveur analyse récursivement les dossiers et détecte les formats MP4, MKV, AVI, MOV, M4V, WebM, MPEG, MPG et TS.
- La lecture vidéo utilise des réponses HTTP avec prise en charge des requêtes Range pour permettre la navigation dans la vidéo.
- L'accès aux routes de bibliothèque et de lecture est protégé par une clé Bearer. Les comparaisons de clés utilisent une comparaison à temps constant.

## Démarrer le serveur sur Windows 11

1. Installe Node.js 20 ou plus récent.
2. Ouvre PowerShell dans le dossier `server` du dépôt.
3. Lance : `powershell -ExecutionPolicy Bypass -File .\\start-windows.ps1`.
4. Choisis le dossier qui contient tes films et tes séries.
5. Le serveur affiche une clé privée et le port 8096. Conserve la clé.
6. Trouve l'adresse IPv4 locale de ton ordinateur avec `ipconfig` (par exemple `192.168.1.25`).
7. Sur le téléphone connecté au même Wi-Fi, ouvre AUREL Media et configure `http://192.168.1.25:8096` avec la clé affichée.

Le serveur écoute sur le réseau local. Pour l'instant, utilise-le uniquement sur un réseau privé de confiance. N'expose pas directement le port 8096 sur Internet. L'accès distant avec HTTPS/VPN et une gestion de comptes devra être ajouté avant toute utilisation hors du domicile.

## État du développement

### Première fondation livrée dans le dépôt
- Remplacement de l'ancien lecteur musical par une application Android orientée vidéo.
- Écran de connexion au serveur et mémorisation locale de l'adresse et de la clé.
- Liste de la bibliothèque, filtres Films/Séries, actualisation et lancement du lecteur.
- Serveur local avec analyse récursive de dossiers et diffusion vidéo HTTP Range.
- Assistant Windows qui permet de choisir le dossier sans modifier manuellement un fichier de configuration.

### Prochaines étapes
1. Tester le serveur sur un vrai PC Windows et vérifier la lecture sur le téléphone.
2. Améliorer l'identification des films/séries, saisons et épisodes et ajouter les métadonnées/affiches via une source autorisée.
3. Ajouter profils, comptes, reprise de lecture, favoris et historique persistants.
4. Ajouter sous-titres, sélection de pistes audio et transcodage pour les formats non compatibles.
5. Créer une interface d'administration du serveur.
6. Préparer l'accès distant sécurisé et les applications Android TV et Windows.

## Sécurité et droits
AUREL Media ne fournit aucun catalogue de films. L'utilisateur configure ses propres dossiers et doit disposer des droits nécessaires pour accéder aux vidéos qu'il diffuse. La clé du serveur est un secret : ne la publie pas dans le dépôt GitHub. La version initiale est conçue pour le réseau local privé, pas pour une exposition Internet directe.

## Développement Flutter
Installe Flutter, puis lance :

```bash
flutter pub get
flutter run
```

Le workflow GitHub Actions `.github/workflows/android.yml` construit l'APK Android de test.
