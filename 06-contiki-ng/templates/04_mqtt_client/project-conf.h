#ifndef PROJECT_CONF_H_
#define PROJECT_CONF_H_

/* Obbligatorio per MQTT (gira sopra TCP) */
#define UIP_CONF_TCP 1

/* Broker Mosquitto locale sulla VM / host Border Router */
#define MQTT_TEMPLATE_BROKER_IP    "fd00::1"
#define MQTT_TEMPLATE_BROKER_PORT  1883
#define MQTT_TEMPLATE_PUB_TOPIC    "iot/nsds/telemetry"
#define MQTT_TEMPLATE_SUB_TOPIC    "iot/nsds/commands"

#endif /* PROJECT_CONF_H_ */
