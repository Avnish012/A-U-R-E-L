# AUREL Media

**Votre cinéma privé. Chez vous.**

AUREL Media est un serveur multimédia auto-hébergé avec une application Android et une interface web de streaming. Les vidéos restent sur les disques de l'ordinateur de l'utilisateur : elles ne sont pas téléversées sur GitHub ni sur un hébergement cloud.

## Architecture

- `server/server.mjs` : serveur Node.js, bibliothèque locale, authentification et diffusion vidéo HTTP Range.
- `server/start-windows.ps1` : assistant Windows pour choisir le dossier multimédia et démarrer le serveur.
- `web/` : site web AUREL Media et espace d'administration.
- `lib/main.dart` : application Flutter Android utilisant la même API et la même bibliothèque.

## Interface web

Lorsque le serveur est lancé, ouvre dans ton navigateur :

- Sur le PC : `http://localhost:8096`
- Sur un autre appareil du même Wi-Fi : `http://ADRESSE-IP-DU-PC:8096`

Connecte-toi avec la clé privée affichée au démarrage. Le site permet de parcourir les vidéos, filtrer Films/Séries, lancer le lecteur intégré, actualiser la bibliothèque et ouvrir l'espace Administration. L'administration actuelle permet de consulter le nombre de vidéos et relancer une analyse. Les fonctions avancées (comptes multiples, rôles, gestion des dossiers depuis le navigateur, affiches et métadonnées) restent à développer.

## Démarrer sur Windows 11

1. Installe Node.js 20 ou plus récent.
2. Ouvre PowerShell dans le dossier `server` du dépôt.
3. Lance : `powershell -ExecutionPolicy Bypass -File .\\start-windows.ps1`.
4. Choisis le dossier qui contient tes films et tes séries.
5. Garde la clé privée affichée dans PowerShell.
6. Ouvre `http://localhost:8096` sur le PC ou utilise l'adresse IP locale depuis ton Wi-Fi.

L'application Android se connecte au même serveur avec l'adresse et la clé d'accès.


## Installateur Windows (.exe)

Le dépôt contient maintenant la recette de construction d'un installateur Windows 64 bits :
- Inno Setup crée un assistant d'installation et les raccourcis Windows.
- Le runtime Node.js portable est inclus dans l'installation : il n'est pas nécessaire d'installer Node.js séparément.
- Le lanceur demande de sélectionner le dossier des films/séries, génère une clé privée, puis démarre le serveur local.
- Les fichiers vidéo restent dans le dossier choisi sur le PC.

Pour obtenir le fichier : ouvre l'onglet **Actions** du dépôt GitHub, sélectionne **AUREL Media Windows Installer**, lance **Run workflow**, puis télécharge l'artefact **AUREL-Media-Windows-Installer-x64** lorsque l'exécution est terminée. Le fichier produit est `AUREL-Media-Setup-Windows-x64.exe`.

Au premier démarrage, autorise l'accès réseau privé dans le pare-feu Windows si Windows le demande. Conserve la clé affichée : elle est nécessaire pour connecter l'application Android et l'interface web. L'installateur est en cours d'automatisation et doit encore réussir sa première compilation CI avant que le téléchargement soit disponible.

## Accès local et distant

- **Local :** fonctionne sur le réseau Wi-Fi domestique, même si la connexion Internet est coupée, tant que le PC serveur et l'appareil client restent connectés au même réseau.
- **Distant :** l'architecture permet de passer par un VPN privé ou un tunnel HTTPS sécurisé. Cette configuration n'est pas encore incluse ni activée. Ne redirige pas le port 8096 directement sur Internet. Le PC doit rester allumé et connecté pour regarder les vidéos à distance.

La session web utilise un cookie HttpOnly après validation de la clé du serveur. La version actuelle reste une première version à clé partagée, pas encore une gestion complète de comptes individuels. Pour un accès distant, utilise uniquement un VPN/tunnel privé correctement protégé jusqu'à ce que l'authentification multi-utilisateur et la configuration HTTPS soient finalisées.

## État du développement

### Déjà présent dans le dépôt
- Serveur local avec analyse récursive des dossiers vidéo.
- Lecture vidéo HTTP Range, nécessaire pour le streaming et la navigation dans la vidéo.
- Application Android : connexion, bibliothèque, filtres Films/Séries et lecteur vidéo.
- Interface web : connexion, navigation dans la bibliothèque, filtres, lecteur intégré et administration de base.
- Administration : état de la bibliothèque et relance de l'analyse.

### Qualité et tests
- Le test widget vérifie que l'écran principal AUREL Media se construit et affiche ses éléments essentiels.
- Le workflow Android lance `flutter analyze` avant de compiler l'APK. Le test personnalisé remplace le test modèle généré automatiquement par `flutter create`.

### Prochaines étapes
1. Tester le site web et le serveur sur un PC Windows réel et plusieurs navigateurs.
2. Ajouter affiches, fiches de films, saisons et épisodes mieux identifiés.
3. Ajouter des comptes individuels, profils, rôles et historique de lecture.
4. Ajouter une gestion des dossiers et paramètres depuis l'administration.
5. Configurer et tester l'accès distant sécurisé (VPN/tunnel HTTPS), sans exposer le port brut.
6. Ajouter sous-titres, pistes audio, transcodage et clients Android TV/Windows.

## Développement Flutter

L’interface Flutter utilise désormais le package Material autonome `material_ui`, conformément à la migration introduite dans Flutter 3.50. Les widgets statiques de l’écran vide sont également déclarés `const` pour garder `flutter analyze` propre.


```bash
flutter pub get
flutter run
```

Le workflow GitHub Actions `.github/workflows/android.yml` génère le projet Android si nécessaire, impose explicitement le marqueur Android embedding v2 dans le manifeste en conservant le préfixe XML `android:` attendu par Flutter 3.50, vérifie sa présence, puis analyse et compile l'APK. Le dossier `android/` est généré dans le runner et n'est pas encore versionné dans le dépôt.

## Sécurité et droits

AUREL Media ne fournit aucun catalogue de films. L'utilisateur configure ses propres dossiers et doit disposer des droits nécessaires pour diffuser les vidéos. Ne publie jamais la clé du serveur. L'interface web est servie par le PC lui-même et n'héberge pas les fichiers vidéo sur GitHub.
