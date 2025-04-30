# Simulation d'une application pour l'accès aux menus de différents restaurant pour les clients

## Description
L'objectif de ce projet est de simuler une application de visualisation de menus via des codes QR.  
Il utilise un code programmé en C, ce code utilise des tubes nommés (FIFOs) entre le client, un serveur de routage et plusieurs serveurs de données.

Le projet permet notamment l'envoie de requêtes, la réception de données (réponses) ainsi que la gestion des erreurs.



# Structure du projet
```
Projet/
├── build/                     # Dossier de build (artéfacts générés)
├── cmake-build-debug/         # Build CMake en mode Debug
├── logs/                      # Dossier log valgrind
├── Pipe_file/                 # Arborescence des FIFOs pour la comm
│   ├── Client/                # → canaux clients
│   │   ├── In/                #     FIFOs entrantes (client → handler)
│   │   └── Out/               #     FIFOs sortantes (handler → client)
│   └── Server/                # → canaux serveurs
│       ├── In/                #     FIFOs entrantes (handler → serveur)
│       └── Out/               #     FIFOs sortantes (serveur → handler)
├── src/                       # Code source commun (log, message, pipe…)
│   ├── headers/               # En-têtes partagées
│   │   ├── log.h              # Déclarations de log
│   │   ├── message.h          # Déclarations de message
│   │   └── pipe.h             # Déclarations de gestion de FIFO
│   ├── log.c                  # Implémentation des fonctions de log
│   ├── message.c              # Implémentation des fonctions de message
│   └── pipe.c                 # Implémentation des fonctions de pipe
├── sys/                       # Modules système
│   ├── build/                 # Artefacts/scripts de build propres
│   ├── client/                # Module client
│   │   ├── client.c           # Implémentation du client       
│   │   └── client.h           # Interface du client            
│   ├── data/                  # Module “serveur de données”
│   │   ├── data.c             # Implémentation des requêtes     
│   │   ├── data.h             # Interface des données           
│   │   ├── Lieux.txt          # Mapping site → fichier de menu
│   │   ├── la_coupole.txt     # Exemples de menus
│   │   ├── Le_café_de_Jojo.txt
│   │   └── resto-gare.txt
│   └── routage/               # Module de routage
│       ├── routage.c          # Implémentation du router        
│       ├── routage.h          # Interface du router             
│       └── Server_list.txt    # Liste des serveurs
├── tests/                     # Tests unitaires et d’intégration
│   └── tests/                 # (fichiers de tests)
├── .gitignore                 # Règles Git ignore
├── LICENSE                    # Licence du projet
├── Makefile                   # Règles de compilation
└── README.md                  # Documentation du projet


```

## Architecture

________        ____________________        _____________________
|Client| <----> |Serveur de Routage| <----> |Serveurs de Données|


## Processus :

Chaque client crée deux FIFOs :

- Pipe_file/Client/Out/client_<id> pour envoyer

- Pipe_file/Client/In/client_<id> pour recevoir

Serveur de Routage :

- Crée des FIFOs sous :

	- Pipe_file/Server/In/<nom>_<id>

	- Pipe_file/Server/Out/<nom>_<id>

- Reçoit les messages de type '**D**' (Demande), cherche la route, et envoie la demande vers le bon serveur de donnée.

- Reçoit la réponse '**R**' (Réponse) ou '**E**' (Erreur) de la part du serveur de donnée et renvoie au client le message complet.


Serveur de Données :

- Lit deux fichiers :

	- Fichier de lieux (**Lieu.txt**) : "NomSite" site_id "menu_file"

	- Fichier de menus (**Nom_Menu.txt**) : menu_id "libellé"

- Sur requête **D**, renvoie :

	- **R** + contenu du menu qui a été trouvé.

	- **E** + message d’erreur.

## Pré-requis

Compilateur : **gcc**


## Compilation
1. Clonez le dépôt :
```shell
   git clone https://git.esiee.fr/beaudetn/el-3032.git && cd el-3032
```

2. Initialisation avec make :

```shell
   make init
```
Le binaire client, routage, data et les dossiers necessaires seront générés.

## Make Rule

Pour lancer le test du system :
``` shell
   make test
```
Puis entrer les QR codes manuellement.
#### !! Après avoir fini, pensez à fermer tous les terminaux liés !!

Pour tester avec Valgrind :
``` shell
   make valgrind
```
Les logs sont present dans le dossier logs

### Auteurs
Vadim LEUPE, Nicolas BEAUDET

