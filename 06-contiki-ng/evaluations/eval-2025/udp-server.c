#include "contiki.h"
#include "net/routing/routing.h"
#include "net/netstack.h"
#include "net/ipv6/simple-udp.h"

#include "sys/log.h"
#include <stdbool.h>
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

static struct simple_udp_connection udp_conn;

static int counter = 0;
static uip_ipaddr_t locker_addr;
static bool locked = false;

static process_event_t lock_acquired;
static process_event_t lock_released;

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
  msg_t msg;

  if(datalen != sizeof(msg)) {
    LOG_INFO("Invalid packet size\n");
    return;
  }
  
  memcpy(&msg, data, sizeof(msg));

  if(msg.command == LOCK_CMD) {
    if(!locked) {
      locked = true;
      uip_ipaddr_copy(&locker_addr, sender_addr);
      LOG_INFO("Lock acquired by ");
      LOG_INFO_6ADDR(sender_addr);
      LOG_INFO_("\n");
      process_post(&udp_server_process, lock_acquired, NULL);
    } else {
      LOG_INFO("Lock already held, ignoring LOCK from ");
      LOG_INFO_6ADDR(sender_addr);
      LOG_INFO_("\n");
    }
  }
  else if(msg.command == WRITE_CMD) {
    if(locked && uip_ipaddr_cmp(&locker_addr, sender_addr)) {
      counter = msg.value;
      locked = false;
      process_post(&udp_server_process, lock_released, NULL);
      LOG_INFO("Write value %d accepted from ", counter);
      LOG_INFO_6ADDR(sender_addr);
      LOG_INFO_(" (lock lifted)\n");
      simple_udp_sendto(&udp_conn, &counter, sizeof(counter), sender_addr);
    }
    else {
      int code_error = -1;
      LOG_INFO("Write refused from ");
      LOG_INFO_6ADDR(sender_addr);
      LOG_INFO_("\n");
      simple_udp_sendto(&udp_conn, &code_error, sizeof(code_error), sender_addr);
    }
  }
  else if(msg.command == READ_CMD) {
    LOG_INFO("Read (%d) requested by ", counter);
    LOG_INFO_6ADDR(sender_addr);
    LOG_INFO_("\n");
    simple_udp_sendto(&udp_conn, &counter, sizeof(counter), sender_addr);
  }
  else {
    LOG_INFO("Command not recognised...\n");
  }
}
/*---------------------------------------------------------------------------*/
PROCESS_THREAD(udp_server_process, ev, data)
{
  static struct etimer lock_timer;

  PROCESS_BEGIN();

  lock_acquired = process_alloc_event();
  lock_released = process_alloc_event();

  /* Initialize DAG root */
  NETSTACK_ROUTING.root_start();

  /* Initialize UDP connection */
  simple_udp_register(&udp_conn, UDP_SERVER_PORT, NULL,
                      UDP_CLIENT_PORT, udp_rx_callback);

  while(1) {
    PROCESS_WAIT_EVENT();
    if(ev == lock_acquired) {
      etimer_set(&lock_timer, CLOCK_SECOND * 5);
    }
    else if(ev == lock_released) {
      etimer_stop(&lock_timer);
    }
    else if(ev == PROCESS_EVENT_TIMER && data == &lock_timer) {
      if(locked) {
        locked = false;
        LOG_INFO("Lock timeout expired (5s), unlocked\n");
      }
    }
  }

  PROCESS_END();
}
/*---------------------------------------------------------------------------*/
