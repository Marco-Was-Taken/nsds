/*
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 * 3. Neither the name of the Institute nor the names of its contributors
 *    may be used to endorse or promote products derived from this software
 *    without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE INSTITUTE AND CONTRIBUTORS ``AS IS'' AND
 * ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
 * ARE DISCLAIMED.  IN NO EVENT SHALL THE INSTITUTE OR CONTRIBUTORS BE LIABLE
 * FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
 * DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS
 * OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION)
 * HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT
 * LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY
 * OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF
 * SUCH DAMAGE.
 *
 * This file is part of the Contiki operating system.
 *
 */

#include "contiki.h"
#include "net/routing/routing.h"
#include "net/netstack.h"
#include "net/ipv6/simple-udp.h"
#include "sys/clock.h"

#include "sys/log.h"
#include <stdbool.h>
#include <string.h>

#define LOG_MODULE "App"
#define LOG_LEVEL LOG_LEVEL_INFO

#define UDP_CLIENT_PORT        8765
#define UDP_SERVER_PORT        5678

#define MAX_NODES_TOPOLOGY     20
#define MONITOR_PRINT_INTERVAL (60 * CLOCK_SECOND)
#define CLIENT_TIMEOUT_SECONDS 180UL /* 3 consecutive minutes */

typedef struct {
  bool active;
  uip_ipaddr_t client_addr;
  uip_ipaddr_t parent_addr;
  unsigned long last_seen_sec;
} monitor_entry_t;

static struct simple_udp_connection udp_conn;
static monitor_entry_t topology_table[MAX_NODES_TOPOLOGY];
static uint8_t active_clients = 0;

