# 🌱 Smart Farm IoT

Questo progetto rappresenta una serra intelligente  basata su IoT, sviluppata per monitorare e controllare parametri ambientali fondamentali come temperatura, umidità dell’aria e del suolo, con funzioni di automazione per irrigazione, ventilazione e riscaldamento.

## 🚀 Tecnologie utilizzate

* **Arduino / NodeMCU** → microcontrollore per acquisizione dati e controllo attuatori.
* **Sensori**:

  * DHT11 → misura temperatura e umidità dell’aria.
  * Igrometro → misura l’umidità del terreno.
* **Attuatori**:

  * Relè per irrigazione (pompa).
  * Relè per ventilazione.
  * Relè per riscaldamento.
* **Software**:

  * [Node-RED](https://nodered.org/) per il monitoraggio dei dati, la logica di automazione e l’interfaccia dashboard.
  * Dashboard Node-RED per visualizzazione in tempo reale (gauge, grafici, switch manuali), disponibile sia nella versione classica (`node-red-dashboard`) che nella nuova Dashboard 2.0 (`@flowfuse/node-red-dashboard`).
  * Comunicazione via HTTP (metodo GET/POST) tra NodeMCU e Node-RED.

## 📂 Struttura del progetto

* `SerraDefinitiva.ino` → codice Arduino/NodeMCU per la gestione dei sensori e l’invio dati via HTTP.
* `flowFinale.json` → flow Node-RED con dashboard e logiche di automazione.

## ⚙️ Funzionalità principali

* **Monitoraggio** in tempo reale di:

  * Temperatura dell’ambiente
  * Umidità dell’aria
  * Umidità del suolo
* **Automazione**:

  * Attivazione irrigazione se il terreno è troppo secco.
  * Attivazione riscaldamento se la temperatura scende sotto una soglia.
  * Attivazione ventilazione se la temperatura è alta o l’umidità troppo bassa/alta.
* **Controllo manuale** tramite dashboard con pulsanti ON/OFF per pompa, ventola e riscaldamento.
* **Grafici storici** dei valori di sensori (temperatura, umidità aria, umidità suolo).
* **Notifiche** di stato (schedina online/offline).

## 🖥️ Come usare

1. Caricare `SerraDefinitiva.ino` su NodeMCU.
2. Importare `flowFinale.json` in Node-RED.
3. Avviare Node-RED e accedere alla dashboard classica all’indirizzo:

   ```
   http://localhost:1880/ui
   ```

   oppure alla nuova Dashboard 2.0 all’indirizzo:

   ```
   http://localhost:1880/dashboard
   ```
4. Collegare i sensori/attuatori al NodeMCU secondo lo schema indicato nel codice.

## 📸 Anteprima Dashboard

* Gauge e grafici per temperatura, umidità aria e terreno.
* Switch manuali per irrigazione, ventola e riscaldamento.
* Stato in tempo reale della scheda e notifiche automatiche.

---

Vuoi che ti aggiunga anche uno **schema hardware dei collegamenti** (in formato testo/ASCII o con un diagramma) da includere nel README, così lo rendi più completo?
