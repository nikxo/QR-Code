# Simulation d'une application pour l'accès aux menus de différents restaurant pour les clients 

## Description
L'objectif de ce projet est de simuler une application de visualisation de menus via des codes QR.  
Il utilise un code programmé en C, ce code utilise des tubes nommés (FIFOs) entre le client, un serveur de routage et plusieurs serveurs de données.

Le projet permet notamment l'envoie de requêtes, la réception de données (réponses) ainsi que la gestion des erreurs.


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

`git clone https://git.esiee.fr/beaudetn/el-3032.git`
`cd repertoire_clone`

2. Lancer avec make :

make

Le binaire client, routage et data seront générés.


## Exécution

Pour lancer le test du system `make test`

Puis entrer les QR codes manuellement.


Auteurs : Vadim LEUPE, Nicolas BEAUDET


# Structure du projet
```
├── src/                      # Code source
│   ├── log.c                 # Fonctions de log --- Rien à faire
│   ├── log.h                 # En-tête des fonctions de log --- Rien à faire
│   ├── message.c             # Fonctions de message --- À compléter
│   └── message.h             # En-tête des fonctions de message --- À compléter
├── LICENSE                   # License
├── Makefile                  # Makefile
└── README.md                 # Ce fichier
```