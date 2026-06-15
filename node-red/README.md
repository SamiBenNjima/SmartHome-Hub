# Node-RED — dashboard SmartHome Hub

Le flux du tableau de bord sera développé au **Sprint 4** et exporté ici dans
`flows.json` (versionné).

## Démarrage (à partir du Sprint 4)

```bash
npm install -g node-red
node-red
# Menu ☰ → Import → node-red/flows.json
# Dashboard : http://localhost:1880/ui
```

## Contenu prévu

- Jauges température & luminosité (temps réel).
- Courbes historiques par nœud.
- Interrupteur de commande du relais (`smarthome/<node>/cmd/relay`).
- Indicateur d'état/uptime (`smarthome/<node>/status`).

> Placeholder Sprint 0 — `flows.json` sera ajouté au Sprint 4.
