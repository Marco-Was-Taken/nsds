#include "contiki.h"
#include "net/routing/routing.h"
#include "net/netstack.h"
#include "net/ipv6/simple-udp.h"

#include "sys/log.h"
#define LOG_MODULE "App"
#define LOG_LEVEL LOG_LEVEL_INFO

#define UDP_CLIENT_PORT 8765
#define UDP_SERVER_PORT 5678

#define PRINT_INTERVAL  (60 * CLOCK_SECOND)
#define CLIENT_TIMEOUT  (180) /* 3 consecutive minutes in seconds */

static struct simple_udp_connection udp_conn;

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
  (void)c;
  (void)sender_port;
  (void)receiver_addr;
  (void)receiver_port;
  (void)data;
  (void)datalen;

  /*
   * TODO (Eval 2024 - Simple RPL Monitor):
   * 1) Extract the reported parent address/id from data (check datalen).
   * 2) Look up sender_addr in your client table using uip_ipaddr_cmp().
   *    - If found: update parent (uip_ipaddr_copy) and refresh last_seen timestamp.
   *    - If new: add entry (uip_ipaddr_copy) and record last_seen timestamp.
   */
  LOG_INFO("Received parent report from ");
  LOG_INFO_6ADDR(sender_addr);
  LOG_INFO_(" (%u bytes)\n", datalen);
}
/*---------------------------------------------------------------------------*/
PROCESS_THREAD(udp_server_process, ev, data)
{
  static struct etimer monitor_timer;

  PROCESS_BEGIN();

  /* Initialize DAG root */
  NETSTACK_ROUTING.root_start();

  /* Initialize UDP connection */
  simple_udp_register(&udp_conn, UDP_SERVER_PORT, NULL,
                      UDP_CLIENT_PORT, udp_rx_callback);

  etimer_set(&monitor_timer, PRINT_INTERVAL);
  while(1) {
    PROCESS_WAIT_EVENT_UNTIL(etimer_expired(&monitor_timer));

    /*
     * TODO (Eval 2024 - Simple RPL Monitor):
     * 1) Remove clients not heard for at least 3 consecutive minutes (CLIENT_TIMEOUT).
     * 2) Print the current stored RPL topology (client -> parent).
     */
    LOG_INFO("RPL Monitor tick (uptime=%lu s)\n", (unsigned long)clock_seconds());

    etimer_reset(&monitor_timer);
  }

  PROCESS_END();
}
/*---------------------------------------------------------------------------*/
