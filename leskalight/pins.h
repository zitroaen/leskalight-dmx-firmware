// Platine V2.0 mit WEMOS LOLIN32 V1.0.0
#pragma once
const int PIN_DMX_TX = 17;        // R6, Optokoppler "Transmit"
const int PIN_DMX_RX = 16;        // R4, Optokoppler "Receive"
const int PIN_DMX_RICHTUNG = 21;  // R5, Optokoppler "Enable": HIGH = senden
const int PIN_LED = 5;            // LED auf dem LOLIN32, leuchtet bei LOW
const int PIN_UPDATE = 14;        // Anschluss "14 / GND": gegen GND = Update installieren
