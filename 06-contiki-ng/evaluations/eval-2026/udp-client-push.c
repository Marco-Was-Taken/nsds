#include "contiki.h"
#include "net/routing/routing.h"
#include "random.h"
#include "net/netstack.h"
#include "net/ipv6/simple-udp.h"

#include "sys/log.h"
#define LOG_MODULE "App"
#define LOG_LEVEL LOG_LEVEL_INFO

#define WITH_SERVER_REPLY  1
#define UDP_CLIENT_PORT	8765
#define UDP_SERVER_PORT	5678

static struct simple_udp_connection udp_conn;
static process_event_t success_reply;

#define PUSH 1
#define MAX_REQUEST 4

#define WAIT 0
#define SUCCESS 1

typedef struct{
  int type;
  int data;
} request;

typedef struct{
  int status;
  int data;
} reply;

#define START_INTERVAL		(15 * CLOCK_SECOND)
#define SEND_INTERVAL		  (20 * CLOCK_SECOND)

static request reqs[MAX_REQUEST] = {
  {PUSH, 4},
  {PUSH, 3},
  {PUSH, 2},
  {PUSH, 6}
};
static int size = 0;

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
  if(datalen != sizeof(reply)){
    LOG_ERR("Received a packet of unexpected size...");
    return;
  }

  reply rep;
  memcpy(&rep, data, sizeof(reply));

  if(rep.status == SUCCESS){
    LOG_INFO("Successfull PUSH.\n");
    
    
    process_post(&udp_client_process, success_reply, NULL);
    return;
  }

  LOG_INFO("Unsuccessfull PUSH, waiting for server reply.\n");

}
/*---------------------------------------------------------------------------*/
PROCESS_THREAD(udp_client_process, ev, data)
{
  static struct etimer periodic_timer;
  uip_ipaddr_t dest_ipaddr;

  PROCESS_BEGIN();
  success_reply = process_alloc_event();


  simple_udp_register(&udp_conn, UDP_CLIENT_PORT, NULL,
                      UDP_SERVER_PORT, udp_rx_callback);

  etimer_set(&periodic_timer, random_rand() % SEND_INTERVAL);
  while(1) {
    PROCESS_WAIT_EVENT_UNTIL(etimer_expired(&periodic_timer));

    if(NETSTACK_ROUTING.node_is_reachable() && NETSTACK_ROUTING.get_root_ipaddr(&dest_ipaddr)) {

      LOG_INFO("Sending PUSH number %d with value %d.\n", size, reqs[size].data);

      simple_udp_sendto(&udp_conn, &reqs[size], sizeof(request), &dest_ipaddr);
      size =( size +1) % MAX_REQUEST;
      PROCESS_WAIT_EVENT_UNTIL(ev == success_reply);
    } else {
      LOG_INFO("Not reachable yet\n");
    }

    etimer_set(&periodic_timer, SEND_INTERVAL
      - CLOCK_SECOND + (random_rand() % (2 * CLOCK_SECOND)));
  }

  PROCESS_END();
}
/*---------------------------------------------------------------------------*/
