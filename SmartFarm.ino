/*
 * Progetto Smart Farm con ESP8266:
 * - Legge dati da DHT11 (temperatura, umidità), igrometro (suolo), LDR07 (luce)
 * - Invia i dati a Node-RED via HTTP POST
 * - Riceve comandi da Node-RED via HTTP GET per controllare pompa, riscaldamento e ventola
 */

#include <ESP8266WiFi.h>           // Libreria per gestire la connessione WiFi
#include <ESP8266HTTPClient.h>     // Libreria per le richieste HTTP
#include <DHT.h>                   // Libreria per il sensore DHT11

// Credenziali WiFi (NON committare valori reali: inseriscile solo in locale)
const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

// URL per comunicazione con Node-RED
const char* serverDataURL = "http://192.168.1.51:1880/api/data";    // Endpoint per invio dati
const char* serverControlURL = "http://192.168.1.51:1880/api/control";   // Endpoint per ricezione comandi

// Configurazione sensore DHT11
#define DHTPIN D6                  // Pin collegato al DHT11
#define DHTTYPE DHT11              // Tipo di sensore
DHT dht(DHTPIN, DHTTYPE);          // Oggetto DHT

// Pin dei relè e dei sensori
#define RELAY_HEATER_PIN D1        // Relè per riscaldamento
#define RELAY_PUMP_PIN D2          // Relè per pompa irrigazione
#define RELAY_FAN_PIN D5           // Relè per ventola
#define HYGROMETER_PIN A0          // Pin analogico igrometro suolo
#define LDR_PIN D7                 // Pin digitale per sensore luce LDR07

// Variabili per la temporizzazione
unsigned long previousSensorMillis = 0;
unsigned long previousSendMillis = 0;
unsigned long previousControlMillis = 0;
const long sensorInterval = 10000;     // 10 secondi per lettura sensori
const long sendInterval = 30000;       // 30 secondi per invio dati
const long controlInterval = 15000;    // 15 secondi per ricezione comandi

// Variabili per dati dei sensori
float temperature = 0.0;
float humidity = 0.0;
int soilMoisture = 0;
int lightLevel = 0;
bool lastReadingValid = false;   // true se l'ultima lettura sensori è utilizzabile

// Riconnessione WiFi non bloccante durante il loop
unsigned long previousReconnectMillis = 0;
const long reconnectInterval = 5000;   // tentativo ogni 5 secondi se disconnesso

void connectToWiFi() {
  Serial.print("Connessione a WiFi: ");
  Serial.println(ssid);

  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);

  int attempts = 0;
  const int maxAttempts = 20;

  while (WiFi.status() != WL_CONNECTED && attempts < maxAttempts) {
    delay(500);
    Serial.print(".");
    attempts++;
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\nWiFi connesso!");
    Serial.print("Indirizzo IP: ");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println("\nErrore: Connessione WiFi fallita.");
  }
}


// Funzione per leggere i dati dai sensori.
// Ritorna false se la lettura del DHT11 non è valida (soilMoisture e lightLevel
// sono interi letti da analogRead/digitalRead: non possono essere NaN, quindi
// per loro non serve un controllo isnan).
bool readSensorData() {
  temperature = dht.readTemperature();         // Lettura temperatura
  humidity = dht.readHumidity();               // Lettura umidità
  soilMoisture = analogRead(HYGROMETER_PIN);   // Lettura igrometro
  lightLevel = digitalRead(LDR_PIN);           // Lettura luce (0 = buio, 1 = luce)

  if (isnan(temperature) || isnan(humidity)) {
    Serial.println("Errore nella lettura del DHT11!");
    return false;
  }

  // Stampa su seriale dei valori letti
  Serial.print("Temperatura: "); Serial.println(temperature);
  Serial.print("Umidità aria: "); Serial.println(humidity);
  Serial.print("Umidità suolo: "); Serial.println(soilMoisture);
  Serial.print("Livello luce (digitale): "); Serial.println(lightLevel);
  return true;
}

// Funzione per inviare i dati a Node-RED tramite HTTP POST
void sendToNodeRed() {
  if (!lastReadingValid) {
    Serial.println("Invio dati saltato: ultima lettura sensori non valida.");
    return;
  }
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("Invio dati saltato: WiFi non connesso.");
    return;
  }

  WiFiClient client;
  HTTPClient http;
  http.begin(client, serverDataURL);                 // Prepara richiesta
  http.addHeader("Content-Type", "application/json");

  // Crea JSON con i dati
  String payload = "{\"temperature\":" + String(temperature, 2) +
                   ",\"humidity\":" + String(humidity, 2) +
                   ",\"soil_moisture\":" + String(soilMoisture) +
                   ",\"light_level\":" + String(lightLevel) + "}";

  int httpCode = http.POST(payload);  // Invia richiesta
  if (httpCode > 0) {
    Serial.print("POST risposta: ");
    Serial.println(httpCode);
  } else {
    Serial.print("POST fallito: ");
    Serial.println(http.errorToString(httpCode));
  }
  http.end();
}

