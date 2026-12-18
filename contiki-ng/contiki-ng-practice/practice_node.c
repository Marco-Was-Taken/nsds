#include "contiki.h"
#include "sys/etimer.h"
#include "sys/log.h"

#define LOG_MODULE "PracticeApp"
#define LOG_LEVEL LOG_LEVEL_INFO

/*
 * NSDS Contiki-NG Practice Workspace — Starter Node
 *
 * Compilazione nella VM:
 *   make TARGET=native && ./practice_node.native
 *   make TARGET=sky    (oppure carica direttamente questo .c dentro COOJA)
 */

PROCESS(practice_node_process, "Practice Node Process");
AUTOSTART_PROCESSES(&practice_node_process);

PROCESS_THREAD(practice_node_process, ev, data)
{
  static struct etimer timer;

  PROCESS_BEGIN();

  etimer_set(&timer, CLOCK_SECOND * 5);

  while(1) {
    PROCESS_WAIT_EVENT_UNTIL(etimer_expired(&timer));
    LOG_INFO("Practice node tick (uptime=%lu s)\n", (unsigned long)clock_seconds());
    etimer_reset(&timer);
  }

  PROCESS_END();
}
