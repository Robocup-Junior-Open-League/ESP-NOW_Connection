#include <esp_now.h>
#include <WiFi.h>

// ERSETZE DIES DURCH DIE MAC-ADRESSE DES ZWEITEN ESP32!
//uint8_t peerAddress[] = {0x78, 0x21, 0x84, 0x9C, 0x69, 0xB4}; // this is the MAC-Address of the corresponding opposite ESP
uint8_t peerAddress[] = {0xC0, 0x49, 0xEF, 0xCD, 0x91, 0x54}; // this is the MAC-Address of the corresponding opposite ESP

// Das Limit für ESP-NOW ist 250 Bytes pro Payload. Wir reizen das komplett aus.
typedef struct struct_message {
  uint8_t payload[250]; 
} struct_message;

struct_message myData;

// Variablen zum Zählen der Daten
volatile uint32_t bytesSent = 0;
volatile uint32_t bytesReceived = 0;
volatile uint32_t packetsSent = 0;
volatile uint32_t packetsReceived = 0;

unsigned long lastTime = 0;
esp_now_peer_info_t peerInfo;

// Callback: Wird aufgerufen, wenn ein Paket gesendet wurde
void OnDataSent(const uint8_t *mac_addr, esp_now_send_status_t status) {
  if (status == ESP_NOW_SEND_SUCCESS) {
    bytesSent += sizeof(myData);
    packetsSent++;
  }
}

// Callback: Wird aufgerufen, wenn ein Paket empfangen wurde (Core 3.x Fix)
void OnDataRecv(const esp_now_recv_info *info, const uint8_t *incomingData, int len) {
  bytesReceived += len;
  packetsReceived++;
}

void setup() {
  Serial.begin(115200);

  // WLAN im Station-Mode starten
  WiFi.mode(WIFI_STA);

  // ESP-NOW initialisieren
  if (esp_now_init() != ESP_OK) {
    Serial.println("Error initializing ESP-NOW");
    return;
  }

  // ==========================================
  // FIX: Wir nutzen wieder den Cast aus deinem Original-Code!
  // ==========================================
  esp_now_register_send_cb((esp_now_send_cb_t)OnDataSent);
  esp_now_register_recv_cb(OnDataRecv);
  
  // Peer registrieren
  memcpy(peerInfo.peer_addr, peerAddress, 6);
  peerInfo.channel = 0;  
  peerInfo.encrypt = false;
  
  if (esp_now_add_peer(&peerInfo) != ESP_OK){
    Serial.println("Failed to add peer");
    return;
  }

  // Fülle unser Test-Paket mit Dummy-Daten (0 bis 249)
  for(int i = 0; i < 250; i++) {
    myData.payload[i] = (uint8_t)i;
  }

  Serial.println("Starte ESP-NOW Bandbreiten-Test...");
}

void loop() {
  
  // DAUERFEUER: Senden so schnell der ESP32 kann
  esp_err_t result = esp_now_send(peerAddress, (uint8_t *) &myData, sizeof(myData));
  
  // Wenn der Puffer voll ist, 1ms Zeit geben
  if (result != ESP_OK) {
    delay(1); 
  }

  // AUSWERTUNG: Jede Sekunde die Statistik ausdrucken
  unsigned long currentTime = millis();
  if (currentTime - lastTime >= 1000) {
    
    // Bandbreite in Kilobyte pro Sekunde berechnen
    float tx_kbs = (float)bytesSent / 1024.0;
    float rx_kbs = (float)bytesReceived / 1024.0;

    Serial.printf("Sende-Bandbreite (TX): %.2f KB/s (%d Pakete) | Empfangs-Bandbreite (RX): %.2f KB/s (%d Pakete)\n", 
                  tx_kbs, packetsSent, rx_kbs, packetsReceived);

    // Zähler für die nächste Sekunde zurücksetzen
    bytesSent = 0;
    bytesReceived = 0;
    packetsSent = 0;
    packetsReceived = 0;
    
    lastTime = currentTime;
  }
}