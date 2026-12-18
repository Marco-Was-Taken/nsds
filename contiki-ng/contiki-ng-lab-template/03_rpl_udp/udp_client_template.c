#include "contiki.h"
#include "net/routing/routing.h"
#include "net/routing/rpl-lite/rpl.h"
#include "net/netstack.h"
#include "net/ipv6/simple-udp.h"
#include "net/ipv6/uip.h"
#include "lib/random.h"
#include "sys/log.h"

#include <string.h>

#define LOG_MODULE "RPL-Client"
#define LOG_LEVEL LOG_LEVEL_INFO

#define UDP_CLIENT_PORT 8765
#define UDP_SERVER_PORT 5678
#define SEND_INTERVAL   (30 * CLOCK_SECOND)

static struct simple_udp_connection udp_conn;

typedef struct {
  unsigned seq;
  uip_ipaddr_t parent_addr;
  uint8_t has_parent;
} rpl_report_msg_t;

PROCESS(udp_client_process, "UDP Client");
AUTOSTART_PROCESSES(&udp_client_process);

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

  if(datalen == sizeof(unsigned)) {
    unsigned ack_seq;
    memcpy(&ack_seq, data, sizeof(ack_seq));
    LOG_INFO("Received ACK seq=%u from ", ack_seq);
    LOG_INFO_6ADDR(sender_addr);
    LOG_INFO_("\n");
  }
}

PROCESS_THREAD(udp_client_process, ev, data)
{
  static struct etimer periodic_timer;
  static unsigned seq = 0;
  uip_ipaddr_t dest_ipaddr;

  PROCESS_BEGIN();

  simple_udp_register(&udp_conn, UDP_CLIENT_PORT, NULL,
                      UDP_SERVER_PORT, udp_rx_callback);

  /* Primo invio con jitter iniziale per evitare collisioni sincronizzate */
  etimer_set(&periodic_timer, random_rand() % SEND_INTERVAL);

  while(1) {
    PROCESS_WAIT_EVENT_UNTIL(etimer_expired(&periodic_timer));

    if(NETSTACK_ROUTING.node_is_reachable() &&
       NETSTACK_ROUTING.get_root_ipaddr(&dest_ipaddr)) {
      rpl_report_msg_t msg;
      memset(&msg, 0, sizeof(msg));
      msg.seq = ++seq;

      uip_ipaddr_t *parent_ip = rpl_parent_get_ipaddr(curr_instance.dag.preferred_parent);
      if(parent_ip != NULL) {
        uip_ipaddr_copy(&msg.parent_addr, parent_ip);
        msg.has_parent = 1;
      }

      LOG_INFO("Sending seq=%u to root ", msg.seq);
      LOG_INFO_6ADDR(&dest_ipaddr);
      LOG_INFO_("\n");
      simple_udp_sendto(&udp_conn, &msg, sizeof(msg), &dest_ipaddr);
    } else {
      LOG_INFO("RPL root not reachable yet\n");
    }

    etimer_set(&periodic_timer,
               SEND_INTERVAL - CLOCK_SECOND + (random_rand() % (2 * CLOCK_SECOND)));
  }

  PROCESS_END();
}
