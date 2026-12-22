#include "contiki.h"
#include "lib/random.h"
#include <stdio.h>

/*---------------------------------------------------------------------------*/
PROCESS(producer_process, "Producer process");
PROCESS(consumer_process, "Consumer process");

AUTOSTART_PROCESSES(&producer_process, &consumer_process);

#define QUEUE_SIZE 10
#define MIN_INTERVAL (CLOCK_SECOND / 10)
#define MAX_INTERVAL (CLOCK_SECOND)

static int queue[QUEUE_SIZE];
static int length = 0;

static int counter = 0;

static process_event_t wake_consumer;
static process_event_t wake_producer;

static clock_time_t
random_interval(void)
{
  return MIN_INTERVAL + (random_rand() % (MAX_INTERVAL - MIN_INTERVAL + 1));
}
/*---------------------------------------------------------------------------*/
PROCESS_THREAD(producer_process, ev, data)
{
  static struct etimer et;

  PROCESS_BEGIN();

  wake_consumer = process_alloc_event();
  wake_producer = process_alloc_event();
  random_init((unsigned short)clock_time());

  /* Yield once so consumer_process completes initialization before events */
  PROCESS_PAUSE();

  while(1) {
    etimer_set(&et, random_interval());
    PROCESS_WAIT_EVENT_UNTIL(etimer_expired(&et));

    while(length >= QUEUE_SIZE) {
      printf("Producer suspended: queue full\n");
      PROCESS_WAIT_EVENT_UNTIL(ev == wake_producer);
    }

    counter++;
    queue[length] = counter;
    printf("Producer put %d on queue (len=%d)\n", queue[length], length + 1);
    if(length == 0) {
      process_post(&consumer_process, wake_consumer, NULL);
    }
    length++;
  }

  PROCESS_END();
}
/*---------------------------------------------------------------------------*/
PROCESS_THREAD(consumer_process, ev, data)
{
  static struct etimer et;

  PROCESS_BEGIN();

  while(1) {
    etimer_set(&et, random_interval());
    PROCESS_WAIT_EVENT_UNTIL(etimer_expired(&et));

    while(length <= 0) {
      printf("Consumer suspended: queue empty\n");
      PROCESS_WAIT_EVENT_UNTIL(ev == wake_consumer);
    }

    length--;
    printf("Consumer get %d from queue (len=%d)\n", queue[length], length);

    if(length == QUEUE_SIZE - 1) {
      process_post(&producer_process, wake_producer, NULL);
    }
  }

  PROCESS_END();
}
/*---------------------------------------------------------------------------*/
