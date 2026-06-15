# 🗺 Plan de projet — SmartHome Hub

Découpage en **6 sprints** d'environ **1 semaine** chacun (~6 semaines au total).
Chaque sprint a un **objectif**, des **tâches**, des **livrables** et une **definition of done (DoD)**.

| Sprint | Thème                                   | Durée   | Jalon                                   |
|:------:|------------------------------------------|---------|------------------------------------------|
| 0      | Mise en place & outillage               | ~3 j    | Squelette qui compile + CI verte         |
| 1      | Noyau FreeRTOS & capteurs               | 1 sem.  | Tâches périodiques + queue fonctionnelles|
| 2      | Actionneur, mutex & Watchdog            | 1 sem.  | Relais piloté + WDT armé                  |
| 3      | Connectivité MQTT                       | 1 sem.  | Télémétrie publiée sur le broker         |
| 4      | Dashboard Node-RED & commandes          | 1 sem.  | Boucle complète bidirectionnelle         |
| 5      | CI/CD QEMU & durcissement               | 1 sem.  | Pipeline build+flash simulé + docs       |

---

## Convention de suivi

- 🔴 *To Do* · 🟡 *In Progress* · 🟢 *Done*
- Branches : `feat/<sprint>-<sujet>` → PR vers `main` (CI obligatoire).
- Issues GitHub étiquetées par sprint (`sprint-1`, …) et par type (`feat`, `bug`, `docs`).

---

## 🧱 Sprint 0 — Mise en place & outillage *(~3 jours)*

**Objectif :** disposer d'un dépôt propre, d'un projet ESP-IDF qui compile et d'une CI minimale.

**Tâches**
- [ ] Initialiser le dépôt Git, ajouter `.gitignore` (ESP-IDF, build/).
- [ ] Créer le squelette ESP-IDF (`idf.py create-project firmware`).
- [ ] Définir l'arborescence (`firmware/`, `node-red/`, `broker/`, `docs/`, `.github/`).
- [ ] Rédiger `README.md` (fait) + `LICENSE` (MIT).
- [ ] CI « hello world » : workflow GitHub Actions qui compile un `main.c` vide.
- [ ] Configurer `clang-format` et un pre-commit optionnel.

**Livrables :** dépôt structuré, badge CI vert, firmware « blink » de référence.

**DoD :** `idf.py build` réussit en local **et** dans GitHub Actions.

---

## ⚡ Sprint 1 — Noyau FreeRTOS & acquisition capteurs *(1 semaine)*

**Objectif :** mettre en place le modèle de tâches concurrentes et la file de messages.

**Tâches**
- [ ] Créer `task_temp` (DHT22/DS18B20) périodique via `vTaskDelayUntil` (1 s).
- [ ] Créer `task_light` (LDR/ADC ou BH1750) périodique (500 ms).
- [ ] Définir la structure de message `sensor_msg_t` et la **queue** partagée.
- [ ] Implémenter `xQueueSend` côté producteurs, `xQueueReceive` côté consommateur de test (log).
- [ ] Dimensionner les piles ; mesurer le `uxTaskGetStackHighWaterMark`.
- [ ] Driver capteur isolé dans `components/` (réutilisable + testable).

**Livrables :** firmware loguant température & luminosité via la queue.

**DoD :** deux tâches périodiques tournent sans débordement de pile ; les mesures transitent uniquement par la queue (aucune globale partagée).

---

## 🔧 Sprint 2 — Actionneur, synchronisation & Watchdog *(1 semaine)*

**Objectif :** piloter un relais de façon thread-safe et garantir la robustesse.

**Tâches**
- [ ] Créer `task_relay` événementielle (consomme une queue de commandes).
- [ ] Protéger l'accès GPIO/bus par **mutex** (`xSemaphoreCreateMutex`).
- [ ] Logique d'automatisation locale (ex. relais ON si luminosité < seuil).
- [ ] Intégrer `esp_task_wdt` : enregistrer les tâches critiques, *kick* périodique.
- [ ] `task_watchdog` surveillant les compteurs de vivacité ; provoquer un reset contrôlé en cas de blocage.
- [ ] Test : simuler le blocage d'une tâche → vérifier le déclenchement du WDT.

**Livrables :** relais commandé localement + WDT opérationnel.