// Estrae il valore intero associato a "key:" da una risposta del tipo
// "pump:0 heat:1 fan:0". Ritorna -1 se la chiave non è presente.
int extractState(const String &response, const String &key) {
  String needle = key + ":";
  int idx = response.indexOf(needle);
  if (idx < 0) return -1;

  int start = idx + needle.length();
  int end = response.indexOf(' ', start);
  String value = (end < 0) ? response.substring(start) : response.substring(start, end);
  return value.toInt();
}

// Applica lo stato a un relè, stampando un messaggio leggibile.
void applyRelayState(int pin, int state, const char* label) {
  if (state < 0) {
    Serial.print(label);
    Serial.println(": campo assente nella risposta, stato invariato.");
    return;
  }
  digitalWrite(pin, state == 1 ? LOW : HIGH);   // relè attivo basso
  Serial.print(label);
  Serial.println(state == 1 ? " ACCESO" : " SPENTO");
}

// Funzione per ricevere comandi da Node-RED tramite HTTP GET
void receiveControlFromNodeRed() {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("Richiesta comandi saltata: WiFi non connesso.");
    return;
  }

  WiFiClient client;
  HTTPClient http;
  http.begin(client, serverControlURL);   // Prepara richiesta GET
  int httpCode = http.GET();

  if (httpCode == 200) {
    String response = http.getString();   // Ottiene risposta
    Serial.print("Comando ricevuto: ");
    Serial.println(response);

    applyRelayState(RELAY_PUMP_PIN, extractState(response, "pump"), "Pompa");
    applyRelayState(RELAY_HEATER_PIN, extractState(response, "heat"), "Riscaldamento");
    applyRelayState(RELAY_FAN_PIN, extractState(response, "fan"), "Ventola");
  } else {
    Serial.print("Richiesta comandi fallita, codice HTTP: ");
    Serial.println(httpCode);
  }
  http.end();
}

// Setup iniziale del sistema
void setup() {
  Serial.begin(115200);                       // Inizializza comunicazione seriale

  // Configura i pin dei relè come output
  pinMode(RELAY_HEATER_PIN, OUTPUT);
  pinMode(RELAY_PUMP_PIN, OUTPUT);
  pinMode(RELAY_FAN_PIN, OUTPUT);

  // Configura il pin dell’LDR come input digitale
  pinMode(LDR_PIN, INPUT);

  // Imposta gli attuatori su OFF (relè normalmente chiuso)
  digitalWrite(RELAY_HEATER_PIN, HIGH);
  digitalWrite(RELAY_PUMP_PIN, HIGH);
  digitalWrite(RELAY_FAN_PIN, HIGH);

  connectToWiFi();      // Connessione iniziale al WiFi
  dht.begin();          // Avvia sensore DHT11
}

// Riconnette il WiFi senza bloccare il loop principale (a differenza di
// connectToWiFi(), usata solo in setup(), che è bloccante di proposito).
void maintainWiFi(unsigned long currentMillis) {
  if (WiFi.status() == WL_CONNECTED) return;
  if (currentMillis - previousReconnectMillis < reconnectInterval) return;

  previousReconnectMillis = currentMillis;
  Serial.println("WiFi disconnesso, tentativo di riconnessione...");
  WiFi.reconnect();
}

// Loop principale
void loop() {
  unsigned long currentMillis = millis();

  maintainWiFi(currentMillis);

  // Lettura dati sensori ogni 10 secondi
  if (currentMillis - previousSensorMillis >= sensorInterval) {
    previousSensorMillis = currentMillis;
    lastReadingValid = readSensorData();
  }

  // Invio dati a Node-RED ogni 30 secondi
  if (currentMillis - previousSendMillis >= sendInterval) {
    previousSendMillis = currentMillis;
    sendToNodeRed();
  }

  // Ricezione comandi ogni 15 secondi
  if (currentMillis - previousControlMillis >= controlInterval) {
    previousControlMillis = currentMillis;
    receiveControlFromNodeRed();
  }
}
