#include "contiki.h"
#include "net/routing/routing.h"
#include "net/routing/rpl-lite/rpl.h"
#include "random.h"
#include "net/netstack.h"
#include "net/ipv6/simple-udp.h"
#include "sys/node-id.h"

#include "sys/log.h"
#define LOG_MODULE "App"
#define LOG_LEVEL LOG_LEVEL_INFO

#define UDP_CLIENT_PORT 8765
#define UDP_SERVER_PORT 5678

#define STEP_INTERVAL (4 * CLOCK_SECOND)

typedef enum {
  OP_LOCK = 1,
  OP_WRITE = 2,
  OP_READ = 3
} op_type_t;

typedef struct __attribute__((packed)) {
  uint8_t op;
  int32_t value;
} request_msg_t;

typedef struct __attribute__((packed)) {
  uint8_t op;
  uint8_t status; /* 0 = OK, non-zero = error */
  int32_t value;
} response_msg_t;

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
  (void)sender_port;
  (void)receiver_addr;
  (void)receiver_port;
  (void)sender_addr;
  (void)data;
  (void)datalen;

  /*
   * TODO (Eval 2025 - Network Data Structure):
   * Decode response_msg_t and log read value / write confirmation / error code.
   */
  LOG_INFO("Received response (%u bytes) from server\n", datalen);
}
/*---------------------------------------------------------------------------*/
PROCESS_THREAD(udp_client_process, ev, data)
{
  static struct etimer step_timer;
  static uint8_t step = 0;
  uip_ipaddr_t dest_ipaddr;

  PROCESS_BEGIN();

  /* Initialize UDP connection */
  simple_udp_register(&udp_conn, UDP_CLIENT_PORT, NULL,
                      UDP_SERVER_PORT, udp_rx_callback);

  etimer_set(&step_timer, 10 * CLOCK_SECOND + (node_id * CLOCK_SECOND));
  while(1) {
    PROCESS_WAIT_EVENT_UNTIL(etimer_expired(&step_timer));

    if(NETSTACK_ROUTING.node_is_reachable() &&
       NETSTACK_ROUTING.get_root_ipaddr(&dest_ipaddr)) {
      /*
       * TODO (Eval 2025 - Network Data Structure):
       * Implement two different predetermined test sequences based on node_id
       * (e.g. node_id == 2 vs node_id == 3) covering:
       *  - write without lock (expects error)
       *  - lock + write (succeeds and lifts lock)
       *  - lock + concurrent lock from other client (ignored)
       *  - lock timeout after 5 seconds (then write fails with error)
       *  - read regardless of lock state
       */
      request_msg_t req = { .op = OP_READ, .value = 0 };
      LOG_INFO("Client node_id=%u step=%u -> sending op=%u to ",
               node_id, step, req.op);
      LOG_INFO_6ADDR(&dest_ipaddr);
      LOG_INFO_("\n");
      simple_udp_sendto(&udp_conn, &req, sizeof(req), &dest_ipaddr);
      step++;
    } else {
      LOG_INFO("Not reachable yet\n");
    }

    etimer_set(&step_timer, STEP_INTERVAL);
  }

  PROCESS_END();
}
/*---------------------------------------------------------------------------*/
