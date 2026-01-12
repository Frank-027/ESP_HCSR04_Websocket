#include <Arduino.h>
#include <ArduinoJson.h>
#include <WiFi.h>
#include <WebSocketsServer.h>
#include "Secrets.h"

#define TRIG_PIN   5
#define ECHO_PIN  18

//define sound speed in cm/uS
#define SOUND_SPEED 0.034

#define NR_READINGS 5

// Define functions
float measureDistance();
void updateArray( float distance, float* distanceArray, int arraySize );
float calculateAverage( float* distanceArray, int arraySize );
void formatJson(int count, float distance, float averageDistance, String& jsonString );
void webSocketEvent( uint8_t num, WStype_t type, uint8_t * payload, size_t length );

WebSocketsServer webSocket = WebSocketsServer(81);
WiFiClient wifi;

void setup() {
    // Starts the serial communication
    Serial.begin( 115200 ); 

    // Connect to WiFi
    Serial.printf( "\nConnecting to %s", SECRET_SSID );
    WiFi.begin( SECRET_SSID, SECRET_PASS );
        while ( WiFi.status() != WL_CONNECTED ) {
            delay( 500 );
            Serial.print( "." );
        }   
    Serial.printf( "\nWiFi connected - IP-address = %s\n", WiFi.localIP().toString().c_str() );

    // Start WebSocket server
    webSocket.begin();
    webSocket.onEvent( webSocketEvent );
    Serial.println( "WebSocket server started." );

    // Setup pins for HC-SR04
    pinMode( TRIG_PIN, OUTPUT ); // Sets the trigPin as an Output
    pinMode( ECHO_PIN, INPUT ); // Sets the echoPin as an Input
}

void loop() {
    float distance = 0.0;
    float averageDistance = 0.0;
    float distanceArray[NR_READINGS] = {0};
    int count = 0;
    String jsonString = "";

    // Measure by doing 5 readings
    while( count < NR_READINGS ) {
        distance = measureDistance();
        updateArray( distance, distanceArray, NR_READINGS );
        averageDistance = calculateAverage( distanceArray, NR_READINGS );
        formatJson( count, distance, averageDistance, jsonString );
        Serial.printf( "%s\n", jsonString.c_str() );
        webSocket.loop();
        webSocket.broadcastTXT( jsonString );

        count++;
        delay( 100 );
    }
    
    Serial.println( "------------------------" );
    Serial.printf( "Next reading.\n" );
    delay( 5000 );
}

float measureDistance() {
    long duration;
    float distance;

    // Clears the trigPin
    digitalWrite( TRIG_PIN, LOW );
    delayMicroseconds( 2 );
    // Sets the trigPin on HIGH state for 10 micro seconds
    digitalWrite( TRIG_PIN, HIGH );
    delayMicroseconds( 10 );
    digitalWrite( TRIG_PIN, LOW);
    
    // Reads the echoPin, returns the sound wave travel time in microseconds
    duration = pulseIn( ECHO_PIN, HIGH );
    
    // Calculate the distance
    distance = duration * SOUND_SPEED/2;
    distance = round( distance * 100.0 ) / 100.0; // Round to 2 decimals
    
    return distance;
}

void updateArray( float distance, float* distanceArray, int arraySize ) {
    // Shift elements to the left
    for ( int i = 1; i < arraySize; i++ ) {
        distanceArray[i - 1] = distanceArray[i];
    }
    // Add new distance at the end
    distanceArray[arraySize - 1] = distance;
}

float calculateAverage( float* distanceArray, int arraySize ) {
    float sum = 0.0;
    float average = 0.0;

    for ( int i = 0; i < arraySize; i++ ) {
        sum += distanceArray[i];
    }
    average = sum / arraySize;
    average = round( average * 100.0 ) / 100.0; // Round to 2 decimals

    return average;
}

void formatJson(int count, float distance, float averageDistance, String& jsonString ) {
    StaticJsonDocument<200> doc;
    doc["reading"] = count+1;
    doc["distance_cm"] = distance;
    doc["averageDistance"] = averageDistance;

    serializeJson(doc, jsonString);
}

void webSocketEvent( uint8_t num, WStype_t type, uint8_t * payload, size_t length ) {
    switch( type ) {
        case WStype_DISCONNECTED:
            Serial.printf( "WebSocket client %u disconnected.\n", num );
            break;
        case WStype_CONNECTED:
            {
                IPAddress ip = webSocket.remoteIP( num );
                Serial.printf( "WebSocket client %u connected from %d.%d.%d.%d\n", 
                    num, ip[0], ip[1], ip[2], ip[3] );
            }
            break;
        case WStype_TEXT:
            Serial.printf( "WebSocket client %u sent text: %s\n", num, payload );
            // Echo the message back to the client
            webSocket.sendTXT( num, payload, length );
            break;
        default:
            break;
    }
}