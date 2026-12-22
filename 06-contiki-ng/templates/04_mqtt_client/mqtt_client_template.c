#include "contiki.h"
#include "mqtt.h"
#include "net/ipv6/uip.h"
#include "net/ipv6/uip-ds6.h"
#include "net/linkaddr.h"
#include "sys/etimer.h"
#include "sys/log.h"

#include <stdio.h>
#include <string.h>

#define LOG_MODULE "MQTT-Tpl"
#define LOG_LEVEL LOG_LEVEL_INFO

/* Dimensione massima segmento TCP e buffer applicazione */
#define MAX_TCP_SEGMENT_SIZE 32
#define APP_BUFFER_SIZE      256
#define CLIENT_ID_LEN        32

#define STATE_MACHINE_PERIODIC (CLOCK_SECOND >> 1)
#define PUBLISH_INTERVAL       (15 * CLOCK_SECOND)
#define RECONNECT_INTERVAL     (3 * CLOCK_SECOND)
#define DEFAULT_KEEP_ALIVE     60

enum {
  STATE_INIT = 0,
  STATE_REGISTERED,
  STATE_CONNECTING,
  STATE_CONNECTED,
  STATE_PUBLISHING,
  STATE_DISCONNECTED
};

static uint8_t state = STATE_INIT;
static struct mqtt_connection conn;
static struct etimer periodic_timer;

static char client_id[CLIENT_ID_LEN];
static char broker_ip[] = MQTT_TEMPLATE_BROKER_IP;
static char pub_topic[] = MQTT_TEMPLATE_PUB_TOPIC;
static char sub_topic[] = MQTT_TEMPLATE_SUB_TOPIC;
static char app_buffer[APP_BUFFER_SIZE];
static unsigned seq_nr = 0;

PROCESS(mqtt_client_template_process, "MQTT Client Template");
AUTOSTART_PROCESSES(&mqtt_client_template_process);

static void
build_client_id(void)
{
  snprintf(client_id, sizeof(client_id), "nsds-%02x%02x%02x%02x",
           linkaddr_node_addr.u8[0], linkaddr_node_addr.u8[1],
           linkaddr_node_addr.u8[6], linkaddr_node_addr.u8[7]);
}

static void
mqtt_event_handler(struct mqtt_connection *m, mqtt_event_t event, void *data)
{
  (void)m;

  switch(event) {
  case MQTT_EVENT_CONNECTED:
    LOG_INFO("Connected to MQTT broker %s:%u\n", broker_ip, MQTT_TEMPLATE_BROKER_PORT);
    state = STATE_CONNECTED;
    process_poll(&mqtt_client_template_process);
    break;

  case MQTT_EVENT_DISCONNECTED:
    LOG_WARN("Disconnected from MQTT broker (reason %u)\n",
             data != NULL ? *((mqtt_event_t *)data) : 0);
    state = STATE_DISCONNECTED;
    process_poll(&mqtt_client_template_process);
    break;

  case MQTT_EVENT_PUBLISH: {
    struct mqtt_message *msg = (struct mqtt_message *)data;
    if(msg->first_chunk) {
      msg->first_chunk = 0;
      LOG_INFO("Rx PUBLISH on '%s' (%u bytes): ", msg->topic, msg->payload_length);
    }
    if(msg->payload_chunk_length > 0) {
      printf("%.*s", msg->payload_chunk_length, (const char *)msg->payload_chunk);
    }
    if(msg->payload_left == 0) {
      printf("\n");
    }
    break;
  }

  case MQTT_EVENT_SUBACK:
    LOG_INFO("Subscribed successfully to '%s'\n", sub_topic);
    break;

  case MQTT_EVENT_PUBACK:
    LOG_INFO("PUBACK received (QoS 1)\n");
    break;

  default:
    LOG_DBG("Unhandled MQTT event: %d\n", event);
    break;
  }
}

/* Funzione separata da PROCESS_THREAD: qui si può usare switch() in sicurezza! */
static void
run_state_machine(void)
{
  switch(state) {
  case STATE_INIT:
    build_client_id();
    mqtt_register(&conn, &mqtt_client_template_process, client_id,
                  mqtt_event_handler, MAX_TCP_SEGMENT_SIZE);
    conn.auto_reconnect = 0;
    state = STATE_REGISTERED;
    LOG_INFO("Registered MQTT client '%s'\n", client_id);
    /* fall through */

  case STATE_REGISTERED:
    if(uip_ds6_get_global(ADDR_PREFERRED) != NULL) {
      LOG_INFO("Global IPv6 ready, connecting to %s...\n", broker_ip);
      mqtt_connect(&conn, broker_ip, MQTT_TEMPLATE_BROKER_PORT, DEFAULT_KEEP_ALIVE);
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
      seq_nr++;
      int len = snprintf(app_buffer, sizeof(app_buffer),
                         "{\"client\":\"%s\",\"seq\":%u,\"uptime\":%lu}",
                         client_id, seq_nr, (unsigned long)clock_seconds());
      if(len > 0 && len < (int)sizeof(app_buffer)) {
        mqtt_publish(&conn, NULL, pub_topic, (uint8_t *)app_buffer,
                     (uint32_t)len, MQTT_QOS_LEVEL_0, MQTT_RETAIN_OFF);
        LOG_INFO("Published to '%s': %s\n", pub_topic, app_buffer);
      }
    }
    etimer_set(&periodic_timer, PUBLISH_INTERVAL);
    break;

  case STATE_DISCONNECTED:
    mqtt_disconnect(&conn);
    state = STATE_REGISTERED;
    etimer_set(&periodic_timer, RECONNECT_INTERVAL);
    break;

  default:
    etimer_set(&periodic_timer, STATE_MACHINE_PERIODIC);
    break;
  }
}

PROCESS_THREAD(mqtt_client_template_process, ev, data)
{
  PROCESS_BEGIN();

  etimer_set(&periodic_timer, 0);

  while(1) {
    PROCESS_YIELD();

    if((ev == PROCESS_EVENT_TIMER && data == &periodic_timer) ||
       ev == PROCESS_EVENT_POLL) {
      run_state_machine();
    }
  }

  PROCESS_END();
}
