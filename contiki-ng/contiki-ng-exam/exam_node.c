#include "contiki.h"
#include "sys/etimer.h"
#include "sys/log.h"

#define LOG_MODULE "ExamApp"
#define LOG_LEVEL LOG_LEVEL_INFO

/*
 * NSDS Contiki-NG Evaluation Lab — Starter Skeleton
 *
 * Compilazione nella VM (cartella condivisa):
 *   make TARGET=native && ./exam_node.native
 *   make TARGET=sky    (oppure carica direttamente questo .c dentro COOJA)
 *
 * Prima della consegna (.zip):
 *   make TARGET=native clean
 *   make TARGET=sky clean
 */

PROCESS(exam_node_process, "Exam Node Process");
AUTOSTART_PROCESSES(&exam_node_process);

PROCESS_THREAD(exam_node_process, ev, data)
{
  static struct etimer timer;

  PROCESS_BEGIN();

  etimer_set(&timer, CLOCK_SECOND * 5);

  while(1) {
    PROCESS_WAIT_EVENT_UNTIL(etimer_expired(&timer));
    LOG_INFO("Exam node alive (uptime=%lu s)\n", (unsigned long)clock_seconds());
    etimer_reset(&timer);
  }

  PROCESS_END();
}
