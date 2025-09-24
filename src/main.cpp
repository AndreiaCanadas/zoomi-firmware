


#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClient.h>
#include "IoTxChain-lib.h"
#include "variables.h"
#include "credentials.h"

/*****************************************************************************************  
* Global Variables
*****************************************************************************************/ 
unsigned long timeMs = millis();

// Device state variable
DeviceState state = START;

// WiFi
#define WIFI_TIMEOUT_MS 10000


/*****************************************************************************************
* Function Declarations
*****************************************************************************************/ 
void connectToWiFi();


/*****************************************************************************************
* Function: Initial Setup
*
* Description: 
* Parameters: None
* Returns: None
*****************************************************************************************/ 
void setup() {
  // initialize serial communication
  Serial.begin(115200);
  delay(2000);

  // initialize LEDs
  pinMode(LED_BUILTIN, OUTPUT);
  pinMode(LED_BLUE, OUTPUT);
  pinMode(LED_GREEN, OUTPUT);
  pinMode(LED_RED, OUTPUT);
  digitalWrite(LED_BUILTIN, HIGH);
  digitalWrite(LED_BLUE, HIGH);
  digitalWrite(LED_GREEN, HIGH);
  digitalWrite(LED_RED, HIGH);

}

void loop() {
  timeMs = millis();

  switch (state) {
    case START:
      // Handle start state
      Serial.println("Starting...");
      connectToWiFi();
      state = IDLE;
      break;
    case IDLE:
      // Handle idle state
      break;
    case UNLOCKING:
      // Handle unlocking state
      break;
    case ACTIVE:
      // Handle active state
      break;
    case LOCKING:
      // Handle locking state
      break;
    case RETURNED:
      // Handle returned state
      break;
    case ERROR:
      // Handle error state
      break;
  }

}


/*****************************************************************************************
* Function: Connect to WiFi
*
* Description: Connects to WiFi with global ssid and password
* Parameters: None
* Returns: None
*****************************************************************************************/ 
void connectToWiFi() {
  timeMs = millis();
  Serial.println("Connecting to WiFi...");
  // initialize WiFi
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  // wait for WiFi connection
  while (WiFi.status() != WL_CONNECTED && (millis() - timeMs) < WIFI_TIMEOUT_MS) {
    delay(500);
    Serial.print(".");
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\nWiFi connected");
    Serial.print("IP address: ");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println("WiFi connection failed");
  }
}