**DoD :** aucune condition de course détectée ; le WDT redémarre proprement le système lors d'un blocage simulé.

---

## 📡 Sprint 3 — Connectivité MQTT *(1 semaine)*

**Objectif :** publier la télémétrie vers un broker MQTT.

**Tâches**
- [ ] Connexion Wi-Fi (event loop ESP-IDF) avec reconnexion automatique.
- [ ] Intégrer le client `esp-mqtt` dans `task_mqtt`.
- [ ] `task_mqtt` consomme la queue capteurs et publie sur `smarthome/<node>/sensor/...` (JSON).
- [ ] Publier l'état périodique sur `smarthome/<node>/status` (uptime, alive).
- [ ] Paramètres Wi-Fi/broker exposés via `menuconfig` (Kconfig).
- [ ] Tester avec Mosquitto local (`mosquitto_sub -t 'smarthome/#'`).

**Livrables :** données capteurs visibles sur le broker en temps réel.

**DoD :** un abonné MQTT reçoit température + luminosité d'au moins un nœud, avec reconnexion robuste après coupure Wi-Fi.

---

## 📊 Sprint 4 — Dashboard Node-RED & commandes descendantes *(1 semaine)*

**Objectif :** fermer la boucle bidirectionnelle utilisateur ↔ nœud.

**Tâches**
- [ ] Installer/configurer Node-RED + `node-red-dashboard`.
- [ ] Flux d'abonnement aux topics capteurs → jauges + courbes.
- [ ] Interrupteur dashboard publiant sur `smarthome/<node>/cmd/relay`.
- [ ] Côté firmware : `task_mqtt` souscrit aux commandes → dépose dans la queue de `task_relay`.
- [ ] Indicateur d'état/uptime par nœud ; support **multi-nœuds** (plusieurs `NODE_ID`).
- [ ] Exporter le flux dans `node-red/flows.json`.

**Livrables :** dashboard temps réel + commande du relais depuis l'UI.

**DoD :** depuis le navigateur, l'utilisateur visualise les mesures et commute le relais en < 1 s ; le `flows.json` est versionné et réimportable.

---

## 🤖 Sprint 5 — CI/CD QEMU & durcissement *(1 semaine)*

**Objectif :** automatiser build + flash simulé et finaliser la qualité.

**Tâches**
- [ ] Workflow `ci.yml` : lint (`clang-format`) → build (image `espressif/idf`) → artefact `.bin`.
- [ ] Étape **QEMU** : `qemu-system-xtensa` boot du firmware + script d'assertion sur les logs (tâches créées, MQTT init, WDT armé).
- [ ] Mock broker dans la CI (Mosquitto en service) pour smoke-test MQTT.
- [ ] Badge de statut CI dans le README.
- [ ] Documentation : `docs/task-model.md`, schéma `architecture.png`, guide de câblage.
- [ ] Revue finale : mesures de jitter/latence, tableau récapitulatif des priorités.

**Livrables :** pipeline CI complet (build + flash simulé QEMU) + documentation finale.

**DoD :** chaque PR déclenche build + simulation QEMU verts ; la documentation permet de reproduire le projet de zéro.

---

## 🔭 Backlog / extensions (post-projet)

- OTA (mise à jour firmware over-the-air).
- Chiffrement TLS du flux MQTT (port 8883).
- Persistance des mesures (InfluxDB + Grafana en alternative à Node-RED).
- Mode dégradé hors-ligne avec mise en cache locale.
- Tests unitaires sur hôte (Unity) pour les drivers `components/`.

---

## ⚠ Risques & atténuations

| Risque                                   | Impact | Atténuation                                       |
|------------------------------------------|:------:|---------------------------------------------------|
| Matériel indisponible                    | Moyen  | Tout le pipeline tourne sous QEMU sans HW          |
| Débordement de pile / fuite mémoire      | Élevé  | Suivi `high water mark` + WDT dès le Sprint 2      |
| Instabilité Wi-Fi/MQTT                   | Moyen  | Reconnexion auto + QoS MQTT + topic `status`       |
| QEMU xtensa capricieux en CI             | Moyen  | Image Docker figée + script d'assertion tolérant   |
| Conditions de course inter-tâches        | Élevé  | Mutex systématiques + revue de concurrence         |
