


#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClient.h>
#include "IoTxChain-lib.h"
#include <TinyGPS++.h>
#include <HardwareSerial.h>
#include <cstdint>
#include "variables.h"
#include "credentials.h"

/*****************************************************************************************  
* Global Variables
*****************************************************************************************/ 

// Device state variable
DeviceState state = START;

// WiFi
#define WIFI_TIMEOUT_MS 10000

// Solana Connection
IoTxChain solana("https://api.devnet.solana.com");

#define PROGRAM_ID "2j4NFfTwWjWukncAyLYLKo5GdrCY9f3xqiVNppzHuKMF"
Pubkey TOKEN_PROGRAM_ID = Pubkey::fromBase58("TokenkegQfeZyiNwAJbNbGKPFXCWuBvf9Ss623VQ5DA");
Pubkey SYSTEM_PROGRAM_ID = Pubkey::fromBase58("11111111111111111111111111111111");

// Solana Accounts
Pubkey scooterDevicePubkey;
Keypair scooterDeviceKeypair;
std::vector<uint8_t> programId;
Pubkey scooterAccountPdaPubkey;

// GPS
#define GPS_RX 6
#define GPS_TX 7
TinyGPSPlus gps;
HardwareSerial gpsSerial(2);

// Auxiliary Variables
#define GPS_SEND_INTERVAL_MS 100000 // 5 minutes (300000ms) (TODO UPDATED TESTING)
unsigned long timeMs = millis();
unsigned long lastGPSSendTime = -GPS_SEND_INTERVAL_MS;

bool successWiFi = false;
bool successPda = false;





/*****************************************************************************************
* Function Declarations
*****************************************************************************************/ 
bool connectToWiFi();
void displayGPSInfo();
bool prepareSolanaAccounts();
bool sendGPSLocation(int32_t location_lat, int32_t location_lon);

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

  // initialize GPS
  Serial.println("Initializing GPS...");
  gpsSerial.begin(9600, SERIAL_8N1, GPS_RX, GPS_TX);

}

/*****************************************************************************************
* Function: Main Loop
*****************************************************************************************/ 
void loop() {
  timeMs = millis();

  switch (state) {
    case START:
      // Handle start state
      Serial.println("State: START...");
      
      // Connect to WiFi
      successWiFi = connectToWiFi();
      if (!successWiFi) {
        state = ERROR;
      }else{
        // Prepare Solana Accounts
        Serial.println("Preparing Solana Accounts...");
        successPda = prepareSolanaAccounts();
        if (!successPda) {
          Serial.println("Failed to prepare Solana Accounts");
          state = ERROR;
        }else{
          Serial.println("Successfully prepared Solana Accounts");
          state = IDLE;
        }
      }
      
      state = IDLE;

      break;
    case IDLE:
      // Handle idle state

      // Send GPS location every 5 minutes

      // Read GPS data - TESTING
      while (gpsSerial.available() > 0) {
        if (gps.encode(gpsSerial.read())) {
          displayGPSInfo();
        }
      }
      // delay(5000);
      // digitalWrite(LED_GREEN, !digitalRead(LED_GREEN));

      if (timeMs - lastGPSSendTime >= GPS_SEND_INTERVAL_MS) {
        lastGPSSendTime = timeMs;

        digitalWrite(LED_GREEN, !digitalRead(LED_GREEN));


        // Testing TO BE DELETED
        bool success = sendGPSLocation(10, 10);
        if (success) {
          Serial.println("GPS location sent successfully");
        } else {
          Serial.println("Failed to send GPS location");
        }

        if(gpsSerial.available()){
          if (gps.encode(gpsSerial.read())) {
            // Display GPS info
            displayGPSInfo();

            // Send GPS location
            if (gps.location.isValid()) {
              // Convert GPS coordinates from double to int32_t (multiply by 1000000 for 6 decimal precision)
              int32_t lat_int = static_cast<int32_t>(gps.location.lat() * 1000000);
              int32_t lon_int = static_cast<int32_t>(gps.location.lng() * 1000000);
              bool success = sendGPSLocation(lat_int, lon_int);
              if (success) {
                Serial.println("GPS location sent successfully");
              } else {
                Serial.println("Failed to send GPS location");
              }
            }
          }
        }


      }

      // Wait for unlock command (Solana event) to go to unlocking state (TODO)

      // TODO: Add error handling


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
      // Blink red LED
      digitalWrite(LED_RED, !digitalRead(LED_RED));
      delay(500);
  }

}


/*****************************************************************************************
* Function: Connect to WiFi
*
* Description: Connects to WiFi with global ssid and password
* Parameters: None
* Returns: bool (true if successful, false if failed)
*****************************************************************************************/ 
bool connectToWiFi() {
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
    return true;
  } else {
    Serial.println("WiFi connection failed");
    return false;
  }
}

