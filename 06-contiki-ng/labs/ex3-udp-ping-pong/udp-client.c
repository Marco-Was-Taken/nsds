#include <stdio.h>
#include "contiki.h"
#include "net/routing/routing.h"
#include "random.h"
#include "net/netstack.h"
#include "net/ipv6/simple-udp.h"

#include "sys/log.h"
#define LOG_MODULE "App"
#define LOG_LEVEL LOG_LEVEL_INFO

#define WITH_SERVER_REPLY  1
#define UDP_CLIENT_PORT	8765
#define UDP_SERVER_PORT	5678

#define START_INTERVAL		(15 * CLOCK_SECOND)
#define SEND_INTERVAL		  (60 * CLOCK_SECOND)

#define MAX_NUMBER_OF_COUNT 100

#define MAX_TIME (CLOCK_SECOND * 10)
#define CONFIG_TIME (CLOCK_SECOND * 20)
static struct simple_udp_connection udp_conn;

static struct etimer receiver_timer;
static process_event_t rx_event;
static uint8_t done = 0;
static int count = 0;

/*---------------------------------------------------------------------------*/
PROCESS(udp_client_process, "UDP client");
AUTOSTART_PROCESSES(&udp_client_process);
/*---------------------------------------------------------------------------*/
static void
udp_rx_callback(struct simple_udp_connection *c,
         const uip_ipaddr_t *sender_addr,
         uint16_t sender_port,
         const uip_ipaddr_t *receiver_addr,
         uint16_t receiver_port,
         const uint8_t *data,
         uint16_t datalen)
{
  int rx_count;

  if(datalen != sizeof(rx_count)) {
    return;
  }
  rx_count = *(int *)data;
  printf("Received %d from server.\n", rx_count);

  if(rx_count != count + 1) {
    printf("Ignore wrong packet in sequence order!\n");
    return;
  }

  if(rx_count < MAX_NUMBER_OF_COUNT) {
    count = rx_count + 1;
    simple_udp_sendto(&udp_conn, &count, sizeof(count), sender_addr);
    process_post(&udp_client_process, rx_event, NULL);
  } else {
    done = 1;
    process_post(&udp_client_process, rx_event, NULL);
  }
}
/*---------------------------------------------------------------------------*/
PROCESS_THREAD(udp_client_process, ev, data)
{
  static struct etimer periodic_timer;
  uip_ipaddr_t dest_ipaddr;

  static struct etimer config_timer;

  PROCESS_BEGIN();
  rx_event = process_alloc_event();
  etimer_set(&config_timer, CONFIG_TIME);

  /* Initialize UDP connection */
  simple_udp_register(&udp_conn, UDP_CLIENT_PORT, NULL,
                      UDP_SERVER_PORT, udp_rx_callback);

  PROCESS_WAIT_EVENT_UNTIL(etimer_expired(&config_timer));

  while(1) {
    if(NETSTACK_ROUTING.node_is_reachable() && NETSTACK_ROUTING.get_root_ipaddr(&dest_ipaddr)) {
      count = 0;
      printf("Sending %d to server.\n", count);
      simple_udp_sendto(&udp_conn, &count, sizeof(count), &dest_ipaddr);

      while(!done) {
        etimer_set(&receiver_timer, MAX_TIME);
        PROCESS_WAIT_EVENT_UNTIL(etimer_expired(&receiver_timer) || ev == rx_event);
        if(done) {
          etimer_stop(&receiver_timer);
          break;
        }
        if(etimer_expired(&receiver_timer)) {
          printf("Packet lost, restarting from 0...\n");
          break;
        }
      }

      if(done) {
        printf("Ping-pong completed!\n");
        break;
      }
    } else {
      printf("Network not reachable...\n");
      etimer_set(&periodic_timer, 5 * CLOCK_SECOND);
      PROCESS_WAIT_EVENT_UNTIL(etimer_expired(&periodic_timer));
    }
  }

  PROCESS_END();
}
/*---------------------------------------------------------------------------*/
