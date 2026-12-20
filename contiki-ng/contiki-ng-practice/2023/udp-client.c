#include "contiki.h"
#include "net/routing/routing.h"
#include "random.h"
#include "net/netstack.h"
#include "net/ipv6/simple-udp.h"

#include "sys/log.h"
#define LOG_MODULE "App"
#define LOG_LEVEL LOG_LEVEL_INFO

#define WITH_SERVER_REPLY  1
#define UDP_CLIENT_PORT 8765
#define UDP_SERVER_PORT 5678

#define MAX_READINGS  10
#define SEND_INTERVAL (60 * CLOCK_SECOND)
#define FAKE_TEMPS    5

static struct simple_udp_connection udp_conn;

/*---------------------------------------------------------------------------*/
PROCESS(udp_client_process, "UDP client");
AUTOSTART_PROCESSES(&udp_client_process);
/*---------------------------------------------------------------------------*/
static unsigned
get_temperature(void)
{
  static unsigned fake_temps[FAKE_TEMPS] = {30, 25, 20, 15, 10};
  return fake_temps[random_rand() % FAKE_TEMPS];
}
/*---------------------------------------------------------------------------*/
static unsigned
temperature_avg(const unsigned *readings, uint8_t count)
{
  unsigned sum = 0;
  uint8_t i;

  if(count == 0) {
    return 0;
  }

  for(i = 0; i < count; i++) {
    sum += readings[i];
  }

  /* Rounded integer average */
  return (sum + (count / 2)) / count;
}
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
  static struct etimer send_timer;
  static unsigned readings_buffer[MAX_READINGS];
  static uint8_t num_readings = 0;
  static uint8_t next_idx = 0;
  uip_ipaddr_t dest_ipaddr;

  PROCESS_BEGIN();

  /* Initialize UDP connection */
  simple_udp_register(&udp_conn, UDP_CLIENT_PORT, NULL,
                      UDP_SERVER_PORT, udp_rx_callback);

  /* Short initial stagger so clients do not transmit simultaneously */
  etimer_set(&send_timer, 15 * CLOCK_SECOND + (random_rand() % (5 * CLOCK_SECOND)));

  while(1) {
    PROCESS_WAIT_EVENT_UNTIL(etimer_expired(&send_timer));

    if(NETSTACK_ROUTING.node_is_reachable() &&
       NETSTACK_ROUTING.get_root_ipaddr(&dest_ipaddr)) {
      if(num_readings > 0) {
        unsigned avg_temp = temperature_avg(readings_buffer, num_readings);
        LOG_INFO("Reconnected: sending average %u of %u batched readings to ",
                 avg_temp, num_readings);
        LOG_INFO_6ADDR(&dest_ipaddr);
        LOG_INFO_("\n");
        simple_udp_sendto(&udp_conn, &avg_temp, sizeof(avg_temp), &dest_ipaddr);
        num_readings = 0;
        next_idx = 0;
      } else {
        unsigned current_temp = get_temperature();
        LOG_INFO("Sending temperature reading %u to ", current_temp);
        LOG_INFO_6ADDR(&dest_ipaddr);
        LOG_INFO_("\n");
        simple_udp_sendto(&udp_conn, &current_temp, sizeof(current_temp), &dest_ipaddr);
      }
    } else {
      unsigned temp = get_temperature();
      readings_buffer[next_idx] = temp;
      next_idx = (next_idx + 1) % MAX_READINGS;
      if(num_readings < MAX_READINGS) {
        num_readings++;
      }
      LOG_INFO("Server unreachable: buffered reading %u (%u/%u)\n",
               temp, num_readings, MAX_READINGS);
    }

    /* Next transmission in ~1 minute with small jitter */
    etimer_set(&send_timer, SEND_INTERVAL
               - CLOCK_SECOND + (random_rand() % (2 * CLOCK_SECOND)));
  }

  PROCESS_END();
}
/*---------------------------------------------------------------------------*/
