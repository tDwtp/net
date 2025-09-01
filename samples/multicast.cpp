#include "net.hpp"

#include <chrono>
#include <iostream>
#include <thread>

#define PORT         5252
#define STR(text) #text
#define PORT_STR     ":" STR(PORT)
#define DEFAULT_PORT 5002

void multicast_sub(net::address group, net::address local);
void multicast_peer(net::address group, net::address local);

int main(int count, char* arg[]) {
	net::address group("224.0.0.224" PORT_STR, DEFAULT_PORT);
	net::address local("195.168.111.105" PORT_STR, DEFAULT_PORT);

	std::thread sub(multicast_sub, group, local);
	std::this_thread::sleep_for(std::chrono::milliseconds(250));
	std::thread peer(multicast_peer, group, local);

	sub.join();
	peer.join();

	return 0;
}

void multicast_sub(net::address group, net::address local) {
	net::address name(net::any_ipv4, PORT); // name of the socket
	local.port(0);

	// the port here is the "default port", if none is porvided in name
	net::datagram sock(name, DEFAULT_PORT); // we MUST bind to net::any_ipv4, BUT WITH A PORT
	sock.multicast_loop(true); // we want loop back; on by default, but meh
	// subscribe to the multicast address 'multi' on interface 'local'
	sock.subscribe(group, local);

	name = (net::address)sock;

	std::string message;

	// prepare buffer
	net::buffer buffer;
	// receive message
	net::address peer = sock >> buffer;
	// unpack message
	message.assign(buffer.cbegin(), buffer.cend());
	std::cout << "received: '" << message << "'" << std::endl;

	// prepare response
	message = "General Kenobi!";
	buffer.clear(); // reuse -> clear previous received message
	// append message to buffer
	buffer << message;
	// send buffer
	sock[peer] << buffer;
}

void multicast_peer(net::address group, net::address local) {
	net::datagram peer(net::family::inet4);
	peer.multicast_loop(true); // also enable loopback of multicast messages
	peer.multicast_setup(local); // send multicast packages on interface 'local'

	std::string message = "Hello there.";
	// prepare buffer
	net::buffer buffer;
	// append message to buffer
	buffer << message;
	// send message to 'group'
	peer[group] << buffer;
	std::cout << "sent: '" << message << "'" << std::endl;

	// receive
	net::address addr = peer >> buffer;
	// unpack
	message.assign(buffer.cbegin(), buffer.cend());
	std::cout << "received: '" << message << "'" << std::endl;
}

