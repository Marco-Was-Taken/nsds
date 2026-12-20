#include "contiki.h"
#include "net/routing/routing.h"
#include "net/netstack.h"
#include "net/ipv6/simple-udp.h"
#include "random.h"

#include <string.h>

#include "sys/log.h"
#define LOG_MODULE "App"
#define LOG_LEVEL LOG_LEVEL_INFO

#define UDP_CLIENT_PORT 8765
#define UDP_SERVER_PORT 5678

#define MAX_RECEIVERS   10
#define MAX_READINGS    10
#define ALERT_THRESHOLD 19

static struct simple_udp_connection udp_conn;

static unsigned readings[MAX_READINGS];
static unsigned next_reading = 0;
static uint8_t num_readings = 0;

/*
 * TODO (Eval 2022 - A Simple Sensing Application):
 * 1) Store known clients up to MAX_RECEIVERS:
 *    - static uip_ipaddr_t receivers[MAX_RECEIVERS];
 *    - static uint8_t known_receivers = 0;
 * 2) Handle outgoing high-temperature alerts without back-to-back calls to
 *    simple_udp_sendto() (outgoing queue has size 1):
 *    - e.g. add an alert process woken up when average > ALERT_THRESHOLD,
 *      staggering transmissions to each known receiver with an etimer.
 */

/*---------------------------------------------------------------------------*/
PROCESS(udp_server_process, "UDP server");
AUTOSTART_PROCESSES(&udp_server_process);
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
  unsigned reading;
  unsigned sum = 0;
  float average;
  uint8_t i;

  (void)c;
  (void)sender_port;
  (void)receiver_addr;
  (void)receiver_port;

  if(datalen != sizeof(reading)) {
    LOG_WARN("Unexpected reading size: %u\n", datalen);
    return;
  }

  memcpy(&reading, data, sizeof(reading));
  LOG_INFO("Received reading %u from ", reading);
  LOG_INFO_6ADDR(sender_addr);
  LOG_INFO_("\n");

  /* Collect the last MAX_READINGS temperature readings */
  readings[next_reading] = reading;
  next_reading = (next_reading + 1) % MAX_READINGS;
  if(num_readings < MAX_READINGS) {
    num_readings++;
  }

  /* Compute average of received readings */
  for(i = 0; i < num_readings; i++) {
    sum += readings[i];
  }
  average = (float)sum / num_readings;
  LOG_INFO("Current average is %f\n", average);

  /*
   * TODO (Eval 2022 - A Simple Sensing Application):
   * 1) Register sender_addr in receivers[] if not already known (use
   *    uip_ipaddr_cmp() and uip_ipaddr_copy(), up to MAX_RECEIVERS).
   * 2) If average > ALERT_THRESHOLD, notify all known clients of a
   *    "high temperature alert" (staggered, not back-to-back!).
   */
}
/*---------------------------------------------------------------------------*/
PROCESS_THREAD(udp_server_process, ev, data)
{
  uint8_t i;

  PROCESS_BEGIN();

  /* Initialize temperature buffer */
  for(i = 0; i < MAX_READINGS; i++) {
    readings[i] = 0;
  }

  /* Initialize DAG root */
  NETSTACK_ROUTING.root_start();

  /* Initialize UDP connection */
  simple_udp_register(&udp_conn, UDP_SERVER_PORT, NULL,
                      UDP_CLIENT_PORT, udp_rx_callback);

  PROCESS_END();
}
/*---------------------------------------------------------------------------*/
