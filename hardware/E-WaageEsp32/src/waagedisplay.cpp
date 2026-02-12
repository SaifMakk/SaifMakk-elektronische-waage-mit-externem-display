/* Projektname :E-Waage
 * Institute:FH-Dortmund
 * Module :Technische Anwendugen Seminar
 * Students: Makhlouf Seifeddine , Mohamed Younes Mahdhbi
 */


// waagedisplay.cpp
#include "waagedisplay.h"

// Define waagedisplay
SSD1306 waagedisplay(OLED_ADDRESS, SDA_PIN, SCL_PIN);




// init display
void waagedisplayinit(uint8_t grosse) {
    waagedisplay.init();
    switch(grosse) {
        case 10:
            waagedisplay.setFont(ArialMT_Plain_10);
            break;
        case 16:
            waagedisplay.setFont(ArialMT_Plain_16);
            break;
        case 24:
            waagedisplay.setFont(ArialMT_Plain_24);
            break;
        default:
            waagedisplay.setFont(ArialMT_Plain_16);
            break; 
    }

}

// customized anzeige für temp , hum and gewicht
void waagedisplayanzeige(float gewicht, float Temperature, float humidity,String unit){
    
    String anzeige1="Temp ="+String((uint8_t)Temperature)+"C  ***  "+"Hum="+String((uint8_t)humidity);
    String anzeige2="    "+String((uint16_t)gewicht)+ unit;
    waagedisplay.clear();
    waagedisplay.drawString(0, 0, anzeige1);
    waagedisplay.setFont(ArialMT_Plain_24);
    waagedisplay.drawString(0, 20, anzeige2);
    waagedisplay.display();
    waagedisplay.setFont(ArialMT_Plain_10);

}
