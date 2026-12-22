# Evaluation lab - Contiki-NG

## Group number: XX

## Group members

- Student 1
- Student 2
- Student 3

## Solution description

The solution implements a simple RPL topology monitor using two Contiki-NG applications: `udp-client.c` and `udp-server.c`.

On each client node, `udp_client_process` registers a `simple-udp` connection and waits a staggered startup delay (`15–25s`) before entering a periodic loop running every ~60 seconds (with ±1s random jitter). Whenever the node is reachable and knows the DAG root IPv6 address, it retrieves its current preferred parent IPv6 address via `rpl_parent_get_ipaddr(curr_instance.dag.preferred_parent)` and sends it via UDP to the root.

On the root node, `udp_server_process` starts the RPL DAG root (`NETSTACK_ROUTING.root_start()`), registers the UDP receive callback `udp_rx_callback`, and runs a 60-second `etimer`. When a parent report arrives, `udp_rx_callback` validates the payload size, looks up the sender in `topology_table` using `uip_ipaddr_cmp`, and either inserts a new entry, updates the stored parent address if the RPL parent changed, or refreshes `last_seen_sec = clock_seconds()`. Every minute, `prune_stale_clients` removes any client silent for at least 180 seconds (3 consecutive minutes), freeing its slot for future nodes, and `print_topology` logs the active `(client -> parent)` mappings.
