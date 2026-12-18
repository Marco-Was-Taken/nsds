# Contiki-NG Labs & Evaluation Practice

Tracce ed esercizi ufficiali Contiki-NG del corso **Networked Software for Distributed Systems (NSDS)**:

- **[`eval-24/`](./eval-24/README.md)** — **Contiki-NG Evaluation Lab (2024)** ([`assignment.pdf`](./eval-24/assignment.pdf)):
  - *A Simple RPL Monitor*: nodo root RPL + client UDP periodici che segnalano il proprio preferred parent (`rpl_parent_get_ipaddr(curr_instance.dag.preferred_parent)`), aggiornamento dinamico della topologia e rimozione dei client silenti per 3+ minuti.
