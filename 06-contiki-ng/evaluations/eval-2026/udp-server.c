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

static int buffer = 0;
static bool full = false;

static uip_ipaddr_t wait_client;
static bool has_pending = false;
static int pending_data;

#define PULL 0
#define PUSH 1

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
  if(datalen != sizeof(request)){
    LOG_ERR("Received a packet of unexpected size...");
    return;
  }

  request rec;
  memcpy(&rec, data, sizeof(request));
  reply rep;

  if(rec.type != PULL && rec.type != PUSH){
      LOG_ERR("Received a wrong request type...");
      return;
  }

  if(full && rec.type == PUSH){
    LOG_INFO("Received PUSH from");
    LOG_INFO_6ADDR(sender_addr);
    LOG_INFO_("\n");

    rep.data = buffer;
    rep.status = WAIT; 
    uip_ipaddr_copy(&wait_client,sender_addr);

    has_pending = true;
    pending_data = rec.data;
    simple_udp_sendto(&udp_conn, &rep, sizeof(rep), sender_addr);
  }
  else if(!full && rec.type == PULL){
      LOG_INFO("Received PULL from");
      LOG_INFO_6ADDR(sender_addr);
      LOG_INFO_("\n");
      rep.data = buffer;
      rep.status = WAIT; 
      uip_ipaddr_copy(&wait_client,sender_addr);
      has_pending = true;

      simple_udp_sendto(&udp_conn, &rep, sizeof(rep), sender_addr);
  }
  else if(!full && rec.type == PUSH){
    LOG_INFO("Received PUSH from");
    LOG_INFO_6ADDR(sender_addr);
    LOG_INFO_("\n");

    full = true;
    buffer = rec.data;

    rep.status = SUCCESS;
    rep.data = buffer;

    simple_udp_sendto(&udp_conn, &rep, sizeof(rep), sender_addr);

    if(has_pending){
      has_pending = false;
      full = false;
      simple_udp_sendto(&udp_conn, &rep, sizeof(rep), &wait_client);
    }
  }
  else if(full && rec.type == PULL){
  LOG_INFO("Received PULL from");
  LOG_INFO_6ADDR(sender_addr);
  LOG_INFO_("\n");

  full = false;

  rep.status = SUCCESS;
  rep.data = buffer;

  simple_udp_sendto(&udp_conn, &rep, sizeof(rep), sender_addr);

  if(has_pending){
    full = true;
    buffer = pending_data;
    has_pending = false;
    rep.data = pending_data;
    simple_udp_sendto(&udp_conn, &rep, sizeof(rep), &wait_client);
  }
  }

}
/*---------------------------------------------------------------------------*/
PROCESS_THREAD(udp_server_process, ev, data)
{
  PROCESS_BEGIN();

  NETSTACK_ROUTING.root_start();

  simple_udp_register(&udp_conn, UDP_SERVER_PORT, NULL,
                      UDP_CLIENT_PORT, udp_rx_callback);
  
  PROCESS_END();
}
/*---------------------------------------------------------------------------*/
