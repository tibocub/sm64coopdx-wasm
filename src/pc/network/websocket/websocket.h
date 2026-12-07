#ifndef WEBSOCKET_H
#define WEBSOCKET_H

#include "../network.h"

// Network system for the browser build: the page carries the packets (peer-to-peer in HyperBrowser).
//   out: Module.netSend(peer, Uint8Array)   in: _web_net_packet(peer, data, length)
// The host is peer 0, guests are 1, 2, ...
extern struct NetworkSystem gNetworkSystemWebSocket;

#endif
