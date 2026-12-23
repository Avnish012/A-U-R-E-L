# Accès distant privé AUREL

AUREL n'utilise pas de compte cloud. Pour accéder au PC depuis l'extérieur, le réseau doit transporter le trafic dans un VPN privé.

## Architecture recommandée

- Le serveur AUREL reste sur le PC et écoute sur son port local 8096.
- Un VPN WireGuard relie les appareils autorisés au réseau privé.
- Le routeur ne doit jamais rediriger le port TCP 8096 vers Internet.
- Seul le port UDP choisi pour WireGuard peut être redirigé vers le PC ou le routeur qui héberge WireGuard.
- L'application Android TV utilise ensuite l'adresse privée du PC AUREL à travers le VPN et s'authentifie avec AUREL ID.

## Conditions nécessaires

1. Une connexion Internet à domicile avec une adresse IPv4 publique joignable, ou une IPv6 publique correctement filtrée.
2. L'accès à l'administration du routeur pour créer la redirection UDP WireGuard et une réservation DHCP pour le PC.
3. WireGuard installé et configuré sur le PC/routeur et sur chaque appareil distant.
4. Des clés privées distinctes par appareil. Ne jamais partager la clé privée du PC serveur.

Si le fournisseur d'accès utilise un CGNAT, une redirection de port classique ne fonctionnera pas. Il faudra demander une IPv4 publique au fournisseur ou choisir un relais/VPS que vous administrez vous-même. Ce dernier choix implique un serveur externe et doit donc être accepté explicitement.

## Vérifications avant activation

- Tester d'abord AUREL ID sur le réseau local.
- Vérifier que les appareils non connectés au VPN ne peuvent pas atteindre le serveur.
- Tester la révocation d'un appareil depuis AUREL ID.
- Vérifier que le pare-feu Windows n'autorise que le trafic nécessaire.
- Ne jamais publier les fichiers de configuration WireGuard, les clés privées, les mots de passe ou les jetons AUREL ID.

Cette documentation ne configure pas automatiquement le routeur : le modèle de routeur, le type d'adresse publique et le pare-feu du PC doivent être connus avant de générer une configuration exacte.
