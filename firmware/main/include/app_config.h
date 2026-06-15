/*
 * app_config.h — paramètres globaux du firmware SmartHome Hub.
 *
 * Sprint 0 : valeurs de référence. À partir du Sprint 3, les paramètres
 * réseau/MQTT seront exposés via Kconfig (menuconfig) et lus depuis sdkconfig.
 */
#pragma once

/* Identifiant logique du nœud (sera surchargé par Kconfig au Sprint 3). */
#define APP_NODE_ID "salon"

/* LED de heartbeat — GPIO embarquée du DevKit ESP32. */
#define APP_HEARTBEAT_GPIO 2

/* Périodes des futures tâches périodiques (ms) — voir plan.md, Sprint 1. */
#define APP_PERIOD_TEMP_MS 1000
#define APP_PERIOD_LIGHT_MS 500

/* Priorités des tâches (rate-monotonic) — voir le modèle de tâches. */
#define APP_PRIO_SENSORS 3
#define APP_PRIO_RELAY 4
#define APP_PRIO_MQTT 2
#define APP_PRIO_WATCHDOG 5
