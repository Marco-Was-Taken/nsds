#include "contiki.h"
#include "net/routing/routing.h"
#include "random.h"
#include "net/netstack.h"
#include "net/ipv6/simple-udp.h"
#include "sys/node-id.h"

#include "sys/log.h"
#include <string.h>
#define LOG_MODULE "App"
#define LOG_LEVEL LOG_LEVEL_INFO

#define WITH_SERVER_REPLY  1
#define UDP_CLIENT_PORT	8765
#define UDP_SERVER_PORT	5678

#define LOCK_CMD 0
#define WRITE_CMD 1
#define READ_CMD 2

typedef struct {
  int command;
  int value;
} msg_t;

typedef struct {
  int command;
  int value;
  int delay_sec;
} step_t;

#define COMMAND_SIZE_C1 8
static const step_t commands_c1[COMMAND_SIZE_C1] = {
  { READ_CMD,  0,  2 }, /* initial read */
  { WRITE_CMD, 10, 2 }, /* write without lock -> error */
  { LOCK_CMD,  0,  2 }, /* lock (while c2 holds it -> ignored) */
  { WRITE_CMD, 10, 2 }, /* write without lock -> error */
  { LOCK_CMD,  0,  2 }, /* acquire lock */
  { WRITE_CMD, 10, 2 }, /* valid write(10) -> succeeds & lifts lock */
  { LOCK_CMD,  0,  7 }, /* acquire lock, wait 7s (> 5s timeout) */
  { WRITE_CMD, 20, 4 }, /* write after 5s timeout -> error */
};

#define COMMAND_SIZE_C2 6
static const step_t commands_c2[COMMAND_SIZE_C2] = {
  { READ_CMD,  0,  2 }, /* initial read */
  { LOCK_CMD,  0,  2 }, /* acquire lock */
  { WRITE_CMD, 42, 2 }, /* valid write(42) -> succeeds & lifts lock */
  { READ_CMD,  0,  2 }, /* read 42 */
  { WRITE_CMD, 99, 2 }, /* write while c1 holds lock -> error */
  { READ_CMD,  0,  4 }, /* read while locked -> succeeds */
};

static struct simple_udp_connection udp_conn;

#define START_INTERVAL_C1 (15 * CLOCK_SECOND)
#define START_INTERVAL_C2 (16 * CLOCK_SECOND)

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
  int count;

  if(datalen != sizeof(count)) {
    return;
  }
  memcpy(&count, data, sizeof(count));

  if(count == -1) {
    LOG_INFO("Write error (-1): lock not held\n");
  }
  else {
    LOG_INFO("Value received: %d\n", count);
  }
}
/*---------------------------------------------------------------------------*/
PROCESS_THREAD(udp_client_process, ev, data)
{
  static struct etimer periodic_timer;
  static int step_idx = 0;
  static const step_t *commands;
  static int num_commands;
  uip_ipaddr_t dest_ipaddr;
  msg_t msg;

  PROCESS_BEGIN();

  simple_udp_register(&udp_conn, UDP_CLIENT_PORT, NULL,
                      UDP_SERVER_PORT, udp_rx_callback);

  if(node_id == 2) {
    commands = commands_c1;
    num_commands = COMMAND_SIZE_C1;
    etimer_set(&periodic_timer, START_INTERVAL_C1);
  } else {
    commands = commands_c2;
    num_commands = COMMAND_SIZE_C2;
    etimer_set(&periodic_timer, START_INTERVAL_C2);
  }

  while(1) {
    PROCESS_WAIT_EVENT_UNTIL(etimer_expired(&periodic_timer));

    if(NETSTACK_ROUTING.node_is_reachable() &&
       NETSTACK_ROUTING.get_root_ipaddr(&dest_ipaddr)) {
      msg.command = commands[step_idx].command;
      msg.value = commands[step_idx].value;

      if(msg.command == LOCK_CMD) {
        LOG_INFO("Sending LOCK\n");
      } else if(msg.command == WRITE_CMD) {
        LOG_INFO("Sending WRITE(%d)\n", msg.value);
      } else if(msg.command == READ_CMD) {
        LOG_INFO("Sending READ\n");
      }

      simple_udp_sendto(&udp_conn, &msg, sizeof(msg), &dest_ipaddr);

      etimer_set(&periodic_timer, commands[step_idx].delay_sec * CLOCK_SECOND);
      step_idx = (step_idx + 1) % num_commands;
    } else {
      LOG_INFO("Not reachable yet\n");
      etimer_set(&periodic_timer, 2 * CLOCK_SECOND);
    }
  }

  PROCESS_END();
}
/*---------------------------------------------------------------------------*/
