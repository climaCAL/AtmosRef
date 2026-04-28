# AtmosRef
Transmetteur de référence

## Installation & Utilisation
### ESP-IDF pour VS Code
ESP-IDF (Espressif IoT Development Framework)

Ce guide détaille la mise en place de l'environnement de développement pour les microcontrôleurs Espressif (ESP32, ESP32-S, ESP32-C, etc.) sous Visual Studio Code.

#### 1. Prérequis 
Avant de commencer, assurez-vous d'avoir installé les éléments suivants :
* Visual Studio Code

#### 2. Installation de l'extension 
Voici les étapes d'installation de l'extension ESP-IDF pour VS Code. 

1. Ouvrez VS Code. 
2. Allez dans l'onglet Extensions (Ctrl + Shift + X). L'onglet est situé dans la barre latérale à gauche de l'écran. 
3. Cherchez ESP-IDF dans la barre de recherche. Installez l'extension éditée par Espressif Systems.

    <img src="doc/esp-2-3.png" alt="drawing" width="500"/>

4. Une fois l'extension installée, une icône (logo Espressive) apparaîtra dans la barre latérale gauche.

    ![alt text](doc/esp-2-4.png)

5. Installez les prérequis et les outils de ESP-IDF en cliquant sur `Open ESP-IDF Installation Manager`.

    ![alt text](doc/esp-2-5.png)

    ![alt text](doc/esp-2-6.png)

#### 3. Utilisation de l'extension 
Cette extension fournit plusieurs outils Espressif.

1. Ouvrez le répertoire de travail dans VS Code.
2. Si vous recevez la notification suivante de l'extension ESP-IDF, cliquez sur "Activate Anyway". Cela permettra d'avoir accès aux outils de l'extension.

    <img src="doc/esp-3-2-1.png" alt="drawing" width="500"/>
    <img src="doc/esp-3-2-2.png" alt="drawing" width="500"/>

    ![alt text](doc/esp-3-2-3.png)


##### Configuration et Compilation
| # | Action | Icône/Commande | Description |
|---|---|---|---|
|1| Sélectionner le port | ESP-IDF: Select Port to Use | Choisir le port COM/Série sur lequel l'ESP32 est branché |
|2| Sélectionner la cible | ESP-IDF: Set Espressif Device Target | Choisir le bon esp (ex. ESP32c6) |
|3| Configurer | ESP-IDF: SDK Configuration Editor (menuconfig) | Ouvre le menu `SDK-Configuration` (menuconfig) pour régler les paramètres du projet |
|4| Build | ESP-IDF: Build Project | Compile le projet |
|5| Flash | ESP-IDF: Flash Device | Flash le code sur le microcontrôleur |
|6| Monitor | ESP-IDF: Monitor Device | Ouvre le terminal pour lire les logs `printf` |
|7| Debug | ESP-IDF: Lauch Debug | Ouvre la session de debug |
|8| Clean | ESP-IDF: Full Clean | Supprime le répertoire de compilation (build) |

![alt text](doc/esp-3-5.png)

