# low-latency-message-server

Project to send a message from one x86 machine to another, measure the latency, then optimize.

UDP connection.

Server:
1. recv()
2. send()

Client:
1. t0 = now()
2. send()
3. recv()
4. t1 = now()

latency = t1 - t0
