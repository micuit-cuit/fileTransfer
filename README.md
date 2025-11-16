# FileTransfer

Un programme en C pour le transfert bidirectionnel de fichiers entre deux machines sur un réseau local utilisant les protocoles UDP et TCP.

## Description

Ce programme permet à deux machines de se découvrir automatiquement sur un réseau local et d'échanger des fichiers de manière bidirectionnelle. Il utilise :
- **UDP** pour la découverte automatique des pairs sur le réseau
- **TCP** pour le transfert sécurisé des fichiers

## Fonctionnalités

- ✅ Découverte automatique des pairs via broadcast UDP
- ✅ Transfert bidirectionnel de fichiers
- ✅ Vérification de compatibilité des versions
- ✅ Détection automatique de l'adresse IP locale
- ✅ Gestion des erreurs et tentatives de reconnexion

## Prérequis

- Système Linux/Unix
- Compilateur GCC
- Accès réseau local

## Compilation

```bash
gcc -o filetransfer fileT_ClientServer.c
```

## Utilisation

### Mode serveur/client automatique
```bash
# Lancer sans fichier (mode réception uniquement)
./filetransfer

# Lancer avec un fichier à envoyer
./filetransfer /chemin/vers/fichier.txt
```

### Aide
```bash
./filetransfer -h
./filetransfer --help
```

## Comment ça fonctionne

1. **Découverte** : Le programme envoie un broadcast UDP sur le port 54321 pour découvrir les autres instances
2. **Négociation** : Les pairs échangent leurs informations (IP, mode, version)
3. **Transfert** : Les fichiers sont transférés via TCP de manière bidirectionnelle

## Configuration réseau

- **Port par défaut** : 54321 (UDP et TCP)
- **Adresse de broadcast** : détectée automatiquement
- **Version actuelle** : 82

## Architecture du code

### Fonctions principales

- `main()` : Point d'entrée, gestion de la découverte et orchestration des transferts
- `get_local_ip()` : Détection automatique de l'adresse IP locale
- `getServerDiscovery()` : Réception des messages de découverte UDP
- `sendFile()` : Envoi d'un fichier via TCP
- `serverTCPListen()` : Réception d'un fichier via TCP
- `addrCreate()` : Création des structures d'adresses réseau

### Protocole de communication

Le programme utilise un protocole personnalisé avec des messages au format :
```
IP/MODE/VERSION
```

Où :
- `IP` : Adresse IP de l'expéditeur
- `MODE` : Mode de fonctionnement (`b` = broadcast, `r` = réponse, `f` = fichier)
- `VERSION` : Numéro de version du programme

## Structure du projet

```
fileTransfer/
├── fileT_ClientServer.c    # Code source principal
├── versionNumber          # Fichier de version
├── build                 # commande de compilation
├── .gitignore           # Fichiers ignorés par Git
└── README.md           # Ce fichier
```

## Exemples d'utilisation

### Transfert simple entre deux machines

**Machine A** :
```bash
./filetransfer document.pdf
```

**Machine B** :
```bash
./filetransfer
```

Le programme négociera automatiquement qui envoie quoi à qui.

### Transfert bidirectionnel

**Machine A** :
```bash
./filetransfer fichier_A.txt
```

**Machine B** :
```bash
./filetransfer fichier_B.txt
```

Les deux fichiers seront échangés automatiquement. (actuellement ne fonctionne pas. faire le en deux étapes séparées)

## Dépannage

### Problèmes courants

1. **Erreur de socket** : Vérifiez que le port 54321 n'est pas utilisé
2. **Pas de découverte** : Vérifiez la configuration du firewall
3. **Version incompatible** : Assurez-vous que les deux machines utilisent la même version

### Messages d'erreur

- `ERROR opening socket` : Problème de création de socket
- `ERROR on bind` : Port déjà utilisé ou permissions insuffisantes
- `ERROR connecting to server` : Impossible de se connecter au pair

## Développement


### Modifier le port

Changez la ligne suivante dans le code :
```c
#define PORT 54321
```

### Mettre à jour la version

Modifiez la ligne suivante dans le code :
```c
#define VERSION "82"
```

Et le fichier `versionNumber` si nécessaire.

## Sécurité

⚠️ **Attention** : Ce programme est conçu pour un usage sur réseau local de confiance. Il n'inclut pas de chiffrement ou d'authentification.

## Licence

Projet personnel - Utilisation libre.

## Contribution

Les contributions sont les bienvenues ! N'hésitez pas à ouvrir des issues ou des pull requests.