#### 4. Documentation 
[ESP-IDF Extension for VSCode](https://docs.espressif.com/projects/vscode-esp-idf-extension/en/latest/)

___

### SquareLine Studio
Guide d'intégration ESP32 / LVGL 

#### 1. Introduction à SquareLine Studio 
SquareLine Studio est un outil de conception visuelle officiel pour LVGL (Light and Versatile Graphics Library). Il permet de créer des interfaces graphiques (GUI) par drag and drop et de générer automatiquement le code C/C++ correspondant. 

#### 2. Configuration du Projet 
Lors du lancement d'un nouveau projet, le choix du **Project Settings** est important pour la compatibilité avec le code. 

> Le projet SquareLine Studio existe déjà : projet_squareline > AtmosRef.spj

##### Paramètres recommandés pour ESP32
|||
|---|---|
|**Target Group**|Desktop ou Arduino (Si vous utilisez ESP-IDF, choisissez Eclipse avec SDL ou un template générique)|
|**Resolution**|Doit correspondre exactement aux caractéristique de l'écran (ex : 320x480)|
|**Color Depth**|Généralement 16-bit (RGB565) pour les écrans LCD standards|
|**LVGL Version**|Doit correspondre à celle de votre projet (v8.3.x)|

#### 3. Gestion des Événements (Events) 
Faire le lien entre le visuel et le code ESP-IDF. 

##### Composantes d'un événement 
* Trigger : L'action utilisateur (ex : Clicked, Value Changed) 
* Action : Ce que fait SquareLine (ex : Change Screen) 
* Call Function : Pour exécuter le code C

##### Exemple d'implémentation 
Si vous créez une fonction color_picker_event_cb dans votre main.c, renseignez ce nom dans le champ "Function Name" de SquareLine. Le logiciel créera un prototype dans ui_events.c que vous devrez implémenter. 

#### 4. Exportation du Code 
Une fois votre design terminé : 

1. Allez dans Export -> Export UI Files 
2. Choisissez un répertoire. Dans notre cas : main/ui 

##### Fichiers générés 
|||
|---|---|
|**ui.c / ui.h**|Le point d'entrée (ui_init())|
|**ui_helpers.c**|Fonctions utilitaires pour les animations et propriétés|
|**ui_events.c**|Là où vous devez écrire le code de vos fonctions personnalisées|
|**screens/ui_Screen1.c**|Définition visuelle de chaque écran|

#### 5. Intégration dans un projet ESP-IDF 

##### Structure du projet 
```
projet/ 
├── main/ 
|   ├── ui/                 <-- Fichiers exportés de SquareLine 
│   │   ├── CMakeLists.txt 
│   │   └── ... (fichiers .c/.h) 
│   ├── src/                <-- Fichiers .c
│   ├── include/            <-- Fichiers .h
│   ├── main.c 
│   └── CMakeLists.txt 
└── ... 
```

#### 6. Cycle d'utilisation (Workflow) 
Pour un travail efficace, suivez toujours cet ordre : 

1. Design dans SquareLine Studio
2. Export UI Files vers le dossier main/ui
3. Appel de l'UI dans main.c : 
```
#include "ui.h" 

// ... après l'initialisation de LVGL et de l'écran 

ui_init(); 
```

___

## Setup du projet

### 1. Cloner le projet

```bash
git clone <url-du-repo>
cd <nom-du-repo>
```

### 2. Appliquer la configuration SDK

Le fichier `sdkconfig` **n'est pas versionné** (il est dans le `.gitignore` d'ESP-IDF par défaut). Cependant, le fichier `sdkconfig.defaults` est versionné et contient toutes les configurations essentielles du projet (cible ESP32-C6, paramètres LVGL, polices Montserrat, etc.).

Pour régénérer le `sdkconfig` à partir des defaults :

```bash
idf.py set-target esp32c6
```

Cette commande crée automatiquement un nouveau `sdkconfig` en fusionnant les valeurs de `sdkconfig.defaults` avec les valeurs par défaut d'ESP-IDF. 

Pour mettre à jour `sdkconfig.defaults` après avoir modifié des paramètres via `menuconfig` :

```bash
idf.py save-defconfig
```

Cette commande régénère `sdkconfig.defaults` avec uniquement les valeurs qui diffèrent des défauts d'IDF. C'est ce fichier que vous devez commiter dans git.

### 3. Installer les dépendances (composants)

Les dépendances sont gérées par le **IDF Component Manager** via `main/idf_component.yml`. Elles sont téléchargées automatiquement au premier build :

```bash
idf.py build
```

Les composants suivants seront installés :
| Composant | Version | Usage |
|---|---|---|
| `espressif/esp_lcd_ili9341` | ^2.0.2 | Driver écran SPI |
| `lvgl/lvgl` | ^8.3.11 | Bibliothèque graphique |
| `espressif/esp_lcd_touch_gt911` | ^1.2.0 | Driver écran tactile I2C |
| `espressif/led_strip` | ^3.0.3 | NeoPixel (RMT) |
| `esp-idf-lib/dht` | ^1.2.0 | Capteur DHT11 |
| `espressif/esp-modbus` | ^2.1.2 | Modbus |

### 4. Flasher le projet

```bash
idf.py -p <PORT> flash monitor
```

Remplacez `<PORT>` par le port série de votre ESP32-C6 (ex. `COM3` sous Windows, `/dev/ttyUSB0` sous Linux).

---

## Architecture du code

### Vue d'ensemble

Le projet est structuré de la manière suivante : 

