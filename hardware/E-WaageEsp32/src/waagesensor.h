/* Projektname :E-Waage
 * Institute:FH-Dortmund
 * Module :Technische Anwendugen Seminar
 * Students: Makhlouf Seifeddine , Mohamed Younes Mahdhbi
 */

// waagesensor.h
#ifndef WAAGESENSOR_H
#define WAAGESENSOR_H


#include <HX711_ADC.h>
#include <Arduino.h>
 
#define HX711_dout 4 //mcu > HX711 dout pin
#define HX711_sck  5 //mcu > HX711 sck pin

// Declare waagedisplay as extern
extern HX711_ADC LoadCell;

// Public methods

void waagesensorinit(float calibrationValue);


#endif