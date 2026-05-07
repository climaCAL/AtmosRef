# AtmosRef

Station météo de référence.

---

## Table des matières

- [Architecture du code](#architecture-du-code)
- [Setup du projet](#setup-du-projet)
- [Environnement de développement](#environnement-de-développement)
- [Interface graphique (SquareLine Studio)](#interface-graphique-squareline-studio)
- [Ajouter une fonctionnalité](#ajouter-une-fonctionnalité)

---

## Architecture du code

### Structure des fichiers

```
projet/
├── main/
│   ├── ui/                 <- Fichiers générés par SquareLine Studio
│   │   ├── CMakeLists.txt
│   │   └── *.c / *.h
│   ├── src/                <- Sources des modules
│   ├── include/            <- Headers des modules
│   ├── main.c
│   └── CMakeLists.txt
├── sdkconfig.defaults
├── partitions.csv
└── CMakeLists.txt
```

### Modules

| Fichier | Rôle |
|---|---|
| `main.c` | Point d'entrée. Initialise le matériel et lance la tâche de polling. |
| `display.c/.h` | Driver écran ILI9341 via SPI. Fournit les handles `panel` et `io` à LVGL. |
| `touch.c/.h` | Driver tactile GT911 via I2C. Fournit le handle `tp` à LVGL. Expose également le bus I2C partagé (`touch_i2c_bus`). |
| `lvgl_port.c/.h` | Pont entre LVGL et le matériel. Gère le timer, la tâche LVGL, et le mutex (`lvgl_port_lock` / `lvgl_port_unlock`). |
| `modbus_master.c/.h` | Master Modbus RTU générique (UART + RS-485). Gère les descripteurs de paramètres et le handle du stack. |
| `mb_sensors.c/.h` | Descripteurs des capteurs Modbus et tâche de polling. Lit température, humidité, vent et luminosité, puis met à jour le UI. |
| `sky_cover.c/.h` | Affichage du symbole de couverture du ciel sur un `lv_canvas`. Convertit une valeur en lux en catégorie de couverture nuageuse. |
| `wind_barb.c/.h` | Dessin des barbules de vent (standard météo) sur `ui_Graph` en fonction de la vitesse (nœuds) et de la direction. |
| `neopixel.c/.h` | Contrôle de la LED NeoPixel via le périphérique RMT de l'ESP32. |
| `dht11.c/.h` | Tâche de lecture du capteur DHT11 |
| `ui/` | Code généré par **SquareLine Studio**. Ne pas modifier manuellement (sera écrasé à la prochaine exportation). |

### Capteurs Modbus

| CID | Capteur | Grandeur | Adresse esclave |
|---|---|---|---|
| `CID_SEN0438_TEMP` | SEN0438 | Température (/10 -> °C) | 1 |
| `CID_SEN0438_HUMIDITY` | SEN0438 | Humidité (/10 -> %RH) | 1 |
| `CID_SEN0482_ANGLE` | SEN0482 | Angle du vent (/10 -> °) | 2 |
| `CID_SEN0482_DIR16` | SEN0482 | Direction 16 points (0–15) | 2 |
| `CID_SEN0483_SPEED` | SEN0483 | Vitesse du vent (/10 -> m/s) | 3 |
| `CID_SEN0644_LUX_HI` | SEN0644 | Luminosité — high | 4 |
| `CID_SEN0644_LUX_LO` | SEN0644 | Luminosité — low (/1000 -> lux) | 4 |

### Thread safety LVGL

LVGL n'est pas thread-safe. Tout accès à un objet `lv_*` depuis une tâche FreeRTOS externe doit être protégé :

```c
lvgl_port_lock();
lv_label_set_text(ui_TemperatureVal, "22.5 °C");
lvgl_port_unlock();
```

---

## Setup du projet

### 1. Cloner le dépôt

```bash
git clone <url-du-repo>
cd <nom-du-repo>
```

### 2. Générer le sdkconfig

Le fichier `sdkconfig` n'est pas versionné. Le fichier `sdkconfig.defaults` contient toutes les configurations essentielles du projet (cible ESP32-C6, paramètres LVGL, polices Montserrat, etc.).

```bash
idf.py set-target esp32c6
```

Cette commande génère un `sdkconfig` en fusionnant `sdkconfig.defaults` avec les valeurs par défaut d'ESP-IDF.

> Pour mettre à jour `sdkconfig.defaults` après des modifications via `menuconfig`, utilisez `idf.py save-defconfig`. C'est ce fichier qui doit être commité dans Git.

### 3. Builder (installe les dépendances automatiquement)

Les dépendances sont gérées par l'IDF Component Manager via `main/idf_component.yml` et téléchargées au premier build :

```bash
idf.py build
```

| Composant | Version | Usage |
|---|---|---|
| `espressif/esp_lcd_ili9341` | ^2.0.2 | Driver écran SPI |
| `lvgl/lvgl` | ^8.3.11 | Bibliothèque graphique |
| `espressif/esp_lcd_touch_gt911` | ^1.2.0 | Driver tactile I2C |
| `espressif/led_strip` | ^3.0.3 | NeoPixel (RMT) |
| `esp-idf-lib/dht` | ^1.2.0 | Capteur DHT11 |
| `espressif/esp-modbus` | ^2.1.2 | Modbus RTU |

### 4. Flasher

```bash
idf.py -p <PORT> flash monitor
```

Remplacez `<PORT>` par le port série de votre ESP32-C6 (ex. `COM3` sous Windows, `/dev/ttyUSB0` sous Linux).

---

## Environnement de développement

### Prérequis

- [Visual Studio Code](https://code.visualstudio.com/)
- Extension **ESP-IDF** (éditeur : Espressif Systems) — installée via `Ctrl+Shift+X`

### Installation de l'extension ESP-IDF

1. Ouvrez VS Code et allez dans les Extensions (`Ctrl+Shift+X`).
2. Recherchez **ESP-IDF** et installez l'extension Espressif Systems.
3. Cliquez sur `Open ESP-IDF Installation Manager` pour installer les outils et le framework.

### Commandes principales

| # | Action | Commande ESP-IDF |
|---|---|---|
| 1 | Sélectionner le port | `ESP-IDF: Select Port to Use` |
| 2 | Sélectionner la cible | `ESP-IDF: Set Espressif Device Target` |
| 3 | Configurer (menuconfig) | `ESP-IDF: SDK Configuration Editor` |
| 4 | Compiler | `ESP-IDF: Build Project` |
| 5 | Flasher | `ESP-IDF: Flash Device` |
| 6 | Moniteur série | `ESP-IDF: Monitor Device` |
| 7 | Debug | `ESP-IDF: Launch Debug` |
| 8 | Nettoyer le build | `ESP-IDF: Full Clean` |

**Documentation :** [ESP-IDF Extension for VSCode](https://docs.espressif.com/projects/vscode-esp-idf-extension/en/latest/)

---

## Interface graphique (SquareLine Studio)

[SquareLine Studio](https://squareline.io/) est l'outil de conception visuelle officiel pour LVGL. Il génère automatiquement le code C correspondant au design.

> Le projet SquareLine Studio existe déjà : `projet_squareline/AtmosRef.spj`

### Paramètres du projet

| Paramètre | Valeur |
|---|---|
| Résolution | 320 × 480 |
| Color depth | 16-bit (RGB565) |
| LVGL version | 8.3.x |

### Workflow

1. Modifiez le design dans SquareLine Studio.
2. Exportez via `Export -> Export UI Files` vers `main/ui/`.
3. N'éditez **pas** les fichiers `ui/` manuellement — ils seront écrasés à la prochaine exportation.

### Événements

Pour lier un widget à du code C :

1. Ajoutez un événement **Call Function** sur le widget dans SquareLine.
2. Donnez-lui un nom (ex. `on_button_pressed`).
3. SquareLine génère un prototype dans `ui_events.h` — implémentez-le dans le `.c` correspondant à l'écran.

---

## Ajouter une fonctionnalité

### Nouveau module matériel

1. Créez `main/src/mon_module.c` et `main/include/mon_module.h` en suivant le pattern des modules existants (ex. `neopixel.c`).
2. Ajoutez le `.c` dans `main/CMakeLists.txt` :
    ```cmake
    idf_component_register(
        SRCS
            ...
            "src/mon_module.c"
        INCLUDE_DIRS "include" "ui"
    )
    ```
3. Si votre module utilise un composant externe, ajoutez-le dans `main/idf_component.yml` :
    ```yaml
    dependencies:
      auteur/mon-composant: "^1.0.0"
    ```
4. Incluez le header et appelez l'init dans `app_main()`.

### Nouveau capteur Modbus

1. Ajoutez les CIDs au enum `sensor_cid_t` dans `mb_sensors.h`.
2. Ajoutez les descripteurs `mb_parameter_descriptor_t` dans le tableau `sensor_dict` de `mb_sensors.c`.
3. Lisez le registre dans `modbus_polling_task()` avec `read_register()` et mettez à jour le UI sous `lvgl_port_lock()`.

### Nouvel élément visuel

1. Ouvrez le projet dans SquareLine Studio et créez vos widgets.
2. Exportez vers `main/ui/`.
3. Pour mettre à jour un widget depuis une tâche FreeRTOS, utilisez le mutex LVGL (voir [Thread safety LVGL](#thread-safety-lvgl)).