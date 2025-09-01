#include "net.hpp"
#include <iostream>

#include <thread>

void tcp_server(net::address name);
void tcp_client(net::address addr);

int main(int count, char* arg[]) {
	net::address name("127.0.0.1:5050", 5000);

	std::thread server(tcp_server, name);
	std::thread client(tcp_client, name);

	server.join();
	client.join();

	return 0;
}

void tcp_server(net::address name) {
	net::listener server(name);

	// accepting a socket
	net::stream client = server.accept();

	// message data
	std::string message = "Hello there."; // demo message
	net::buffer buffer;
	uint32_t length;

	// preparing buffer
	buffer << (uint32_t)message.size() << message; // packing
	// sending buffer
	client << buffer; // sending

	std::cout << "sent: '" << message << "'" << std::endl;

	message = ""; // clearing mesage

	// preparing receiving
	// you MUST resize in advance
	buffer.resize(sizeof(uint32_t), 0);

	// receiving
	client >> buffer;
	// unpacking (reading data)
	buffer >> length;

	// receiving rest of message
	if (length) {
		buffer.resize(length, 0); // resize
		client >> buffer; // receive
		// unpacking message
		message = std::string(buffer.cbegin(), buffer.cend());
	}
	std::cout << "received: '" << message << "'" << std::endl;
}

void tcp_client(net::address addr) {
	net::stream client(addr); // connects

	// message data
	net::buffer buffer;
	uint32_t length = 0;
	std::string message = "";

	// preparing receiving
	// you MUST reszie in advance
	buffer.resize(sizeof(uint32_t), 0);

	// receiving
	client >> buffer;
	// unpacking (reading data)
	buffer >> length;

	// receiving rest of message
	if (length) {
		buffer.resize(length, 0); // resize
		client >> buffer; // receive
		// unpacking message
		message = std::string(buffer.cbegin(), buffer.cend());
	}

	std::cout << "received: '" << message << "'" << std::endl;

	// preparing response
	message = "General Kenobi!";
	buffer.clear(); // reset so only message is contained in the buffer
	// preparing buffer
	buffer << (uint32_t)message.size() << message;
	// sending buffer
	client << buffer;

	std::cout << "sent: '" << message << "'" << std::endl;
}

