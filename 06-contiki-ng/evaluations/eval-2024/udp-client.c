#include "contiki.h"
#include "net/routing/routing.h"
#include "net/routing/rpl-lite/rpl.h"
#include "net/netstack.h"
#include "net/ipv6/simple-udp.h"
#include "random.h"

#include "sys/log.h"
#define LOG_MODULE "App"
#define LOG_LEVEL LOG_LEVEL_INFO

#define UDP_CLIENT_PORT 8765
#define UDP_SERVER_PORT 5678

#define START_INTERVAL  (15 * CLOCK_SECOND)
#define SEND_INTERVAL   (60 * CLOCK_SECOND)

static struct simple_udp_connection udp_conn;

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
  (void)c;
  (void)sender_addr;
  (void)sender_port;
  (void)receiver_addr;
  (void)receiver_port;
  (void)data;
  (void)datalen;
}
/*---------------------------------------------------------------------------*/
PROCESS_THREAD(udp_client_process, ev, data)
{
  static struct etimer periodic_timer;
  uip_ipaddr_t dest_ipaddr;
  uip_ipaddr_t parent_addr;
  uip_ipaddr_t *parent_ip;

  PROCESS_BEGIN();

  /* Initialize UDP connection */
  simple_udp_register(&udp_conn, UDP_CLIENT_PORT, NULL,
                      UDP_SERVER_PORT, udp_rx_callback);

  /* Stagger initial startup to avoid synchronized transmissions */
  etimer_set(&periodic_timer, START_INTERVAL + (random_rand() % (10 * CLOCK_SECOND)));

  while(1) {
    PROCESS_WAIT_EVENT_UNTIL(etimer_expired(&periodic_timer));

    if(NETSTACK_ROUTING.node_is_reachable() &&
       NETSTACK_ROUTING.get_root_ipaddr(&dest_ipaddr)) {
      if(curr_instance.dag.preferred_parent != NULL) {
        parent_ip = rpl_parent_get_ipaddr(curr_instance.dag.preferred_parent);
        if(parent_ip != NULL) {
          uip_ipaddr_copy(&parent_addr, parent_ip);
          LOG_INFO("Sending preferred parent ");
          LOG_INFO_6ADDR(&parent_addr);
          LOG_INFO_(" to root ");
          LOG_INFO_6ADDR(&dest_ipaddr);
          LOG_INFO_("\n");
          simple_udp_sendto(&udp_conn, &parent_addr, sizeof(parent_addr), &dest_ipaddr);
        } else {
          LOG_WARN("Preferred parent has no IPv6 address yet\n");
        }
      } else {
        LOG_WARN("No RPL preferred parent yet\n");
      }
    } else {
      LOG_INFO("Not reachable yet, skipping parent report\n");
    }

    /* Send again in ~1 minute with small random jitter */
    etimer_set(&periodic_timer, SEND_INTERVAL
               - CLOCK_SECOND + (random_rand() % (2 * CLOCK_SECOND)));
  }

  PROCESS_END();
}
/*---------------------------------------------------------------------------*/
