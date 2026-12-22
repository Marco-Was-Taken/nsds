#include "contiki.h"
#include "net/routing/routing.h"
#include "net/netstack.h"
#include "net/ipv6/simple-udp.h"

#include "sys/log.h"
#define LOG_MODULE "App"
#define LOG_LEVEL LOG_LEVEL_INFO

#define WITH_SERVER_REPLY  1
#define UDP_CLIENT_PORT	8765
#define UDP_SERVER_PORT	5678

static struct simple_udp_connection udp_conn;

#define MAX_STORED_NODES 20
#define MAX_VALIDITY_SECONDS 180
#define UPDATE_LOOKUP_SECONDS 60

typedef struct{
  uip_ipaddr_t node;
  uip_ipaddr_t parent;
  bool is_valid;
  int timer;
} stored_entry;

static stored_entry store [MAX_STORED_NODES];
static int size = 0;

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
  if(data == NULL) return;

  uip_ipaddr_t parent = *(uip_ipaddr_t *) data;

  LOG_INFO("Received request by ");
  LOG_INFO_6ADDR(sender_addr);
  LOG_INFO_("\n");

  int free_position = -1;

  for(int i = 0; i < size; i++){
    if(uip_ipaddr_cmp(sender_addr,&store[i].node) && store[i].is_valid){  
      store[i].timer = MAX_VALIDITY_SECONDS;
      if(!uip_ipaddr_cmp(&parent,&store[i].parent)){
        uip_ipaddr_copy(&store[i].parent,&parent);
      }

      LOG_INFO("Updated state of ");
      LOG_INFO_6ADDR(sender_addr);
      LOG_INFO_("\n");
      return;
    }
    else if(free_position < 0 && !store[i].is_valid){
      free_position = i;
    }
  }

  if(free_position < 0){
    if(size < MAX_STORED_NODES){
      free_position = size;
      size++;
    }
    else {
      LOG_INFO("The store is full.\n");
      return;
    }
  }

  uip_ipaddr_copy(&store[free_position].node,sender_addr);
  uip_ipaddr_copy(&store[free_position].parent,&parent);
  store[free_position].is_valid = true;
  store[free_position].timer = MAX_VALIDITY_SECONDS;

}
/*---------------------------------------------------------------------------*/
PROCESS_THREAD(udp_server_process, ev, data)
{
  static struct etimer update_store_timer;

  PROCESS_BEGIN();

  NETSTACK_ROUTING.root_start();

  simple_udp_register(&udp_conn, UDP_SERVER_PORT, NULL,
                      UDP_CLIENT_PORT, udp_rx_callback);

  etimer_set(&update_store_timer, UPDATE_LOOKUP_SECONDS * CLOCK_SECOND);

  while(1) {
    PROCESS_WAIT_EVENT_UNTIL(etimer_expired(&update_store_timer));

    LOG_INFO("List of active nodes: \n");

    for(int i = 0; i < size ; i++){
      if(store[i].is_valid){
          store[i].timer -= UPDATE_LOOKUP_SECONDS;
          if(store[i].timer < 0){
            store[i].is_valid = false;
            continue;
          }

          LOG_INFO("[Node ");
          LOG_INFO_6ADDR(&store[i].node);
          LOG_INFO_("] -> parent: ");
          LOG_INFO_6ADDR(&store[i].parent);
          LOG_INFO_("\n");
      }
    }

    etimer_reset(&update_store_timer);
  }

  PROCESS_END();
}
/*---------------------------------------------------------------------------*/
