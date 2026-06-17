# Oscilloscope Numérique Temps Réel (PMND)

![C](https://img.shields.io/badge/C-00599C?style=for-the-badge&logo=c&logoColor=white) 
![STM32](https://img.shields.io/badge/STM32-03234B?style=for-the-badge&logo=stmicroelectronics&logoColor=white) 
![SDL2](https://img.shields.io/badge/SDL2-171E26?style=for-the-badge&logo=libsdl&logoColor=white) 
![Linux](https://img.shields.io/badge/Linux-FCC624?style=for-the-badge&logo=linux&logoColor=black)
![Windows](https://img.shields.io/badge/Windows-0078D6?style=for-the-badge&logo=windows&logoColor=white)
![macOS](https://img.shields.io/badge/macOS-000000?style=for-the-badge&logo=apple&logoColor=white)

Ce projet est un oscilloscope numérique haute performance développé en C. Il permet l'acquisition, l'affichage en temps réel et la sauvegarde d'un signal analogique à une fréquence d'échantillonnage de 50 kHz.

Conçu dans le cadre de la formation en ingénierie 3EII à l'INSA Rennes, ce projet a été réalisé par :
* **Enzo ANIFRANI** 		-*Enzo-charles-kokou.Anifrani@insa-rennes.fr*
* **Yasmine BERNARD**	 	-*Yasmine.Bernard@insa-rennes.fr*
* **Oulimata Ndiaye**		-*Oulimata.Ndiaye@insa-rennes.fr*
* **Lanré Mahfouz HOUESSOU**  	-*lanre-mahfouz.houessou@insa-rennes.fr*
* **Efe-Cagin Yildirim**  	-*Efe-Cagin.Yildirim@insa-rennes.fr*

Sous la supervision de **M. Hugo MIOMANDRE**.

Ce système repose sur une architecture MVC (Modèle-Vue-Contrôleur) multithreadée et **Lock-Free** : utilisation d'un buffer circulaire et d'index absolus permettant une séparation stricte entre les threads, sans aucun verrou mutex. Cela garantit l'absence de blocage entre le thread d'acquisition et l'interface graphique, et assure une sauvegarde continue des données sans perte.

## 1. Fonctionnalités Principales

* **Acquisition Haute Fréquence :** 50 000 échantillons par seconde via UART (Baudrate : 1 000 000).
* **Architecture Lock-Free :** Buffer circulaire avec index absolus permettant une séparation stricte entre les threads d'acquisition, d'affichage et de sauvegarde, sans aucun verrou mutex.
* **Détection de Port Hybride :** Le logiciel détecte automatiquement la carte STM32 sous Linux, macOS et Windows. L'utilisateur peut également forcer un port spécifique en argument.
* **Mode Simulation :** Si aucune carte n'est détectée, le logiciel bascule automatiquement en mode DEMO (génération d'une sinusoïde modulée) pour éviter tout crash de l'interface graphique.
* **Data Logging :** Sauvegarde asynchrone et continue des mesures dans un fichier CSV (`mesures_energie.csv`) via un thread dédié.
* **Trigger et Snapshot :** Détection de front montant sur seuil configurable, avec isolation d'une fenêtre de données centrée autour de l'événement.

## 2. Matériel et Prérequis

### Matériel
* Carte STM32F446RE (Nucleo).
* Signal analogique connecté sur la broche ADC (PA1).

### Prérequis Logiciels (PC)
Pour compiler l'interface PC sous Linux (Ubuntu/Debian), les paquets SDL2 sont nécessaires :
```bash
sudo apt update
sudo apt install build-essential libsdl2-dev libsdl2-ttf-dev
```

## 3. Compilation et Exécution (Interface PC)

Depuis le dossier racine (où se trouve ce README), placez-vous dans le répertoire du code source et lancez la compilation via le Makefile :
```bash
cd ProjetPMND
make
```

### Lancement de l'application
Le logiciel intègre une détection automatique du port série. Lancez simplement :
```bash
./oscillo
```

Si votre système assigne un port non standard, vous pouvez le spécifier manuellement :
* Sous Linux / macOS : `./oscillo /dev/ttyUSB1`
* Sous Windows : `oscillo.exe COM4`

## 4. Flashage de la carte STM32

Pour déployer le programme sur la carte STM32 sans environnement de développement lourd, utilisez le fichier binaire exécutable (`energie.bin`) situé dans le dossier `tools/`.

*Note : Les commandes ci-dessous supposent que vous êtes à la racine du projet. Si vous êtes déjà dans le dossier `tools/`, retirez simplement le préfixe `tools/` des chemins de fichiers.*

Branchez la carte STM32 Nucleo à votre ordinateur via USB, puis suivez la méthode correspondant à votre système :

### Sous Linux
1. Repérez le point de montage de la carte (généralement dans `/media/$USER/NODE_F446RE/`).
2. Depuis la racine du projet, copiez le fichier en forçant la synchronisation mémoire :
```bash
cp tools/energie.bin /media/$USER/NODE_F446RE/
sync
   ```

### Sous macOS
1. La carte est montée automatiquement dans le dossier `/Volumes/`.
2. Exécutez la commande :
```bash
   cp tools/energie.bin /Volumes/NODE_F446RE/
sync
   ```
   
### Sous Windows
1. Ouvrez l'Explorateur de fichiers. La carte apparaîtra comme une clé USB nommée `NODE_F446RE`.
2. Faites un glisser-déposer du fichier `energie.bin` à l'intérieur de ce lecteur.
3. Attendez que la LED de la carte cesse de clignoter.


## 5. Dépannage et Debug (Pour aller plus loin)

### Comprendre le flux de données
Afin de garantir une fréquence d'échantillonnage de 50 kHz sans saturer la bande passante, la communication UART entre la carte STM32 et le PC utilise un **protocole binaire strict** synchronisé par un header `0xAAAA`. Chaque paquet contient 50 échantillons de 2 octets chacun, ce qui réduit la surcharge de communication par rapport à un envoi texte caractère par caractère.

Par conséquent, l'utilisation d'un moniteur série textuel classique (comme PuTTY, minicom ou screen) affichera des caractères non imprimables. C'est un comportement normal.

### Activer l'affichage des données brutes
Si vous souhaitez observer les valeurs décimales brutes reçues par le PC en temps réel (pour vérifier le bon fonctionnement de l'ADC avant le traitement MVC), un mode debug est intégré au code source :

1. Ouvrez le fichier `Serie.c`.
2. Localisez la fonction `lire_valeur_serie()`.
3. Décommentez la ligne d'affichage de debug prévue à cet effet :
   `printf("%d \n", valeur_brute);`
4. Recompilez le projet avec la commande `make` et relancez `./oscillo`.

## 6. Contrôles de l'interface

| Touche 		| Action 						|
|-----------------------|-------------------------------------------------------|
| `Espace`		| Pause / Reprise de l'affichage			|
| `M` 			| Activer / Désactiver les curseurs différentiels 	|
| `F11`			| Basculer en mode plein écran				|
| `K` 			| Reprendre l'affichage après une capture trigger 	|
| `←` `→` 		| Diminuer / Augmenter la base de temps 		|
| `↑` `↓`		| Diminuer / Augmenter l'échelle Y (V/div) 		|
| Molette souris 	| Changer la base de temps 				|
| Shift + Molette 	| Changer l'échelle Y 					|
| `S` 			| Quitter l'application 				|


### Déconnexion de la carte
Si la carte STM32 est débranchée pendant l'utilisation, l'application s'arrête. Pour reprendre l'acquisition, rebranchez la carte puis relancez :
```bash
./oscillo
```

## 7. Organisation du dépôt

Le dépôt est structuré de la manière suivante :

* **`Projet-PNMD/`** : Contient l'ensemble du code source de l'interface PC (Modèle-Vue-Contrôleur, gestion SDL2, threads d'acquisition et de sauvegarde) ainsi que son `Makefile`.
* **`Rapports des reunions/`** : Regroupe tous les comptes-rendus, suivis de réunions et rapports intermédiaires du projet.
* **`tools/`** : Contient le fichier binaire compilé de production (`energie.bin`) prêt à être flashé directement sur la carte STM32.
* **`projet_stm32.zip`** : Archive propre contenant l'intégralité du projet source STM32 (dossiers `Core`, `Drivers` et configuration `.ioc` sous STM32CubeIDE), isolée afin de ne pas interférer avec le code de l'interface PC.
* **`Ancien model/`** : Fichiers d'historique et anciennes versions de recherche du projet.
