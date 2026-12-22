#include "contiki.h"
#include "sys/etimer.h"
#include "sys/ctimer.h"
#include "sys/rtimer.h"

#include <stdio.h>

/*
 * Template 02: Confronto tra etimer, ctimer e rtimer in Contiki-NG
 *
 * - etimer: genera un evento per il protothread chiamante (PROCESS_WAIT_EVENT_UNTIL)
 * - ctimer: esegue una callback asincrona in modo cooperativo (non preempta altri protothread)
 * - rtimer: lavora con tempo ASSOLUTO (RTIMER_NOW() + delta) e preempta l'esecuzione corrente
 */

static struct ctimer my_ctimer;
static struct rtimer my_rtimer;

static void
ctimer_callback(void *data)
{
  printf("[ctimer] %s\n", (char *)data);
  ctimer_set(&my_ctimer, CLOCK_SECOND * 3, ctimer_callback, data);
}

static void
rtimer_callback(struct rtimer *t, void *data)
{
  (void)t;
  printf("[rtimer] %s\n", (char *)data);
  rtimer_set(&my_rtimer, RTIMER_NOW() + 5 * RTIMER_SECOND, 0,
             rtimer_callback, data);
}

PROCESS(timers_template_process, "Timers Template Process");
AUTOSTART_PROCESSES(&timers_template_process);

PROCESS_THREAD(timers_template_process, ev, data)
{
  static struct etimer periodic_etimer;
  static unsigned tick_count = 0;

  PROCESS_BEGIN();

  rtimer_init();

  /* ctimer: intervallo relativo in tick di clock (CLOCK_SECOND) */
  ctimer_set(&my_ctimer, CLOCK_SECOND * 3, ctimer_callback, "callback ctimer (3s)");

  /* rtimer: timestamp ASSOLUTO in tick ad alta risoluzione (RTIMER_SECOND) */
  rtimer_set(&my_rtimer, RTIMER_NOW() + 5 * RTIMER_SECOND, 0,
             rtimer_callback, "callback rtimer preemptive (5s)");

  /* etimer: sveglia questo protothread ogni 2 secondi */
  etimer_set(&periodic_etimer, CLOCK_SECOND * 2);

  while(1) {
    PROCESS_WAIT_EVENT_UNTIL(etimer_expired(&periodic_etimer));
    tick_count++;
    printf("[etimer] Tick #%u\n", tick_count);
    etimer_reset(&periodic_etimer);
  }

  PROCESS_END();
}
