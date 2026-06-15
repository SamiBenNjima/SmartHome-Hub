# Composant applicatif principal.
# Au fil des sprints, ajouter ici les sources : task_sensors.c, task_relay.c,
# task_mqtt.c, watchdog.c …
idf_component_register(
    SRCS
        "main.c"
    INCLUDE_DIRS
        "include"
)