/*****************************************************************************************
* Function: Display GPS Info (Serial Output)
*
* Description: Displays the GPS location to the Serial Monitor
* Parameters: None
* Returns: None
*****************************************************************************************/ 
void displayGPSInfo() {

  Serial.print(F("Location: ")); 
  if (gps.location.isValid())
  {
    Serial.print(gps.location.lat(), 6);
    Serial.print(F(","));
    Serial.print(gps.location.lng(), 6);
  }
  else
  {
    Serial.print(F("INVALID"));
  }

  Serial.print(F("  Date/Time: "));
  if (gps.date.isValid())
  {
    Serial.print(gps.date.month());
    Serial.print(F("/"));
    Serial.print(gps.date.day());
    Serial.print(F("/"));
    Serial.print(gps.date.year());
  }
  else
  {
    Serial.print(F("INVALID"));
  }

  Serial.print(F(" "));
  if (gps.time.isValid())
  {
    if (gps.time.hour() < 10) Serial.print(F("0"));
    Serial.print(gps.time.hour());
    Serial.print(F(":"));
    if (gps.time.minute() < 10) Serial.print(F("0"));
    Serial.print(gps.time.minute());
    Serial.print(F(":"));
    if (gps.time.second() < 10) Serial.print(F("0"));
    Serial.print(gps.time.second());
    Serial.print(F("."));
    if (gps.time.centisecond() < 10) Serial.print(F("0"));
    Serial.print(gps.time.centisecond());
  }
  else
  {
    Serial.print(F("INVALID"));
  }

  Serial.println();
}


/*****************************************************************************************
* Function: Prepare Solana Accounts
*
* Description: Prepares the Solana accounts and PDAs
* Parameters: None
* Returns: bool (true if successful, false if failed)
*****************************************************************************************/ 
bool prepareSolanaAccounts(){

  // Prepare accounts and signer
  scooterDevicePubkey = Pubkey::fromBase58(PUBLIC_KEY);
  scooterDeviceKeypair = Keypair::fromPrivateKey(scooterKeypair);
  
  // Prepare program ID
  programId = base58ToPubkey(PROGRAM_ID);

  // Find Scooter Account PDA
  std::vector<uint8_t> scooterAccountPda;
  std::vector<std::vector<uint8_t>> seeds = {
    {'s','c','o','o','t','e','r'},
    scooterDevicePubkey.data
  };
  uint8_t bump;
  if (!solana.findProgramAddress(seeds, programId, scooterAccountPda, bump)) {
      Serial.println("❌ Failed to find Scooter Account PDA.");
      return false;
  }
  scooterAccountPdaPubkey.data = scooterAccountPda;
  
  // Print the PDA address to serial monitor
  Serial.print("Scooter Account PDA Address: ");
  Serial.println(base58Encode(scooterAccountPdaPubkey.data.data(), scooterAccountPdaPubkey.data.size()));

  return true;

}

/*****************************************************************************************
* Function: Send GPS Location
*
* Description: Sends the GPS location to the Solana blockchain
* Parameters: i32 location_lat, i32 location_lon
* Returns: bool (true if tx successful, false if tx failed)
*****************************************************************************************/ 
bool sendGPSLocation(int32_t location_lat, int32_t location_lon) {

  // Prepare instruction
  std::vector<uint8_t> discriminator = solana.calculateDiscriminator("update_scooter_location");
  std::vector<uint8_t> data = discriminator;

  // Prepare payload ()
  std::vector<uint8_t> payload(8);
  memcpy(payload.data(), &location_lat, sizeof(int32_t));
  memcpy(payload.data() + 4, &location_lon, sizeof(int32_t));
  data.insert(data.end(), payload.begin(), payload.end());

  Instruction ix(
    Pubkey{programId},
    std::vector<AccountMeta>{
      AccountMeta::signer(scooterDevicePubkey),
      AccountMeta::writable(scooterAccountPdaPubkey, false),
      AccountMeta{SYSTEM_PROGRAM_ID, false, false}   // System Program
    },
    data
  );

  Transaction tx;
    tx.fee_payer = scooterDevicePubkey;
    tx.recent_blockhash = solana.getLatestBlockhash();
    if (tx.recent_blockhash.isEmpty()) {
        Serial.println("❌ Failed to get blockhash!");
        return false;
    }
    tx.add(ix);
    tx.sign({scooterDeviceKeypair});
    String txBase64 = tx.serializeBase64();

    String txSig;
    if (solana.sendRawTransaction(txBase64, txSig)) {
        Serial.println("✅ Anchor tx sent! Signature: " + txSig);
    } else {
        Serial.println("❌ Anchor tx failed.");
        return false;
    }
    return true;
}
