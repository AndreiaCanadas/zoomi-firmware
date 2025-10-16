
#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClient.h>
#include "IoTxChain-lib.h"
#include <TinyGPS++.h>
#include <HardwareSerial.h>
#include <cstdint>
#include "variables.h"
#include "credentials.h"
#include "AnchorEvents.h"

/*****************************************************************************************  
* Global Variables
*****************************************************************************************/ 

// Device state variable
DeviceState state = START;
DeviceState previousState = ERROR;  // Initialize to different value to print first state

// WiFi
#define WIFI_TIMEOUT_MS 10000

// Solana Connection
String solanaRpcUrl = "https://api.devnet.solana.com";
IoTxChain solana(solanaRpcUrl);

#define PROGRAM_ID "C3fDBNS8FdQTR6XYkMk2dYH1YgZgy5R7tj7jANs34gfA"
Pubkey TOKEN_PROGRAM_ID = Pubkey::fromBase58("TokenkegQfeZyiNwAJbNbGKPFXCWuBvf9Ss623VQ5DA");
Pubkey SYSTEM_PROGRAM_ID = Pubkey::fromBase58("11111111111111111111111111111111");

// Solana Accounts
Pubkey scooterDevicePubkey;
Keypair scooterDeviceKeypair;
std::vector<uint8_t> programId;
Pubkey scooterAccountPdaPubkey;

// Initialize Event Listener (global instance)
AnchorEventListener* eventListener = nullptr;

// Rental Variables
uint16_t rentalDuration = 0;                // total rental duration in hours
unsigned long totalRentalDuration = 0;      // total rental duration in milliseconds
unsigned long rentalDurationRemaining = 0;  // remaining rental duration in milliseconds
unsigned long rentalStartTime = 0;          // rental start time in milliseconds
unsigned long elapsedTime = 0;              // elapsed time since rental started in milliseconds

// GPS
#define GPS_RX 6
#define GPS_TX 7
TinyGPSPlus gps;
HardwareSerial gpsSerial(2);
int32_t lat_int = 0;
int32_t lon_int = 0;

// Auxiliary Variables
#define GPS_SEND_INTERVAL_MS 300000 // 5 minutes (300000ms)
#define GPS_DISPLAY_INTERVAL_MS 60000 // 1 minute (60000ms)
unsigned long timeMs = millis();
unsigned long lastGPSSendTime = -GPS_SEND_INTERVAL_MS;
unsigned long lastGPSDisplayTime = -GPS_DISPLAY_INTERVAL_MS;

bool successWiFi = false;
bool successPda = false;