/*---------------------------------------------------------------------------*/
PROCESS(udp_server_process, "UDP server / RPL Monitor");
AUTOSTART_PROCESSES(&udp_server_process);
/*---------------------------------------------------------------------------*/
static int find_client_index(const uip_ipaddr_t *client_addr)
{
  uint8_t i;

  for(i = 0; i < MAX_NODES_TOPOLOGY; i++) {
    if(topology_table[i].active &&
       uip_ipaddr_cmp(&topology_table[i].client_addr, client_addr)) {
      return i;
    }
  }
  return -1;
}
/*---------------------------------------------------------------------------*/
static int find_free_slot(void)
{
  uint8_t i;

  for(i = 0; i < MAX_NODES_TOPOLOGY; i++) {
    if(!topology_table[i].active) {
      return i;
    }
  }
  return -1;
}
/*---------------------------------------------------------------------------*/
static void prune_stale_clients(unsigned long now_sec)
{
  uint8_t i;

  for(i = 0; i < MAX_NODES_TOPOLOGY; i++) {
    if(topology_table[i].active &&
       (now_sec - topology_table[i].last_seen_sec) >= CLIENT_TIMEOUT_SECONDS) {
      LOG_INFO("Removing inactive client ");
      LOG_INFO_6ADDR(&topology_table[i].client_addr);
      LOG_INFO_(" (last parent: ");
      LOG_INFO_6ADDR(&topology_table[i].parent_addr);
      LOG_INFO_(", silent for %lu s)\n",
                now_sec - topology_table[i].last_seen_sec);
      topology_table[i].active = false;
      if(active_clients > 0) {
        active_clients--;
      }
    }
  }
}
/*---------------------------------------------------------------------------*/
static void
print_topology(unsigned long now_sec)
{
  uint8_t i;

  LOG_INFO("========== RPL Monitor Snapshot (t=%lu s, clients=%u) ==========\n",
           now_sec, active_clients);

  if(active_clients == 0) {
    LOG_INFO("  (no active clients reported)\n");
  } else {
    for(i = 0; i < MAX_NODES_TOPOLOGY; i++) {
      if(topology_table[i].active) {
        LOG_INFO("  Client ");
        LOG_INFO_6ADDR(&topology_table[i].client_addr);
        LOG_INFO_(" -> Parent ");
        LOG_INFO_6ADDR(&topology_table[i].parent_addr);
        LOG_INFO_(" (seen %lu s ago)\n",
                  now_sec - topology_table[i].last_seen_sec);
      }
    }
  }

  LOG_INFO("================================================================\n");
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
  uip_ipaddr_t parent_addr;
  unsigned long now_sec;
  int idx;

  (void)c;
  (void)sender_port;
  (void)receiver_addr;
  (void)receiver_port;

  if(datalen != sizeof(parent_addr)) {
    LOG_WARN("Unexpected payload size (%u bytes) from ", datalen);
    LOG_WARN_6ADDR(sender_addr);
    LOG_WARN_("\n");
    return;
  }

  memcpy(&parent_addr, data, sizeof(parent_addr));
  now_sec = clock_seconds();

  idx = find_client_index(sender_addr);
  if(idx >= 0) {
    if(!uip_ipaddr_cmp(&topology_table[idx].parent_addr, &parent_addr)) {
      LOG_INFO("Parent changed for client ");
      LOG_INFO_6ADDR(sender_addr);
      LOG_INFO_(": ");
      LOG_INFO_6ADDR(&topology_table[idx].parent_addr);
      LOG_INFO_(" -> ");
      LOG_INFO_6ADDR(&parent_addr);
      LOG_INFO_("\n");
      uip_ipaddr_copy(&topology_table[idx].parent_addr, &parent_addr);
    } else {
      LOG_INFO("Refreshed client ");
      LOG_INFO_6ADDR(sender_addr);
      LOG_INFO_(" (parent: ");
      LOG_INFO_6ADDR(&parent_addr);
      LOG_INFO_(")\n");
    }
    topology_table[idx].last_seen_sec = now_sec;
    return;
  }

  idx = find_free_slot();
  if(idx < 0) {
    LOG_WARN("Monitor table full (%u/%u), ignoring client ",
             active_clients, MAX_NODES_TOPOLOGY);
    LOG_WARN_6ADDR(sender_addr);
    LOG_WARN_("\n");
    return;
  }

  topology_table[idx].active = true;
  uip_ipaddr_copy(&topology_table[idx].client_addr, sender_addr);
  uip_ipaddr_copy(&topology_table[idx].parent_addr, &parent_addr);
  topology_table[idx].last_seen_sec = now_sec;
  active_clients++;

  LOG_INFO("Registered new client (%u/%u): ", active_clients, MAX_NODES_TOPOLOGY);
  LOG_INFO_6ADDR(sender_addr);
  LOG_INFO_(" -> Parent ");
  LOG_INFO_6ADDR(&parent_addr);
  LOG_INFO_("\n");
}
/*---------------------------------------------------------------------------*/
PROCESS_THREAD(udp_server_process, ev, data)
{
  static struct etimer monitor_timer;
  uint8_t i;

  PROCESS_BEGIN();

  for(i = 0; i < MAX_NODES_TOPOLOGY; i++) {
    topology_table[i].active = false;
  }
  active_clients = 0;

  /* Initialize DAG root */
  NETSTACK_ROUTING.root_start();

  /* Initialize UDP connection */
  simple_udp_register(&udp_conn, UDP_SERVER_PORT, NULL,
                      UDP_CLIENT_PORT, udp_rx_callback);

  LOG_INFO("RPL Monitor started at DAG root (print every %lu s, timeout %lu s)\n",
           (unsigned long)(MONITOR_PRINT_INTERVAL / CLOCK_SECOND),
           CLIENT_TIMEOUT_SECONDS);

  etimer_set(&monitor_timer, MONITOR_PRINT_INTERVAL);

  while(1) {
    PROCESS_WAIT_EVENT_UNTIL(etimer_expired(&monitor_timer));

    unsigned long now_sec = clock_seconds();
    prune_stale_clients(now_sec);
    print_topology(now_sec);

    etimer_reset(&monitor_timer);
  }

  PROCESS_END();
}
/*---------------------------------------------------------------------------*/
