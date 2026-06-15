# 🏠 SmartHome Hub — IoT / OS embarqué temps réel

> Système domotique **multi-nœuds** bâti sur **FreeRTOS (ESP32)**, avec passerelle **MQTT** et tableau de bord **Node-RED**. Le projet illustre concrètement les concepts d'un système d'exploitation temps réel : ordonnancement de tâches concurrentes, communication inter-tâches par file de messages, sémaphores/mutex et chien de garde (WDT).

**Lien pédagogique :** Systèmes d'exploitation embarqués temps réel — *S2-GL*.

![FreeRTOS](https://img.shields.io/badge/RTOS-FreeRTOS-green)
![ESP-IDF](https://img.shields.io/badge/SDK-ESP--IDF-red)
![Language](https://img.shields.io/badge/lang-C-blue)
![MQTT](https://img.shields.io/badge/proto-MQTT-purple)
![Node-RED](https://img.shields.io/badge/dashboard-Node--RED-8f0000)
![CI](https://img.shields.io/badge/CI%2FCD-GitHub_Actions-2088FF)

---

## 📑 Table des matières

1. [Objectifs](#-objectifs)
2. [Architecture du système](#-architecture-du-système)
3. [Modèle de tâches FreeRTOS](#-modèle-de-tâches-freertos)
4. [Pile technologique](#-pile-technologique)
5. [Structure du dépôt](#-structure-du-dépôt)
6. [Matériel requis](#-matériel-requis)
7. [Installation & build](#-installation--build)
8. [Configuration MQTT](#-configuration-mqtt)
9. [Tableau de bord Node-RED](#-tableau-de-bord-node-red)
10. [Intégration continue (CI/CD)](#-intégration-continue-cicd)
11. [Concepts RTOS démontrés](#-concepts-rtos-démontrés)
12. [Feuille de route](#-feuille-de-route)
13. [Licence](#-licence)

---

## 🎯 Objectifs

- Concevoir un **firmware temps réel** multi-tâches sur ESP32 sous FreeRTOS.
- Acquérir des grandeurs physiques (**température**, **luminosité**) et piloter des actionneurs (**relais**).
- Faire communiquer les tâches via **files de messages** (`xQueue`) et **sémaphores/mutex**, sans variables globales partagées non protégées.
- Garantir la robustesse avec un **Watchdog Timer (WDT)** matériel + logiciel.
- Publier/souscrire des données via **MQTT** vers une passerelle, puis les visualiser en temps réel dans **Node-RED**.
- Mettre en place une **chaîne CI/CD** (GitHub Actions) qui compile le firmware et exécute un *flash simulé* sous **QEMU**.

---

## 🏗 Architecture du système

```
   ┌──────────────────────────────────────────────────────────┐
   │                     NŒUDS ESP32 (FreeRTOS)                │
   │                                                            │
   │   [Capteur Temp]──┐                                        │
   │   [Capteur Lum.]──┼──► Tâches d'acquisition ──┐            │
   │   [Relais]    ◄───┘                           ▼            │
   │                                        ┌─────────────┐     │
   │                                        │  xQueue /   │     │
   │                                        │  Mutex      │     │
   │                                        └──────┬──────┘     │
   │                                               ▼            │
   │                                     Tâche MQTT (publish)   │
   └────────────────────────────────────────┬───────────────────┘
                                             │  Wi-Fi / TCP
                                             ▼
                                   ┌───────────────────┐
                                   │   Broker MQTT     │   (Mosquitto)
                                   │  smarthome/#      │
                                   └─────────┬─────────┘
                                             │
                                             ▼
                                   ┌───────────────────┐
                                   │     Node-RED      │   Dashboard
                                   │  jauges / courbes │   + commandes
                                   └───────────────────┘
```

**Flux de données**

- **Montant (télémétrie)** : Capteurs → Queue → Tâche MQTT → `smarthome/<node_id>/sensor/...` → Node-RED.
- **Descendant (commandes)** : Node-RED → `smarthome/<node_id>/cmd/relay` → Tâche MQTT → Queue → Tâche actionneur.

---

## ⚙ Modèle de tâches FreeRTOS

| Tâche             | Priorité | Période / Déclencheur | Rôle                                                        | Mécanisme IPC                |
|-------------------|:--------:|-----------------------|-------------------------------------------------------------|------------------------------|
| `task_temp`       | 3        | 1 s (vTaskDelayUntil) | Lecture capteur de température, dépôt dans la queue          | `xQueueSend`                 |
| `task_light`      | 3        | 500 ms                | Lecture luminosité (ADC/LDR)                                | `xQueueSend`                 |
| `task_relay`      | 4        | Événementiel          | Pilote le relais selon les commandes reçues                 | `xQueueReceive` + Mutex GPIO |
| `task_mqtt`       | 2        | Événementiel          | Publie la télémétrie / souscrit aux commandes                | `xQueueReceive` / callback   |
| `task_watchdog`   | 5        | 2 s                   | Surveille la vivacité des tâches, *kick* le WDT             | Compteurs + `esp_task_wdt`   |

> Les priorités suivent le principe **rate-monotonic** (plus la tâche est critique/fréquente, plus la priorité est élevée). L'accès aux GPIO et au bus partagé est protégé par **mutex** pour éviter les conditions de course.

---

## 🧰 Pile technologique

| Couche            | Technologie                          |
|-------------------|--------------------------------------|
| RTOS              | FreeRTOS (intégré à ESP-IDF)         |
| SDK / Toolchain   | ESP-IDF (CMake + xtensa-esp32-gcc)   |
| Langage           | C (C11)                              |
| Communication     | MQTT (client `esp-mqtt`)             |
| Broker            | Eclipse Mosquitto                    |
| Dashboard         | Node-RED + `node-red-dashboard`      |
| Simulation        | QEMU (`qemu-system-xtensa`)          |
| CI/CD             | GitHub Actions                       |

---

## 📂 Structure du dépôt

```
SmartHome/
├── firmware/                 # Projet ESP-IDF
│   ├── CMakeLists.txt
│   ├── sdkconfig.defaults
│   ├── main/
│   │   ├── main.c            # Création des tâches & init
│   │   ├── task_sensors.c    # task_temp / task_light
│   │   ├── task_relay.c      # actionneur
│   │   ├── task_mqtt.c       # client MQTT
│   │   ├── watchdog.c        # WDT
│   │   └── include/
│   └── components/           # Drivers capteurs réutilisables
├── node-red/
│   └── flows.json            # Flux dashboard exportable
├── broker/
│   └── mosquitto.conf
├── docs/
│   ├── architecture.png
│   └── task-model.md
├── .github/
│   └── workflows/
│       └── ci.yml            # build + flash simulé QEMU
├── plan.md                   # Sprints / feuille de route
└── README.md
```

---

## 🔌 Matériel requis

- 1 à N cartes **ESP32** (DevKit v1 ou équivalent).
- Capteur de température : **DHT22** ou **DS18B20**.
- Capteur de luminosité : **LDR** (sur entrée ADC) ou **BH1750** (I²C).
- Module **relais** 5 V (charge à piloter : lampe, ventilateur…).
- Câblage, breadboard, alimentation 5 V.

> 💡 Tout le pipeline (build + tests + simulation QEMU) fonctionne **sans matériel** — le matériel n'est requis que pour le déploiement réel.

---

## 🚀 Installation & build

### Prérequis

- [ESP-IDF v5.x](https://docs.espressif.com/projects/esp-idf/en/latest/esp32/get-started/) installé et `idf.py` dans le `PATH`.
- Python 3.10+, CMake, Ninja.

### Compilation

```bash
cd firmware
idf.py set-target esp32
idf.py menuconfig        # Configurer Wi-Fi & broker MQTT (voir ci-dessous)
idf.py build
```

### Flash sur matériel réel

```bash
idf.py -p COM3 flash monitor   # Windows : adapter le port (COMx)
```

### Simulation QEMU (sans matériel)

```bash
idf.py qemu                     # lance le firmware dans qemu-system-xtensa
# ou via le wrapper CI :
./scripts/run-qemu.sh
```

---

## 📡 Configuration MQTT

Dans `menuconfig` → **SmartHome Configuration** :

| Paramètre              | Exemple                       |
|------------------------|-------------------------------|
| `WIFI_SSID`            | `MonReseau`                   |
| `WIFI_PASSWORD`        | `••••••••`                    |
| `MQTT_BROKER_URI`      | `mqtt://192.168.1.10:1883`    |
| `NODE_ID`              | `salon`                       |

**Topics**

| Topic                                | Sens      | Charge utile (JSON)              |
|--------------------------------------|-----------|----------------------------------|
| `smarthome/<node>/sensor/temp`       | publish   | `{"value":22.4,"unit":"C"}`      |
| `smarthome/<node>/sensor/light`      | publish   | `{"value":740,"unit":"lux"}`     |
| `smarthome/<node>/cmd/relay`         | subscribe | `{"state":"on"}`                 |
| `smarthome/<node>/status`            | publish   | `{"alive":true,"uptime":1234}`   |

Démarrer un broker local Mosquitto :

```bash
mosquitto -c broker/mosquitto.conf -v
```

---

## 📊 Tableau de bord Node-RED

```bash
npm install -g node-red
node-red
# Importer node-red/flows.json via le menu ☰ → Import
```

Le dashboard (`http://localhost:1880/ui`) expose :

- Jauges température & luminosité temps réel.
- Courbes historiques (graphes).
- Interrupteur de commande du relais.
- Indicateur d'état (alive/uptime) de chaque nœud.

---

## 🤖 Intégration continue (CI/CD)

Le workflow `.github/workflows/ci.yml` s'exécute à chaque *push* et *pull request* :

1. **Lint / format** — vérification du style C (`clang-format`).
2. **Build** — compilation du firmware avec l'image Docker officielle `espressif/idf`.
3. **Flash simulé QEMU** — démarrage du binaire dans `qemu-system-xtensa`, vérification des logs de boot (les tâches démarrent, MQTT s'initialise) via un script d'assertion.
4. **Artefacts** — le `.bin` compilé est publié comme artefact de build.

| Étape          | Statut attendu                     |
|----------------|------------------------------------|
| ✅ Build        | Firmware compile sans erreur       |
| ✅ QEMU boot    | Toutes les tâches créées + WDT armé|
| ✅ Smoke test   | Publication MQTT simulée détectée  |

---

## 🎓 Concepts RTOS démontrés

- **Ordonnancement préemptif** par priorités (rate-monotonic).
- **Tâches périodiques** déterministes avec `vTaskDelayUntil`.
- **Communication inter-tâches** par files de messages (`xQueueSend` / `xQueueReceive`).
- **Synchronisation** : mutex (protection GPIO/bus) et sémaphores binaires (signalisation événementielle).
- **Watchdog Timer** (`esp_task_wdt`) pour la détection de blocage et le redémarrage sûr.
- **Gestion mémoire** : piles dimensionnées par tâche, surveillance du *high water mark*.
- **Concurrence sans conditions de course** : aucune ressource partagée non protégée.

---

## 🗺 Feuille de route

Voir [`plan.md`](plan.md) pour le découpage détaillé en sprints.

---

## 📄 Licence

Projet académique — distribué sous licence **MIT**. Voir le fichier `LICENSE`.