/*****************************************************************************************
* Function Declarations
*****************************************************************************************/ 
bool connectToWiFi();
void displayGPSInfo();
bool prepareSolanaAccounts();
bool sendGPSLocation(int32_t location_lat, int32_t location_lon);
void handleUnlockEvent(const AnchorEvent& event);  // Event handler callbacks for ScooterUnlocked
void handleExtendRentalEvent(const AnchorEvent& event);  // Event handler callbacks for RentalExtended
void handleRentalEndedEvent(const AnchorEvent& event);  // Event handler callbacks for RentalEnded
void setupEventListener();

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

  // Print state only when it changes
  if (state != previousState) {
    switch (state) {
      case START:    Serial.println("\n::START::\n"); break;
      case IDLE:     Serial.println("\n::IDLE::\n"); break;
      case UNLOCKING: Serial.println("\n::UNLOCKING::\n"); break;
      case ACTIVE:   Serial.println("\n::ACTIVE::\n"); break;
      case LOCKING:  Serial.println("\n::LOCKING::\n"); break;
      case RETURNED: Serial.println("\n::RETURNED::\n"); break;
      case ERROR:    Serial.println("\n::ERROR::\n"); break;
    }
    previousState = state;
  }

  switch (state) {
    case START:
      // Handle start state
      
      // Connect to WiFi
      successWiFi = connectToWiFi();
      if (!successWiFi) {
        state = ERROR;
        break;
      }
      // Prepare Solana Accounts
      Serial.println("Preparing Solana Accounts...");
      successPda = prepareSolanaAccounts();
      if (!successPda) {
        Serial.println("Failed to prepare Solana Accounts");
        state = ERROR;
        break;
      }
      Serial.println("Successfully prepared Solana Accounts");

      // Setup Anchor event listener
      setupEventListener();

      // Set state to idle
      state = IDLE;
      break;
      
    case IDLE:
      // Handle idle state

      // Read GPS data
      while(gpsSerial.available()){
        if (gps.encode(gpsSerial.read())) {
          // Display GPS info
          if (timeMs - lastGPSDisplayTime >= GPS_DISPLAY_INTERVAL_MS) {
            lastGPSDisplayTime = timeMs;
            displayGPSInfo();
          }

          // Convert GPS coordinates from double to int32_t (multiply by 1000000 for 6 decimal precision)
          if (gps.location.isValid()) {
            lat_int = static_cast<int32_t>(gps.location.lat() * 1000000);
            lon_int = static_cast<int32_t>(gps.location.lng() * 1000000);
          }

        }
      }

      // Send GPS location
      if (timeMs - lastGPSSendTime >= GPS_SEND_INTERVAL_MS) {
        lastGPSSendTime = timeMs;

        digitalWrite(LED_GREEN, !digitalRead(LED_GREEN));

        bool success = sendGPSLocation(lat_int, lon_int);
        if (success) {
          Serial.println("\nGPS location sent successfully!");
        } else {
          Serial.println("\nFailed to send GPS location!");
        }
      }

      // Wait for unlock command (Solana event) to go to unlocking state
      if (eventListener != nullptr && eventListener->isActive()) {
        eventListener->poll();
      }

      // TODO: Add error handling

      break;
    case UNLOCKING:
      // Handle unlocking state

      // TODO: Add code for unlocking the solenoid lock (Activate relay module)

      // TODO: Play feedback sound (buzzer) to confirm unlocking

      // TODO: is it possible to confirm unlocking??

      // TODO: Start rental timer (Question: how should the time sync with the blockchain?? or there is no need??)

      rentalStartTime = timeMs;

      // TODO: Add error handling


      // Set state to active
      state = ACTIVE;
      break;

    case ACTIVE:
      // Handle active state

      // Calculate elapsed time since rental started
      elapsedTime = timeMs - rentalStartTime;

      // Check if rental duration has expired
      if (elapsedTime >= totalRentalDuration) {
        // Rental has expired
        rentalDurationRemaining = 0;
        // TODO: Start buzzer
        
      } else {
        // Update rental duration remaining
        rentalDurationRemaining = totalRentalDuration - elapsedTime;
      }

      // Read GPS data
      while(gpsSerial.available()){
        if (gps.encode(gpsSerial.read())) {
          // Display GPS info
          if (timeMs - lastGPSDisplayTime >= GPS_DISPLAY_INTERVAL_MS) {
            lastGPSDisplayTime = timeMs;
            displayGPSInfo();
          }

          // Convert GPS coordinates from double to int32_t (multiply by 1000000 for 6 decimal precision)
          if (gps.location.isValid()) {
            lat_int = static_cast<int32_t>(gps.location.lat() * 1000000);
            lon_int = static_cast<int32_t>(gps.location.lng() * 1000000);
          }

        }
      }

      // Send GPS location
      if (timeMs - lastGPSSendTime >= GPS_SEND_INTERVAL_MS) {
        lastGPSSendTime = timeMs;

        digitalWrite(LED_GREEN, !digitalRead(LED_GREEN));

        bool success = sendGPSLocation(lat_int, lon_int);
        if (success) {
          Serial.println("\nGPS location sent successfully!");
        } else {
          Serial.println("\nFailed to send GPS location!");
        }
      }
    
      // Wait for events (Rental Extended or Rental Ended)
      if (eventListener != nullptr && eventListener->isActive()) {
        eventListener->poll();
      }

      // TODO: Add error handling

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
    {'s','c','o','o','t','y'},
    scooterDevicePubkey.data
  };
  uint8_t bump;
  if (!solana.findProgramAddress(seeds, programId, scooterAccountPda, bump)) {
      Serial.println("❌ Failed to find Scooter Account PDA.");
      return false;
  }
  scooterAccountPda = std::vector<uint8_t>(base58ToPubkey("s2DX1fcYQPfsMeKkdcDebZVSFBAK3q74ZPm1mYdZZ2W"));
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


