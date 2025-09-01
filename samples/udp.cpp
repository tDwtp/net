
#include "net.hpp"

#include <chrono>
#include <iostream>
#include <thread>

void udp_sock(net::address name);
void udp_peer(net::address addr);

int main(int count, char* arg[]) {
	net::address name("127.0.0.1:5151", 5001);

	std::thread sock(udp_sock, name);
	std::this_thread::sleep_for(std::chrono::milliseconds(250));
	std::thread peer(udp_peer, name);

	sock.join();
	peer.join();

	return 0;
}

void udp_sock(net::address name) {
	// create socket
	net::datagram sock(name);

	// message data
	net::buffer buffer;
	// receive buffer (with address)
	net::address peer = sock >> buffer;

	std::string message(message.cbegin(), message.cend());
	std::cout << "received: '" << message << "'";

	// preparing response
	message = "General Kenobi!";
	// clear buffer (delete previous message)
	buffer.clear();
	// append message to buffer
	buffer << message;
	// send message to peer (address from receiving)
	sock[peer] << buffer;
	std::cout << "sent: '" << message << "'";
}

void udp_peer(net::address addr) {
	// unbound udp socket
	net::datagram peer(net::family::inet4);

	// prepare message
	std::string message = "Hello there.";
	// allocate buffer
	net::buffer buffer;
	// append message to buffer
	buffer << message;

	// send buffer (to address addr)
	peer[addr] << buffer;
	std::cout << "sent: '" << message << "'";

	// receive does not need to resize.
	// udp works in packages, max size is 65536
	// receive uses receivefrom -> receives a single package
	addr = peer >> buffer;

	// unpack message
	message.assign(buffer.cbegin(), buffer.cend());
	std::cout << "received: '" << message << "'";
}

