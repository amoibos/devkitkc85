/* Bedient den Z80-Bus. */
#ifndef BUS_H
#define BUS_H

#include <stdbool.h>

void bus_init(void);        /* alle Pins als Eingang */
bool bus_active(void);      /* laeuft der Z80? */
void bus_run(void);         /* Endlosschleife fuer Core 1 */

#endif
