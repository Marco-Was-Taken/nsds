# Evaluation lab - Contiki-NG

## Group number: 26

## Group members

- Student 1 Cannella Marco 
- Student 2 Jacopo Pelagalli


## Solution description

Our solution creates two distinguished types of clients, one for push requests and another for pull. The server manages the requests and responses with two structs created by us. The server uses two flags, one for status full or empty while another one to manage pending requests, when a client is waiting the has_pending flag is raised. The client in the protothread waits for the server until it receives a reply from the server with success tag otherwise it just prints a waiting log, as soon as the server replies the protothread unlocks and sends (after a small time) another request.