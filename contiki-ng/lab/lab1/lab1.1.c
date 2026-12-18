#include "contiki.h"
#include <stdio.h> /* For printf() */

/*---------------------------------------------------------------------------*/
PROCESS(producer, "Producer");
PROCESS(consumer, "Consumer");
AUTOSTART_PROCESSES(&producer, &consumer);

/*---------------------------------------------------------------------------*/
#define SIZE 10
static int length = 0;
static int queue[SIZE];
static process_event_t producer_event;
static process_event_t consumer_event;

PROCESS_THREAD(producer, ev, data)
{
  static struct etimer timer;
  static int counter = 0;
  PROCESS_BEGIN();

  producer_event = process_alloc_event();

  /* Setup a periodic timer that expires after 2 seconds. */
  etimer_set(&timer, CLOCK_SECOND * 2);

  while(1) {
    /* Wait for the periodic timer to expire and then restart the timer. */
    PROCESS_WAIT_EVENT_UNTIL(etimer_expired(&timer));

    if(length >= SIZE) {
      PROCESS_WAIT_EVENT_UNTIL(ev == consumer_event);
      queue[length++] = ++counter;
    } else if(length == 0) {
      queue[length++] = ++counter;
      process_post(&consumer, producer_event, NULL);
    } else {
      queue[length++] = ++counter;
    }

    etimer_reset(&timer);
  }

  PROCESS_END();
}

PROCESS_THREAD(consumer, ev, data)
{
  static struct etimer timer;

  PROCESS_BEGIN();

  consumer_event = process_alloc_event();

  /* Setup a periodic timer that expires after 2 seconds. */
  etimer_set(&timer, CLOCK_SECOND * 2);

  while(1) {
    /* Wait for the periodic timer to expire and then restart the timer. */
    PROCESS_WAIT_EVENT_UNTIL(etimer_expired(&timer));

    if(length >= SIZE) {
      printf("Consumer : %d\n", queue[--length]);
      process_post(&producer, consumer_event, NULL);
    } else if(length == 0) {
      PROCESS_WAIT_EVENT_UNTIL(ev == producer_event);
      printf("Consumer : %d\n", queue[--length]);
    } else {
      printf("Consumer : %d\n", queue[--length]);
    }

    etimer_reset(&timer);
  }

  PROCESS_END();
}
/*---------------------------------------------------------------------------*/