/*****************************************************************************************
* Function: Setup Event Listener
*
* Description: Sets up the Anchor event listener
* Parameters: None
* Returns: None
*****************************************************************************************/ 
void setupEventListener() {
  Serial.println("\nSetting up Anchor Event Listener...");
  
  // Configure the event listener
  EventListenerConfig config;
  config.programId = PROGRAM_ID;  // Your Anchor program ID
  config.pollIntervalMs = 30000;  // Poll every 30 seconds (reduced frequency)
  config.maxEvents = 5;           // Check last 5 transactions
  config.onlyConfirmed = true;    // Only confirmed transactions
  config.startSlot = 0;           // Start from latest
  
  // Create event listener instance
  eventListener = new AnchorEventListener(config);
  
  // Register event handlers for the program's events
  eventListener->registerEventHandler("ScooterUnlocked", handleUnlockEvent);
  eventListener->registerEventHandler("RentalExtended", handleExtendRentalEvent);
  eventListener->registerEventHandler("RentalEnded", handleRentalEndedEvent);

  // Start listening
  eventListener->startListening();
  
  Serial.println("Event listener configured and started!");
}


/*****************************************************************************************
* Function: Handle Unlock Event
*
* Description: Handles the scooter unlocked event
* Parameters: const AnchorEvent& event
* Returns: None
*****************************************************************************************/ 
void handleUnlockEvent(const AnchorEvent& event) {
  Serial.println("\nSCOOTER UNLOCKED EVENT DETECTED!");
  Serial.print("  Transaction: ");
  Serial.println(event.signature);
  Serial.print("  Slot: ");
  Serial.println(event.slot);
  
  // Parse ScooterUnlocked Event data structure:
  // - zoomi_device_pubkey: Pubkey (32 bytes)
  // - rental_duration: u16 (2 bytes)
  
  // Decode base64 to get actual bytes
  uint8_t decodedData[64];
  extern int base64_decode(const String& encoded, uint8_t* output, int maxLen);
  int decodedLen = base64_decode(event.rawData, decodedData, 64);
  
  if (decodedLen >= 24) {  // 8 bytes discriminator + 32 bytes pubkey + 2 bytes duration
    // Skip discriminator (8 bytes) and parse values
    std::vector<uint8_t> zoomi_device_pubkey = std::vector<uint8_t>(32, 0);
    uint16_t rental_duration = 0;
    
    
    // Parse zoomi_device_pubkey
    for (int i = 0; i < 32; i++) {
      zoomi_device_pubkey[i] = decodedData[8 + i];
    }
    
    // Parse rental_duration
    for (int i = 0; i < 2; i++) {
      rental_duration |= ((uint16_t)decodedData[40 + i]) << (i * 8);
    }
    
    Serial.print("  Zoomi Device Pubkey: ");
    Serial.println(base58Encode(zoomi_device_pubkey.data(), zoomi_device_pubkey.size()));
    Serial.print("  Rental Duration: ");
    Serial.print(rental_duration);
    Serial.println(" hours");
    
    // Flash Built-In LED pattern for transfer
    for (int i = 0; i < 5; i++) {
      digitalWrite(LED_BUILTIN, LOW);
      delay(50);
      digitalWrite(LED_BUILTIN, HIGH);
      delay(50);
    }

    // TODO: Add logic for validation of the event received

    // Check device pubkey match and set rental duration
    if (zoomi_device_pubkey == scooterDevicePubkey.data) {
      Serial.println("Device pubkey matches! Proceeding to UNLOCKING state...");
      rentalDuration = rental_duration;
      totalRentalDuration = rentalDuration * 3600000; // Convert hours to milliseconds
      rentalDurationRemaining = totalRentalDuration; // Convert hours to milliseconds
      state = UNLOCKING;
    } else {
      Serial.println("Device pubkey does not match! Skipping event...");
    }
  }
}

