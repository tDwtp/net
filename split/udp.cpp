
#include "udp.hpp"


bool is_multicast(struct sockaddr_in* addr);
bool is_multicast(struct sockaddr_in6* addr);
bool is_multicast(struct sockaddr_un* addr);

bool is_multicast(struct sockaddr* addr) {
	if (!addr) return false;
	switch(addr->sa_family) {
	case AF_INET : return is_multicast((struct sockaddr_in *)addr);
	case AF_INET6: return is_multicast((struct sockaddr_in6*)addr);
	case AF_LOCAL: return is_multicast((struct sockaddr_un *)addr);
	}
	return false;
}

bool is_multicast(struct sockaddr_un* addr) { return false; }
bool is_multicast(struct sockaddr_in* addr) {
	uint32_t ip = ntohl(addr->sin_addr.s_addr);
	return ip >= 0xE0000000 && ip <= 0xEFFFFFFF;
}
bool is_multicast(struct sockaddr_in6* addr) {
	return addr->sin6_addr.s6_addr[0] == 0xff;
}

net::datagram::datagram(std::string address, uint16_t port) {
	struct addrinfo info = net::resolve(address, port);

	int sock = socket(info.ai_family, info.ai_socktype, info.ai_protocol);
	if (sock < 0)
		throw std::system_error(errno, std::system_category(), "could not create socket");

	if (port && !sa_getport(info.ai_addr))
		sa_setport(info.ai_addr, port);

	if (::bind(sock, info.ai_addr, info.ai_addrlen))
		throw std::system_error(errno, std::system_category(), "could not connect");

	fd = (net::socket_t)sock;
}

// for multicast
void net::datagram::subscribe(std::string address, uint16_t port) {

}
void net::datagram::unsubscribe(std::string address, uint16_t port);
