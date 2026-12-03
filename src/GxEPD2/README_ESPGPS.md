# GxEPD2 (deelkopie)

Kopie van GxEPD2 1.6.9 van Jean-Marc Zingg (GPL-3.0, zie LICENSE):
alleen de bestanden voor de schermen die deze firmware ondersteunt.

Waarom: Arduino linkt elk .cpp-bestand van een bibliotheek mee. De ongebruikte
drivers kostten samen ongeveer 79 kB flash.

Aangepast: alleen drie #include <...> naar #include "..." (GxEPD2_GFX.h en
GxEPD2_EPD.h), zodat de geinstalleerde bibliotheek niet wordt meegenomen.

Een scherm toevoegen: kopieer epd/GxEPD2_xxx.h en .cpp uit de bibliotheek naar
epd/ en voeg het type toe in Display_select.
