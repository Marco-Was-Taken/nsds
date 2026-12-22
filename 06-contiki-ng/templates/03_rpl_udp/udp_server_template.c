#include "contiki.h"
#include "net/routing/routing.h"
#include "net/netstack.h"
#include "net/ipv6/simple-udp.h"
#include "sys/log.h"

#define LOG_MODULE "RPL-Server"
#define LOG_LEVEL LOG_LEVEL_INFO

#define UDP_CLIENT_PORT 8765
#define UDP_SERVER_PORT 5678
#define WITH_SERVER_REPLY 1

static struct simple_udp_connection udp_conn;

typedef struct {
  unsigned seq;
  uip_ipaddr_t parent_addr;
  uint8_t has_parent;
} rpl_report_msg_t;

PROCESS(udp_server_process, "UDP Server (DODAG Root)");
AUTOSTART_PROCESSES(&udp_server_process);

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

  if(datalen != sizeof(rpl_report_msg_t)) {
    LOG_WARN("Unexpected packet size: %u\n", datalen);
    return;
  }

  rpl_report_msg_t msg;
  memcpy(&msg, data, sizeof(msg));

  LOG_INFO("Rx seq=%u from ", msg.seq);
  LOG_INFO_6ADDR(sender_addr);
  if(msg.has_parent) {
    LOG_INFO_(" (parent: ");
    LOG_INFO_6ADDR(&msg.parent_addr);
    LOG_INFO_(")\n");
  } else {
    LOG_INFO_(" (no parent yet)\n");
  }

#if WITH_SERVER_REPLY
  simple_udp_sendto(&udp_conn, &msg.seq, sizeof(msg.seq), sender_addr);
#endif
}

PROCESS_THREAD(udp_server_process, ev, data)
{
  PROCESS_BEGIN();

  /* Avvia questo nodo come root del DODAG RPL */
  NETSTACK_ROUTING.root_start();

  /* Registra il socket UDP in ascolto (remote_addr = NULL -> accetta da chiunque) */
  simple_udp_register(&udp_conn, UDP_SERVER_PORT, NULL,
                      UDP_CLIENT_PORT, udp_rx_callback);

  LOG_INFO("DODAG root started, listening on UDP port %u\n", UDP_SERVER_PORT);

  PROCESS_END();
}
