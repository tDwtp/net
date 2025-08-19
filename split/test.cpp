

#include "net.hpp"
#include "buffer.hpp"


#include <iostream>
#include <sstream>


void queue_print(std::ostringstream& stream);
#define qp(n) queue_print((std::ostringstream&)(n))


int tcp_server();
int main(int count, char* arg[]) {
std::clog << "main(...)" << std::endl;
	tcp_server();
	return 0;
}

#include <string>
#include <thread>


#include "tcp.hpp"

void tcp_client();
int tcp_server() {
	std::ostringstream sout;

	net::listener server("127.0.0.1:5050", 5000);
	std::thread await(tcp_client);
	net::stream client(server);

	qp(sout << "server stream: " << (int)client);

	std::string message = "Hello there.";
	net::buffer buffer;
	uint32_t length;

	buffer << (uint32_t)message.size() << message; // packing
	client << buffer; // sending
	qp(sout << "server sent: '" << message << "'");

	buffer.resize(sizeof(uint32_t), 0); // preparing
	client >> buffer; // receiving
	buffer >> length; // unpacking
	if (length) {
		buffer.resize(length, 0); // resize
		client >> buffer; // receive again
		// read out message, if any
		message = std::string(buffer.cbegin(), buffer.cend());
	}
	qp(sout << "server received: '" << message << "'");

	await.join();

	return 0;
}

void tcp_client() {
	std::ostringstream sout;
	net::stream client("127.0.0.1:5050", 5000);

	qp(sout << "client stream: " << (int)client);

	net::buffer buffer;
	uint32_t length = 0;
	std::string message = "";

	buffer.resize(sizeof(uint32_t), 0);
	client >> buffer;
	buffer >> length;
	if (length) {
		buffer.resize(length, 0); // resize
		client >> buffer; // receive again
		// read out message, if any
		message = std::string(buffer.cbegin(), buffer.cend());
	}
	qp(sout << "client received: '" << message << "'");

	message = "General Kenobi!";
	buffer.clear();
	buffer << (uint32_t)message.size() << message;
	client << buffer;
	qp(sout << "client sent: '" << message << "'");
}


#include "udp.hpp"

void udp_sock() {
	
}
void udp_peer() {
	
}




#include <iostream>

#include <mutex>
std::mutex queue;
void queue_print(std::ostringstream& stream) {
	std::lock_guard lock(queue);
	std::clog << stream.str() << std::endl;
	stream.clear();
	stream.str("");
}
#define qp(n) queue_print((std::ostringstream&)(n))

