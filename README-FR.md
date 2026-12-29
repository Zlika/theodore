[:gb:](https://github.com/Zlika/theodore/blob/master/README.md)
[:fr:](https://github.com/Zlika/theodore/blob/master/README-FR.md)

Theodore - Emulateur Thomson MO/TO
=====================================

[![CI](https://github.com/Zlika/theodore/actions/workflows/compilation.yml/badge.svg)](https://github.com/Zlika/theodore/actions/workflows/compilation.yml)
[![Libretro Build Status](https://img.shields.io/badge/dynamic/json?url=https%3A%2F%2Fgit.libretro.com%2Fapi%2Fv4%2Fprojects%2F204%2Fpipelines%2Flatest%3Fref%3Dmaster&query=%24.status&label=Pipeline%20Status&logo=gitlab)](https://git.libretro.com/libretro/theodore/-/pipelines)
[![GitHub tag](https://img.shields.io/github/tag/Zlika/theodore.svg)](https://github.com/Zlika/theodore/releases)

Theodore est un "core" [libretro](https://github.com/libretro) émulant un ordinateur [Thomson](https://fr.wikipedia.org/wiki/Gamme_MOTO). Cet émulateur est dérivé des émulateurs [DCTO8D](http://dcto8.free.fr/), [DCTO9P](http://dcto9p.free.fr/) et [DCMO5](http://dcmo5.free.fr/) de Daniel Coulom, et supporte les modèles suivants: TO7, TO7/70, TO8, TO8D, TO9, TO9+, MO5, MO6 ainsi que l'Olivetti Prodest PC128 (un dérivé du MO6 pour le marché italien).

### :package: Instructions d'installation

Cet émulateur est disponible sur les plateformes suivantes :
* RetroArch : [Installer RetroArch](http://www.retroarch.com/?page=platforms), puis démarrer RetroArch et télécharger le core "theodore" via le "Core Updater".
* [Recalbox](https://www.recalbox.com/fr/)
* [Lakka](http://www.lakka.tv/)
* [Kodi](https://kodi.tv/)
* [Batocera](https://batocera.org/)
* [RetroPie](https://retropie.org.uk/)
* [RetroBat](https://www.retrobat.ovh/index2.html)
* [Steam](https://store.steampowered.com/app/1227442/RetroArch_Theodore/)

Il devrait être compatible avec toutes les plateformes supportées par RetroArch (Android, Linux, MacOS, Raspberry Pi, Windows, Nintendo...).

### :building_construction: Instructions de compilation

Cloner le dépôt (avec le sous-module src/libretro-common):
```
git clone --recurse-submodules https://github.com/Zlika/theodore.git
```
Sur Linux (et la plupart des autres plateformes) :
```
make
```
Le "core" peut alors s'exécuter avec un "frontend" libretro tel que RetroArch :
```
retroarch -L theodore_libretro.so
```

Pour compiler la version Android, le [NDK Android](https://developer.android.com/ndk/downloads/) doit être utilisé :
```
cd jni
ndk-build
```

Pour installer le core sur la version Steam de RetroArch sous Linux, après avoir compilé le core, copier le fichier du core ainsi que le fichier info correspondant avec ces commandes :
```
cp theodore_libretro.so ~/.local/share/Steam/steamapps/common/RetroArch/cores/
wget -O ~/.local/share/Steam/steamapps/common/RetroArch/cores/theodore_libretro.info https://github.com/libretro/libretro-super/blob/master/dist/info/theodore_libretro.info
```
Le core va ensuite apparaitre dans la liste des cores disponibles.

### :video_game: Correspondance des boutons de la manette

B => Bouton "Action"

Start => "Démarrer le programme". Simule la frappe d'une ou plusieurs touches sur le clavier pour démarrer un jeu. Cette fonctionnalité permet de démarrer la plupart des jeux sans avoir besoin d'un clavier. La touche simulée dépend du type de media chargé et de l'ordinateur émulé. Sur MO5/MO6/TO7/TO7-70, la commande utilisée dépend du format détecté pour le premier fichier de la cassette (BAS => RUN", BIN => LOADM"",,R).

| Media chargé | Modèle Thomson    | Touche                 |
| ------------ | ----------------- | ---------------------- |
| Disquette    | TO8/TO8D/TO9+     | Touche 'B' (BASIC 512) |
|              | TO9               | Touche 'D' (BASIC 128) |
|              | MO5               | RUN" + Entrée          |
| Cassette     | TO8/TO8D/TO9+     | Touche 'C' (BASIC 1.0) |
|              | TO9               | Touche 'E' (BASIC 1.0) |
|              | MO5/MO6/TO7       | RUN" ou LOADM"",,R + Entrée |
| Cartouche    | Tous sauf MO5/TO7 | Touche '0'             |
|              | TO7/TO7-70        | Touche '1'             |
|              | MO5               | Rien (cartouches déjà démarrées automatiquement sur le MO5) |

Si le jeu ne démarre pas, c'est sans doute qu'un autre BASIC doit être utilisé.

TO7 et TO7/70 : Quand une cartouche n'est pas chargée, la cartouche BASIC est automatiquement chargée (BASIC 1 pour le TO7, BASIC 128 pour le TO7/70).

A partir de la version 3.2, Theodore inclut une base de données interne de jeux nécessitant une séquence de démarrage spécifique. Si l'option "Use game hash for autostart" est activée et que le jeu est présent dans la base de données interne, sa séquence de démarrage spécifique sera utilisée.

**Fonctionnalité de clavier virtuel :** Le bouton Select permet d'afficher ou faire disparaitre le clavier virtuel. Le niveau de transparence du clavier peut être réglé dans les options du core.
Quand le clavier virtuel est affiché, l'utilisation des boutons de la manette change :
* Droite/Gauche/Haut/Bas : Déplacement au sein du clavier virtuel.
* B : Appuie sur la touche ayant le focus. Si le bouton est maintenu, la touche se répète automatiquement.
* A : Maintien permanent de la touche (ou relâchement si elle était déjà maintenue). Jusqu'à 3 touches peuvent être maintenues. La disparition du clavier virtuel relâche toutes les touches maintenues.
* Start : Raccourci pour appuyer sur la touche "Entrée".
* Y : Déplace le clavier virtuel en haut ou en bas de l'écran.

### :keyboard: Correspondance des touches spéciales du clavier

| Clavier Thomson | Clavier PC |
| ------------- | ------------- |
| STOP  | TAB  |
| CNT  | CTRL  |
| CAPSLOCK  | CAPSLOCK  |
| ACC  | BACKSPACE  |
| HOME  | HOME  |
| Flèches  | Flèches  |
| INS  | INSERT  |
| EFF  | DEL  |
| RAZ  | ALT  |
| F1-F5  | F1-F5  |
| F6-F10  | SHIFT+F1-F5  |
| Touche jaune (MO5) | SHIFT Gauche |
| BASIC (MO5/MO6) | SHIFT Droit |

RetroArch utilise beaucoup de raccourcis clavier, ce qui interfère avec l'émulation du clavier de ce core. Pour éviter ce problème, il suffit de configurer une "Hotkey" pour RetroArch, comme indiqué dans [Introduction to Hotkeys](https://docs.libretro.com/guides/retroarch-keyboard-controls/#introduction-to-hotkeys), et/ou basculer en mode "Game Focus" (touche "Arrêt Défil./Scroll Lock").

### :floppy_disk: Formats de fichiers supportés

L'émulateur peut lire les formats de fichiers suivants : *.fd et *.sap (disquettes), *.k7 (cassettes), *.m7/*.m5 et *.rom (cartouches).

### :repeat: Jeux multi-disquettes / multi-cassettes

Pour les jeux distribués sur plusieurs disquettes ou cassettes, créez un fichier texte `.m3u` listant les fichiers médias (un par ligne, chemins relatifs ou absolus) et chargez ce fichier à la place des fichiers médias :
```
#EXTM3U
#EXTINF:0,Disquette 1 - démarrage
blue-label_disk1.fd
#EXTINF:0,Disquette 2 - données
blue-label_disk2.fd
```
Quand le jeu demande le support suivant, ouvrez le menu de gestion des disques du frontend (sur RetroArch : Menu rapide → "Disc Control"), éjectez le média courant, sélectionnez le suivant dans la liste (ou utilisez "Load New Disc" pour parcourir n'importe quel fichier) et insérez-le.
Les labels des lignes `#EXTINF` (s'ils existent) sont affichés dans le menu de sélection des disques.

Certains jeux nécessitent également plusieurs types de médias en même temps, par exemple une cartouche Memo 7 (à la place de la cartouche BASIC) et une cassette. Créez un fichier `.m3u` listant tous les fichiers médias : le premier sert de média "principal" (autostart) et le premier fichier de chaque autre type de média est automatiquement chargé dans l'emplacement correspondant de la machine (connecteur cartouche, magnétophone, lecteur de disquettes) :
```
#EXTM3U
#EXTINF:0,Cassette du jeu
enigmatika.k7
#EXTINF:0,Cartouche Memo 7
memo7.rom
```
L'éjection/insertion d'un média dans le menu de gestion des disques n'affecte que l'emplacement du type de média sélectionné : changer la cassette n'éjecte pas la cartouche et réciproquement.

### :computer: Modèles Thomson émulés

Par défaut, l'émulateur essaye de déduire le modèle d'ordinateur à émuler en se basant sur le nom du fichier chargé (par exemple : saphir_to8.fd utilisera un TO8, pulsar_mo5.k7 utilisera un MO5, etc...). En dernier recours, un TO8 est émulé. En utilisant l'option "Thomson model", il est possible de forcer l'émulation d'un modèle particulier, ou d'utiliser l'option "Auto" décrite précédemment.

### :rewind: Sauvegardes instantanées et rembobinage

L'émulateur supporte la fonctionnalité de "save state" (sauvegarde instantanée) de libretro. Sur RetroArch, cette fonctionnalité est accessible par défaut via les touches F2 (sauvegarde), F4 (chargement), F6/F7 (changement du slot de sauvegarde). Sur Recalbox, cette fonctionnalité est accessible par défaut via les boutons Hotkey + Y (sauvegarde), Hotkey + X (chargement), et Hotkey + "Flèche haut/bas" (changement du slot de sauvegarde).
L'émulateur supporte également la fonctionnalité de "rewind" (rembobinage) de libretro. Sur RetroArch, cette fonctionnalité est accessible par défaut en pressant et maintenant la touche "R". Sur Recalbox, cette fonctionnalité est accessible par défaut en pressant et maintenant les boutons Hotkey et "Flèche Gauche".

### :innocent: Codes de triche

L'émulateur est compatible avec la fonctionnalité "cheat code" de RetroArch (cf. l'article en anglais [Cheat code searching creation interface](https://www.libretro.com/index.php/upcoming-retroarch-1-7-4-cheat-code-searchingcreation-interface-with-rumble-features/) pour savoir comment utiliser cette fonctionnalité).

Le dépôt [libretro-database-thomson](https://github.com/Zlika/libretro-database-thomson) contient des cheat codes pour certains jeux Thomson.

### :beetle: Désassembleur / Debugger

L'émulateur dispose d'un petit désassembleur / debugger. Il nécessite l'accès à la ligne de commande, et n'est donc pas disponible sur les plateformes pour lesquelles les entrée/sortie standards ne sont pas disponibles ou facilement accessibles.
L'émulateur doit être compilé avec l'option "DASM=1" pour activer cette fonctionnalité (les binaires produits par le buildbot de libretro n'activent pas cette fonctionnalité, donc vous devez compiler l'émulateur par vous-même).
```
make DASM=1
```
RetroArch doit être lancé depuis la ligne de commande :
```
retroarch -L theodore_libretro.so /chemin/vers/jeu
```
Ensuite, il faut ouvrir le menu de RetroArch et activer l'option "Interactive disassembler" de l'émulateur.
Depuis la ligne de commande, les commandes suivantes sont ensuite disponibles :
* Appuie sur la touche `Entrée` : debuggage pas-à-pas. A chaque pas sont affichés l'adresse courante (registre Program Counter), l'instruction exécutée, et la valeur courante des registres du processeur.
* `trace` ou `t` : mode "trace". L'émulateur va afficher toutes les instructions exécutées au fil de l'eau et sans arrêt (sauf si un point d'arrêt est rencontré).
* `run` ou `r` : mode "run". L'émulateur va exécuter toutes les instructions au fil de l'eau mais sans les afficher et sans arrêt (sauf si un point d'arrêt est rencontré).
* `exit` ou `quit` ou `q` : quitte le désassembleur / debugger.
* `bp clear` : efface tous les points d'arrêts.
* `bp list` : affiche la list des points d'arrêt actuellement définis.
* `bp pc xxxx` (avec xxxx un nombre hexadécimal) : ajout d'un point d'arrêt pour la valeur donnée du registre Program Counter.
* `bp read xxxx` (avec xxxx un nombre hexadécimal) : ajout d'un point d'arrêt lors de la lecture à l'adresse donnée.
* `bp write xxxx` (avec xxxx un nombre hexadécimal) : ajout d'un point d'arrêt lors de l'écriture à l'adresse donnée.
* `read xxxx` (avec xxxx un nombre hexadécimal): lit la valeur en mémoire à l'adresse données.
* `write xxxx yy` (avec xxxx et yy des nombres hexadécimaux): écrit la valeur yy en mémoire à l'adresse xxxx.

Une autre option de l'émulateur, "Break on illegal opcode", permet de passer automatiquement en mode pas-à-pas quand un opcode illégal est rencontré.

Sur les plateformes où le core n'a pas de console attachée (e.g. Windows), le debugger peut plutôt échanger ses commandes et ses sorties avec un client TCP, en compilant l'émulateur avec l'option "DBG_TCP=1" (en plus de "DASM=1") :
```
make DASM=1 DBG_TCP=1
```
Le core attend alors les commandes sur `tcp://127.0.0.1:6809` : connectez-vous avec n'importe quel client TCP (e.g. `telnet 127.0.0.1 6809` ou netcat) et utilisez les mêmes commandes que ci-dessus.
Quand le debugger a besoin d'une entrée utilisateur (mode pas-à-pas, points d'arrêt), l'émulateur se bloque jusqu'à ce qu'un client TCP soit connecté, de la même manière que la version console qui attend une commande sur l'entrée standard : cela permet de debugger dès les premières instructions exécutées. La demande de connexion est affichée sur la console avant toute sortie du debugger :
```
Theodore debugger waiting TCP connection on port 6809...
```
et les premières instructions sont ensuite affichées sur le client une fois celui-ci connecté. Si le client se déconnecte, l'émulateur attend à nouveau une connexion.
Le port d'écoute est 6809 par défaut et peut être changé à la compilation avec l'option make "DBG_TCP_PORT", qui définit le symbole de compilation "THEODORE_DBG_TCP_PORT" :
```
make DASM=1 DBG_TCP=1 DBG_TCP_PORT=7000
```
Le debugger attend alors les connexions sur `tcp://127.0.0.1:7000`.
