#include "contiki.h"
#include "net/routing/routing.h"
#include "net/netstack.h"
#include "net/ipv6/simple-udp.h"
#include "sys/ctimer.h"

#include "sys/log.h"
#define LOG_MODULE "App"
#define LOG_LEVEL LOG_LEVEL_INFO

#define UDP_CLIENT_PORT 8765
#define UDP_SERVER_PORT 5678

#define LOCK_TIMEOUT    (5 * CLOCK_SECOND)

typedef enum {
  OP_LOCK = 1,
  OP_WRITE = 2,
  OP_READ = 3
} op_type_t;

typedef enum {
  STATUS_OK = 0,
  STATUS_ERR_NO_LOCK = 1
} op_status_t;

typedef struct __attribute__((packed)) {
  uint8_t op;
  int32_t value;
} request_msg_t;

typedef struct __attribute__((packed)) {
  uint8_t op;
  uint8_t status;
  int32_t value;
} response_msg_t;

static struct simple_udp_connection udp_conn;
static int data_value = 0;

/*
 * TODO (Eval 2025 - Network Data Structure):
 * Add lock state:
 *   static uint8_t is_locked = 0;
 *   static uip_ipaddr_t lock_owner;
 *   static struct ctimer lock_timer;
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
  (void)c;
  (void)sender_port;
  (void)receiver_addr;
  (void)receiver_port;

  if(datalen != sizeof(request_msg_t)) {
    LOG_WARN("Unexpected request size: %u\n", datalen);
    return;
  }

  request_msg_t req;
  memcpy(&req, data, sizeof(req));

  /*
   * TODO (Eval 2025 - Network Data Structure):
   * Handle req.op:
   *  - OP_LOCK: if unlocked, acquire lock for sender_addr (uip_ipaddr_copy) and
   *    start 5s ctimer; if already locked, do nothing.
   *  - OP_WRITE: if locked AND uip_ipaddr_cmp(&lock_owner, sender_addr), update
   *    data_value = req.value, lift lock, ctimer_stop(&lock_timer), reply STATUS_OK;
   *    otherwise refuse and reply STATUS_ERR_NO_LOCK.
   *  - OP_READ: always allowed regardless of lock state, reply STATUS_OK + data_value.
   */
  LOG_INFO("Received op=%u value=%ld from ", req.op, (long)req.value);
  LOG_INFO_6ADDR(sender_addr);
  LOG_INFO_("\n");

  response_msg_t resp = {
    .op = req.op,
    .status = STATUS_OK,
    .value = data_value
  };
  simple_udp_sendto(&udp_conn, &resp, sizeof(resp), sender_addr);
}
/*---------------------------------------------------------------------------*/
PROCESS_THREAD(udp_server_process, ev, data)
{
  PROCESS_BEGIN();

  /* Initialize DAG root */
  NETSTACK_ROUTING.root_start();

  /* Initialize UDP connection */
  simple_udp_register(&udp_conn, UDP_SERVER_PORT, NULL,
                      UDP_CLIENT_PORT, udp_rx_callback);

  PROCESS_END();
}
/*---------------------------------------------------------------------------*/
