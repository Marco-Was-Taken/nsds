#include "contiki.h"
#include "mqtt.h"
#include "lib/random.h"
#include "net/ipv6/uip.h"
#include "net/ipv6/uip-ds6.h"
#include "net/linkaddr.h"
#include "sys/etimer.h"
#include "sys/log.h"

#include <stdio.h>
#include <string.h>

#define LOG_MODULE "MQTT-Rand"
#define LOG_LEVEL LOG_LEVEL_INFO

#define BROKER_PORT            1883
#define MAX_TCP_SEGMENT_SIZE   32
#define BUFFER_SIZE            64
#define APP_BUFFER_SIZE        256

#define STATE_MACHINE_PERIODIC (CLOCK_SECOND >> 1)
#define PUBLISH_INTERVAL       (15 * CLOCK_SECOND)
#define RECONNECT_INTERVAL     (3 * CLOCK_SECOND)
#define DEFAULT_KEEP_ALIVE     60

enum {
  STATE_INIT = 0,
  STATE_WAIT_NET,
  STATE_CONNECTING,
  STATE_CONNECTED,
  STATE_PUBLISHING,
  STATE_DISCONNECTED
};

static uint8_t state = STATE_INIT;
static struct mqtt_connection conn;
static struct etimer periodic_timer;

static char broker_ip[] = MQTT_DEMO_BROKER_IP_ADDR;
static char sub_topic[] = MQTT_DEMO_SUB_TOPIC;
static char pub_topic[BUFFER_SIZE];
static char client_id[BUFFER_SIZE];
static char app_buffer[APP_BUFFER_SIZE];
static uint16_t seq_nr = 0;

PROCESS(mqtt_random_process, "MQTT Random Topic");
AUTOSTART_PROCESSES(&mqtt_random_process);

static void
mqtt_event(struct mqtt_connection *m, mqtt_event_t event, void *data)
{
  (void)m;

  switch(event) {
  case MQTT_EVENT_CONNECTED:
    LOG_INFO("Connected to MQTT broker %s:%u\n", broker_ip, BROKER_PORT);
    state = STATE_CONNECTED;
    break;

  case MQTT_EVENT_DISCONNECTED:
  case MQTT_EVENT_CONNECTION_REFUSED_ERROR:
    LOG_WARN("Disconnected from MQTT broker\n");
    state = STATE_DISCONNECTED;
    break;

  case MQTT_EVENT_SUBACK:
    LOG_INFO("Subscribed to '%s'\n", sub_topic);
    break;

  case MQTT_EVENT_PUBLISH: {
    struct mqtt_message *msg = (struct mqtt_message *)data;
    LOG_INFO("Received on '%s': %.*s\n",
             msg->topic, msg->payload_chunk_length, (const char *)msg->payload_chunk);
    break;
  }

  default:
    break;
  }
}

static void
publish_random(void)
{
  unsigned short r = random_rand();
  int len;

  seq_nr++;

  if((r % 2) == 0) {
    snprintf(pub_topic, sizeof(pub_topic), "%s", MQTT_DEMO_PUBLISH_TOPIC_A);
    len = snprintf(app_buffer, sizeof(app_buffer),
                   "{\"client\":\"%s\",\"seq\":%u,\"temp\":%d}",
                   client_id, seq_nr, NATIVE_TEMPERATURE);
  } else {
    snprintf(pub_topic, sizeof(pub_topic), "%s", MQTT_DEMO_PUBLISH_TOPIC_B);
    len = snprintf(app_buffer, sizeof(app_buffer),
                   "{\"client\":\"%s\",\"seq\":%u,\"uptime\":%lu,\"rand\":%u}",
                   client_id, seq_nr, (unsigned long)clock_seconds(), r);
  }

  if(len > 0 && len < (int)sizeof(app_buffer)) {
    mqtt_publish(&conn, NULL, pub_topic, (uint8_t *)app_buffer,
                 (uint32_t)len, MQTT_QOS_LEVEL_0, MQTT_RETAIN_OFF);
    LOG_INFO("Published on '%s': %s\n", pub_topic, app_buffer);
  }
}

static void
state_machine(void)
{
  switch(state) {
  case STATE_INIT:
    snprintf(client_id, sizeof(client_id), "mote-%02x%02x",
             linkaddr_node_addr.u8[6], linkaddr_node_addr.u8[7]);
    mqtt_register(&conn, &mqtt_random_process, client_id,
                  mqtt_event, MAX_TCP_SEGMENT_SIZE);
    conn.auto_reconnect = 0;
    state = STATE_WAIT_NET;
    etimer_set(&periodic_timer, STATE_MACHINE_PERIODIC);
    break;

  case STATE_WAIT_NET:
    if(uip_ds6_get_global(ADDR_PREFERRED) != NULL) {
      LOG_INFO("Network ready, connecting to %s...\n", broker_ip);
      mqtt_connect(&conn, broker_ip, BROKER_PORT, DEFAULT_KEEP_ALIVE);
      state = STATE_CONNECTING;
    }
    etimer_set(&periodic_timer, STATE_MACHINE_PERIODIC);
    break;

  case STATE_CONNECTING:
    etimer_set(&periodic_timer, STATE_MACHINE_PERIODIC);
    break;

  case STATE_CONNECTED:
    if(mqtt_ready(&conn) && conn.out_buffer_sent) {
      mqtt_subscribe(&conn, NULL, sub_topic, MQTT_QOS_LEVEL_0);
      state = STATE_PUBLISHING;
      etimer_set(&periodic_timer, PUBLISH_INTERVAL);
    } else {
      etimer_set(&periodic_timer, STATE_MACHINE_PERIODIC);
    }
    break;

  case STATE_PUBLISHING:
    if(mqtt_ready(&conn) && conn.out_buffer_sent) {
      publish_random();
    }
    etimer_set(&periodic_timer, PUBLISH_INTERVAL);
    break;

  case STATE_DISCONNECTED:
    mqtt_disconnect(&conn);
    state = STATE_WAIT_NET;
    etimer_set(&periodic_timer, RECONNECT_INTERVAL);
    break;

  default:
    etimer_set(&periodic_timer, STATE_MACHINE_PERIODIC);
    break;
  }
}

PROCESS_THREAD(mqtt_random_process, ev, data)
{
  PROCESS_BEGIN();

  random_init((unsigned short)(clock_time() ^ linkaddr_node_addr.u8[7]));
  etimer_set(&periodic_timer, 0);

  while(1) {
    PROCESS_WAIT_EVENT_UNTIL(ev == PROCESS_EVENT_TIMER && data == &periodic_timer);
    state_machine();
  }

  PROCESS_END();
}