/*****************************************************************************************
* Function: Handle Extend Rental Event
*
* Description: Handles the scooter extend rental event
* Parameters: const AnchorEvent& event
* Returns: None
*****************************************************************************************/ 
void handleExtendRentalEvent(const AnchorEvent& event) {
  Serial.println("\nSCOOTER EXTEND RENTAL EVENT DETECTED!");
  Serial.print("  Transaction: ");
  Serial.println(event.signature);
  Serial.print("  Slot: ");
  Serial.println(event.slot);
  
  // Parse RentalExtended Event data structure:
  // - zoomi_device_pubkey: Pubkey (32 bytes)
  // - additional_rental_period: u16 (2 bytes)
  
  // Decode base64 to get actual bytes
  uint8_t decodedData[64];
  extern int base64_decode(const String& encoded, uint8_t* output, int maxLen);
  int decodedLen = base64_decode(event.rawData, decodedData, 64);
  
  if (decodedLen >= 24) {  // 8 bytes discriminator + 32 bytes pubkey + 2 bytes duration
    // Skip discriminator (8 bytes) and parse values
    std::vector<uint8_t> zoomi_device_pubkey = std::vector<uint8_t>(32, 0);
    uint16_t additional_rental_period = 0;
    
    
    // Parse zoomi_device_pubkey
    for (int i = 0; i < 32; i++) {
      zoomi_device_pubkey[i] = decodedData[8 + i];
    }
    
    // Parse rental_duration
    for (int i = 0; i < 2; i++) {
      additional_rental_period |= ((uint16_t)decodedData[40 + i]) << (i * 8);
    }
    
    Serial.print("  Zoomi Device Pubkey: ");
    Serial.println(base58Encode(zoomi_device_pubkey.data(), zoomi_device_pubkey.size()));
    Serial.print("  Additional Rental Period: ");
    Serial.print(additional_rental_period);
    Serial.println(" hours");
    
    // Flash Built-In LED pattern for transfer
    for (int i = 0; i < 5; i++) {
      digitalWrite(LED_BUILTIN, LOW);
      delay(50);
      digitalWrite(LED_BUILTIN, HIGH);
      delay(50);
    }

    // TODO: Add logic for validation of the event received

    // Check device pubkey match and set rental duration
    if (zoomi_device_pubkey == scooterDevicePubkey.data) {
      Serial.println("Device pubkey matches! Processing extension of rental duration...");
      rentalDuration += additional_rental_period;
      totalRentalDuration += additional_rental_period * 3600000; // Convert hours to milliseconds
      rentalDurationRemaining += additional_rental_period * 3600000; // Add extension to remaining time
      Serial.println("New rental duration: ");
      Serial.print(rentalDuration);
      Serial.println(" hours");
      Serial.println("New rental duration remaining: ");
      Serial.print(rentalDurationRemaining);
      Serial.println(" milliseconds");
    } else {
      Serial.println("Device pubkey does not match! Skipping event...");
    }
  }
}

/*****************************************************************************************
* Function: Handle Rental Ended Event
*
* Description: Handles the scooter rental ended event
* Parameters: const AnchorEvent& event
* Returns: None
*****************************************************************************************/ 
void handleRentalEndedEvent(const AnchorEvent& event) {
  Serial.println("\nSCOOTER RENTAL ENDED EVENT DETECTED!");

  Serial.print("  Transaction: ");
  Serial.println(event.signature);
  Serial.print("  Slot: ");
  Serial.println(event.slot);
  
  // Parse RentalEnded Event data structure:
  // - zoomi_device_pubkey: Pubkey (32 bytes)
  
  // Decode base64 to get actual bytes
  uint8_t decodedData[64];
  extern int base64_decode(const String& encoded, uint8_t* output, int maxLen);
  int decodedLen = base64_decode(event.rawData, decodedData, 64);
  
  if (decodedLen >= 24) {  // 8 bytes discriminator + 32 bytes pubkey
    // Skip discriminator (8 bytes) and parse values
    std::vector<uint8_t> zoomi_device_pubkey = std::vector<uint8_t>(32, 0);
    
    // Parse zoomi_device_pubkey
    for (int i = 0; i < 32; i++) {
      zoomi_device_pubkey[i] = decodedData[8 + i];
    }
    
    Serial.print("  Zoomi Device Pubkey: ");
    Serial.println(base58Encode(zoomi_device_pubkey.data(), zoomi_device_pubkey.size()));
    
    // Flash Built-In LED pattern for transfer
    for (int i = 0; i < 5; i++) {
      digitalWrite(LED_BUILTIN, LOW);
      delay(50);
      digitalWrite(LED_BUILTIN, HIGH);
      delay(50);
    }

    // TODO: Add logic for validation of the event received

    // Check device pubkey match and set rental duration
    if (zoomi_device_pubkey == scooterDevicePubkey.data) {
      Serial.println("Device pubkey matches! Processing rental end...");
      state = LOCKING;
    } else {
      Serial.println("Device pubkey does not match! Skipping event...");
    }
  }
}