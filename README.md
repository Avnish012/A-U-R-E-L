# AUREL Media

**Ton serveur multimédia privé, installé sur ton PC.**

AUREL Media comprend un serveur Windows auto-hébergé et une application Android qui s'y connecte. Le projet n'a pas besoin d'un site web : les vidéos restent sur les disques du PC et ne sont pas envoyées sur GitHub ou dans le cloud.

## Architecture

- `server/server.mjs` : serveur Node.js, bibliothèque locale et diffusion vidéo HTTP Range.
- `server/start-windows.ps1` : assistant Windows pour choisir le dossier multimédia et démarrer le serveur.
- `lib/main.dart` : application Flutter Android pour parcourir et lire la bibliothèque.
- `.github/workflows/windows-installer.yml` : compilation de l'installateur Windows 64 bits.

## Installateur Windows (.exe)

Le workflow fabrique `AUREL-Media-Setup-Windows-x64.exe` et inclut Node.js portable. L'utilisateur n'a donc pas à installer Node.js séparément.

Pour récupérer le programme après une compilation réussie :

1. Ouvre l'onglet **Actions** du dépôt GitHub.
2. Sélectionne **AUREL Media Windows Installer**.
3. Lance **Run workflow** si aucune compilation récente n'est disponible.
4. Ouvre l'exécution terminée avec le statut vert.
5. Dans **Artifacts**, télécharge **AUREL-Media-Windows-Installer-x64**, puis extrais le fichier `.exe`.

L'installateur ajoute un raccourci Windows. Au premier lancement, l'assistant demande le dossier contenant les vidéos, crée une clé privée et démarre le serveur. Garde cette clé : l'application Android en a besoin pour se connecter.

**Important :** aucun `.exe` n'est disponible tant que GitHub Actions n'a pas terminé avec succès et publié l'artefact. Une compilation en échec ne fournit aucun fichier téléchargeable.

## Démarrage manuel (alternative)

1. Installe Node.js 20 ou plus récent.
2. Ouvre PowerShell dans le dossier `server`.
3. Lance `powershell -ExecutionPolicy Bypass -File .\start-windows.ps1`.
4. Choisis le dossier de tes films et séries.
5. Conserve la clé privée affichée.

## Connexion locale et distante

- **À la maison :** le serveur et le téléphone peuvent communiquer sur le même Wi-Fi, même sans Internet.
- **À distance :** l'accès sécurisé via VPN ou tunnel HTTPS reste à configurer et tester. Ne redirige pas directement le port 8096 vers Internet.
- Le PC doit rester allumé et connecté pour diffuser les vidéos.

## État actuel

- Serveur local et API de bibliothèque : présents dans le dépôt.
- Application Android : connexion, bibliothèque, filtres Films/Séries et lecture vidéo.
- Installateur Windows : workflow de compilation présent ; la première compilation a révélé un chemin incorrect vers le compilateur Inno Setup. Le chemin est corrigé ; une nouvelle compilation automatique doit réussir avant publication du fichier EXE.
- Accès distant sécurisé : pas encore configuré ni testé.

## Compilation Android

Le workflow Android lance `flutter analyze` puis tente de compiler l'APK. L'analyse Flutter a réussi lors de la dernière exécution consultée, mais la compilation APK a encore échoué sur le problème Android embedding. Le dossier `android/` est généré dans le runner et n'est pas encore versionné.

## Sécurité et droits

AUREL Media ne fournit aucun catalogue de films. Configure uniquement des dossiers que tu es autorisé à diffuser. Ne partage jamais la clé privée du serveur.
