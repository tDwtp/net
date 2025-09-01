

#include "net.hpp"

#include <iostream>
#include <sstream>

#include <string>
#include <thread>
#include <chrono>


static std::string getname(int sock);
static void queue_print(std::ostringstream& stream);
#define qp(n) queue_print((std::ostringstream&)(n))



int tcp_server();
void tcp_client(net::address addr);

int udp_sock();
void udp_peer(net::address addr);

int multicast_sock(std::string name);
void multicast_peer(net::address multi, net::address name);

int main(int count, char* arg[]) {
std::clog << "main(...)" << std::endl;
	std::string name = "127.0.0.1";
	if (count > 1) name = arg[1];

/*
	try { tcp_server(); }
	catch(std::system_error e) {
		std::clog << "tcp error: '" << e.what() << "'" << std::endl;
	}

	std::cout << "-------" << std::endl;

	try { udp_sock(); }
	catch(std::system_error e) {
		std::clog << "udp error: '" << e.what() << "'" << std::endl;
	}

	std::cout << "-------" << std::endl;
//*/

	try { multicast_sock(name); }
	catch(std::system_error e) {
		std::clog << "multicast error: '" << e.what() << "'" << std::endl;
	}

	/*try {
		net::address multi("224.0.0.224", 5002);
		net::address local(name, 5002);
		multicast_peer(multi, local);
	}
	catch(std::system_error e) {
		std::clog << "multicast error: '" << e.what() << "'" << std::endl;
	}//*/

	return 0;
}


// tcd ////////////////////////////////////////////////////////////////////////


int tcp_server() {
	std::ostringstream sout;
	// net::address name(net::any_ipv4.v4.sin_addr, 5050); // "127.0.0.1:5050"); // 5000
	net::address name("127.0.0.1:5050", 5000);
	qp(sout << "tcp-server(...)");

	net::listener server(name);
	std::thread await(tcp_client, name);
	net::stream client = server.accept();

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

void tcp_client(net::address addr) {
	std::ostringstream sout;
	qp(sout << "tcp-client(...)");
	try {
		net::stream client(addr);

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
	catch(std::exception e) {
		qp(sout << "sock error: '" << e.what() << "'");
	}
}


// upd ////////////////////////////////////////////////////////////////////////


int udp_sock() {
	std::ostringstream sout;
	net::address name("127.0.0.1:5151", 5001);
	qp(sout << "udp-sock(...)");
	try {
		net::datagram sock(name);
		std::thread await(udp_peer, name);
		qp(sout << "sock datagram: " << (int)sock);

		net::buffer message;
		net::address peer = sock >> message;

		std::string text(message.cbegin(), message.cend());
		qp(sout << "sock received: '" << text << "'");

		text = "General Kenobi!";
		message.clear();
		message << text;
		sock[peer] << message;
		qp(sout << "sock sent: '" << text << "'");
		await.join();
	}
	catch(std::system_error e) {
		qp(sout << "udp-sock error: '" << e.what() << "'");
	}
	return 0;
}

void udp_peer(net::address addr) {
	std::ostringstream sout;
	qp(sout << "udp-peer(...)");
	try {
		net::datagram peer(net::family::inet4);
		qp(sout << "peer datagram: " << (int)peer);
		// net::address addr = net::resolve("127.0.0.1:5151", SOCK_DGRAM);

		std::string text = "Hello there.";
		net::buffer buffer;
		buffer << text;

		peer[addr] << buffer;
		qp(sout << "peer sent: '" << text << "'");

		addr = peer >> buffer;
		text.assign(buffer.cbegin(), buffer.cend());
		qp(sout << "peer received: '" << text << "'");
	}
	catch(std::system_error e) {
		qp(sout << "udp-peer error: '" << e.what() << "'");
	}
}


// multicast //////////////////////////////////////////////////////////////////

int multicast_sock(std::string local_name) {
	std::ostringstream sout;
	net::address local(local_name, 5252);
	net::address name(net::any_ipv4, local.port());
	// net::address name(local);
	net::address multi("224.0.0.224");

	qp(sout << "mc-sock(...)");
	try {
		net::datagram sock(name, 5002);
		name = (net::address)sock;
		qp(sout << "mc-sock datagram: " << (int)sock << " @" << (std::string)name);
		sock.multicast_loop(true);
		qp(sout << "mc-sock multicast loops");
		sock.subscribe(multi, local);
		qp(sout << "mc-sock multicast subscribed: " << (std::string)multi << " @" << (std::string)local);

		std::this_thread::sleep_for(std::chrono::milliseconds(250));
		std::thread await(multicast_peer, multi, local);

		net::buffer message;
		net::address peer = sock >> message;

		std::string text(message.cbegin(), message.cend());
		qp(sout << "mc-sock received: '" << text << "'");

		text = "General Kenobi!";
		message.clear();
		message << text;
		sock[peer] << message;
		qp(sout << "mc-sock sent: '" << text << "'");
		await.join();
	}
	catch(std::system_error e) {
		qp(sout << "mc-sock error: '" << e.what() << "'");
	}
	return 0;
}
void multicast_peer(net::address multi, net::address local) {
	std::ostringstream sout;
	qp(sout << "mc-peer(...)");
	try {
		net::datagram peer(net::family::inet4);
		net::address name = (net::address)peer;
		qp(sout << "mc-peer datagram: " << (int)peer << " @" << (std::string)name);
		peer.multicast_loop(true);
		qp(sout << "mc-peer multicast loop");
		peer.multicast_setup(local);
		qp(sout << "mc-peer multicast setup: " << (std::string)local);

		net::address addr(multi, local.port());
		qp(sout << "mc-peer multicast address: " << (std::string)addr);
		qp(sout << "mc-peer multicast port: " << addr.port());

		std::string text = "Hello there.";
		net::buffer buffer;
		buffer << text;

		peer[addr] << buffer;
		qp(sout << "mc-peer sent: '" << text << "'");

		addr = peer >> buffer;
		text.assign(buffer.cbegin(), buffer.cend());
		qp(sout << "mc-peer received: '" << text << "'");
	}
	catch(std::system_error e) {
		qp(sout << "mc-peer error: '" << e.what() << "'");
	}
}



static std::string getname(int sock) {
	net::address name;
	socklen_t name_length = sizeof(name);
	getsockname(sock, (struct sockaddr*) &name, &name_length);
	return (std::string)name;
}

//*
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
//*/
