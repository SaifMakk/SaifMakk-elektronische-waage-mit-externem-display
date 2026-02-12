/* Projektname :E-Waage
 * Institute:FH-Dortmund
 * Module :Technische Anwendugen Seminar
 * Students: Makhlouf Seifeddine , Mohamed Younes Mahdhbi
 */

// waagedisplay.h
#ifndef WAAGEDISPLAY_H
#define WAAGEDISPLAY_H

#include <Arduino.h>
#include <SSD1306.h>
#include <String.h>

//Display Settings
#define OLED_ADDRESS 0x3c
#define SDA_PIN 21
#define SCL_PIN 22

// Declare waagedisplay as extern
extern SSD1306 waagedisplay;

// Public methods
void waagedisplayinit(uint8_t grosse);
void waagedisplayanzeige(float gewicht, float Temperature, float humidity,String unit);

#endif