```
app_main()
    │
    ├── Initialisation matérielle
    │   ├── neopixel_init()         -> LED RGB
    │   ├── display_init()          -> Écran ILI9341 (SPI)
    │   ├── touch_init()            -> Tactile GT911 (I2C)
    │   ├── modbus_master_init()    -> 
    │   ├── light_sensor_register() -> 
    │   └── modbus_master_start()   -> 
    │
    ├── lvgl_port_init()            -> Pont LVGL <-> matériel
    │
    ├── ui_init()                   -> Interface SquareLine Studio
    │
    └── FreeRTOS Tasks
        ├── light_sensor_task()       -> Lecture lux
        └── dht11_task()            -> Lecture temp/humidité
```

### Description des modules

| Fichier | Rôle |
|---|---|
| `main.c` | Point d'entrée. Initialise tout le matériel et lance les tâches FreeRTOS. |
| `display.c/.h` | Driver pour l'écran LCD ILI9341 via SPI. Fournit les handles `panel` et `io` nécessaires à LVGL. |
| `touch.c/.h` | Driver pour le contrôleur tactile GT911 via I2C. Fournit le handle `tp` à LVGL. |
| `lvgl_port.c/.h` | Pont entre LVGL et le matériel (display + touch). Gère le timer LVGL et les mutex (`lvgl_port_lock/unlock`). |
| `light_sensor.c/.h` | Lecture du capteur de luminosité via mudbus. Renvoie une valeur en lux. |
| `neopixel.c/.h` | Contrôle de la LED NeoPixel via le périphérique RMT de l'ESP32. |
| `ui/` | Code généré par **SquareLine Studio**. Ne pas modifier manuellement (sera écrasé à la prochaine exportation). |

### Le rôle du fichier `ui/ui_events.c`

C'est **le seul fichier de UI à modifier**. SquareLine Studio génère les prototypes de fonctions, et vous devez y écrire votre logique. Exemple : un bouton dans SquareLine nommé `on_color_change` crée automatiquement une fonction placeholder dans `ui_events.h` que vous implémentez dans `ui_events.c`.

---

## Ajouter une nouvelle fonctionnalité

### 1. Ajouter un nouveau capteur / périphérique matériel

1. Créez deux fichiers `main/src/mon_capteur.c` et `main/include/mon_capteur.h` en suivant le pattern des modules existants (`light_sensor.c`).
2. Ajoutez le fichier `.c` dans `main/CMakeLists.txt` :
    ```cmake
    idf_component_register(
        SRCS
            ...
            "mon_capteur.c"   # <-- Ajouter ici
        INCLUDE_DIRS "."
    )
    ```
3. Si votre capteur est un composant externe, ajoutez-le dans `main/idf_component.yml` :
    ```yaml
    dependencies:
      auteur/mon-composant: "^1.0.0"
    ```
4. Dans `main.c`, incluez le header et appelez la fonction d'initialisation dans `app_main()`.
5. Créez une tâche FreeRTOS pour les lectures périodiques (voir `light_sensor_task` ou `dht11_task` comme modèle).

### 2. Ajouter un nouvel élément visuel

1. Ouvrez le projet dans **SquareLine Studio** (fichier `.spj` dans le repo).
2. Créez votre écran ou vos widgets en utilisant l'éditeur visuel.
3. Si vous avez besoin d'une fonction déclenchée par un événement (bouton, slider...), ajoutez un événement de type **"Call Function"** dans SquareLine et donnez-lui un nom clair.
4. Exportez le code via `Export -> Export UI Files` vers le dossier `main/ui/` en ayant l'option "Flat export" activé dans les paramètres du projet.
5. Implémentez vos fonctions dans `main/ui/ui_events.c`.
6. Pour mettre à jour les widgets depuis une tâche FreeRTOS (ex. afficher la valeur d'un capteur), utilisez impérativement le mutex LVGL :
    ```c
    lvgl_port_lock();
    lv_label_set_text(ui_MonLabel, "nouvelle valeur");
    lvgl_port_unlock();
    ```

> **Important** : Ne jamais accéder aux objets LVGL (`lv_*`) depuis une tâche FreeRTOS sans `lvgl_port_lock()` / `lvgl_port_unlock()`. LVGL n'est pas thread-safe.