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

# Usage

## Run --- Test

Execute le programme de test.

```shell
> make
```

## Clean

Nettoie les fichiers intermédiaires.

```shell
> make clean
```

## Clean all

Nettoie tous les fichiers générés.

```shell
> make deepclean
```

## Format

Formatte le code source.

```shell
> make format
```

## Lint --- Tidy

Lint le code source.

```shell
> make tidy
```

## Valgrind

Vérifie les fuites mémoires.

```shell
> make message.valgrind
```

# Gère les messages

## Demande

```
|D|<serveur - 4 chiffres>|<site - 4 chiffres>|<menu - 4 chiffres>||
```

## Réponse

```
|R|<serveur - 4 chiffres>|<site - 4 chiffres>|<menu - 4 chiffres>|<message - text>|
```

## Erreur

```
|E|<serveur - 4 chiffres>|<site - 4 chiffres>|<menu - 4 chiffres>|<message - text>|
```


# Tooling

## Clang

Clang est un compilateur C.

Votre distribution Linux doit avoir un paquet nommé `clang` ou équivalent.

### Example --- Debian

```shell
> sudo apt install clang
```

## Valgrind

Valgrind est un outil de débogage qui permet de détecter les fuites mémoires.

Votre distribution Linux doit avoir un paquet nommé `valgrind` ou équivalent.

### Example --- Debian

```shell
> sudo apt install valgrind
```

## Clang-format

Clang-format est un outil de formatage de code.

Votre distribution Linux doit avoir un paquet nommé `clang-format` ou équivalent.

### Example --- Debian

```shell
> sudo apt install clang-format
```

## Clang-tidy

Clang-tidy est un outil d'analyse statique de code.

Votre distribution Linux doit avoir un paquet nommé `clang-tidy` ou équivalent.

### Example --- Debian

```shell
> sudo apt install clang-tidy
```

## include-what-you-use

Include-what-you-use est un outil qui vérifie que les fichiers d'en-tête inclus sont nécessaires.

Votre distribution Linux doit avoir un paquet nommé `include-what-you-use` ou équivalent.

### Example --- Debian

```shell
> sudo apt install iwyu
```


# ToDo

- [ ] Ajouter les champs dans la structure de message (dans `message.h`)
- [ ] Ajouter les arguments dans les fonctions `message_init` et `message_free` (dans `message.h` et `message.c`)
- [ ] Ajouter le code des fonctions de message (dans `message.c`)
- [ ] Compléter les tests des fonctions de message (`ToDo` dans `message.c`)
- [ ] `make` doit finir sur le message `All tests passed!`
- [ ] `make message.valgrind` ne doit pas indiquer de fuite mémoire (`still reachable` sont ok).
