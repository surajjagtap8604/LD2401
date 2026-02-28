#include <Arduino.h>

#include "RadarParser.h"
#include "RadarDecoder.h"
#include "RadarData.h"
#include "Kalman1D.h"

constexpr uint8_t RELAY_PIN = 0;
static bool relayState = false;

Kalman1D motionKF(0.01f,40.0f);
Kalman1D stationaryKF(0.001f, 5.0f);


// Radar protocol constants
static const uint8_t RADAR_HEADER[] = {0xF4, 0xF3, 0xF2, 0xF1};
static const uint8_t RADAR_TAIL[]   = {0xF8, 0xF7, 0xF6, 0xF5};

// UART configuration
#define RADAR_RX_PIN 6
#define RADAR_TX_PIN 7
#define RADAR_BAUD   256000

// Protocol configuration
ProtocolConfig radarProtocol = {
    .header = RADAR_HEADER,
    .headerSize = sizeof(RADAR_HEADER),
    .tail = RADAR_TAIL,
    .tailSize = sizeof(RADAR_TAIL),
    .maxPayloadSize = 256,
    .decodePayLoad = decodeRadarPayload
};

// Parser instance
RadarParser radar(
    Serial1,
    radarProtocol,
    RADAR_RX_PIN,
    RADAR_TX_PIN,
    RADAR_BAUD
);

// Frame callback
void onRadarFrame(const RadarData& data)
{
    float motionFiltered = motionKF.update((float)data.motionEnergy);

    float stationaryFiltered = stationaryKF.update((float)data.stationaryEnergy);

    

    if ( stationaryFiltered > 25)
    {
        if (!relayState && stationaryFiltered  > 25)
    {
        relayState = true;
        digitalWrite(RELAY_PIN, HIGH);
    }else if (relayState && motionFiltered <= 10)
    {
        relayState = false;
        digitalWrite(RELAY_PIN, LOW);
    }
    }
    else if (relayState && stationaryFiltered <= 15)
    {
        relayState = false;
        digitalWrite(RELAY_PIN, LOW);
    } 
    Serial.println("---- Radar Frame ----");

    Serial.print("Status: ");
    Serial.println(data.status);

    Serial.print("Motion Distance: ");
    Serial.print(data.motionDistance);
    Serial.println(" cm");

    Serial.print("Motion Energy: ");
    Serial.println(data.motionEnergy);

    Serial.print("Stationary Distance: ");
    Serial.print(data.stationaryDistance);
    Serial.println(" cm");

    Serial.print("Stationary Energy: ");
    Serial.println(data.stationaryEnergy);

    Serial.print("Detection Distance: ");
    Serial.print(data.detectionDistance);
    Serial.println(" cm");

    Serial.print("Filtered SE : ");
    Serial.print(stationaryFiltered);
    Serial.println(" cm");

    Serial.print("Filtered ME: ");
    Serial.print(motionFiltered);
    Serial.println(" cm");

    Serial.println("----------------------");
}

void setup()
{
    Serial.begin(256000);
    delay(100);

    pinMode(RELAY_PIN, OUTPUT);
    digitalWrite(RELAY_PIN, LOW);

    Serial.println("[Radar] Starting...");

    radar.onFrame(onRadarFrame);
    radar.begin();
}

void loop()
{
    radar.process();
}
