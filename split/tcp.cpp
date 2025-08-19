
#include "tcp.hpp"

#include <iostream>
#include <memory>

//REM: throw std::system_error(errno, std::system_category());
net::stream& operator>>(net::stream& in, net::buffer& out) {
	net::socket_t fd = (net::socket_t)in;

	if (fd == net::socket_t::invalid)
		throw std::system_error(EBADF, std::system_category(), "supplied socket is an invalid fd");

	if (recv((int)fd, &out[0], out.size(), MSG_WAITALL) < (ssize_t)out.size())
		throw std::system_error(errno, std::system_category(), "could not recv data");

	return in;
}
net::stream& operator<<(net::stream& out, net::buffer& in) {
	net::socket_t fd = (net::socket_t)out;

	if (fd == net::socket_t::invalid)
		throw std::system_error(EBADF, std::system_category(), "supplied socket is an invalid fd");

	if (send((int)fd, &in[0], in.size(), MSG_WAITALL) < (ssize_t)in.size())
		throw std::system_error(errno, std::system_category(), "could not send data");

	return out;
}


bool net::is_stream(net::socket_t fd) {
	int keep = errno;
	if (!net::is_socket(fd))
		return false;

	int type, failed;
	socklen_t length;

	length = sizeof(type);
	failed = getsockopt((int)fd, SOL_SOCKET, SO_TYPE, &type, &length);
	errno = keep;
	if (failed) return false;
	if (type != SOCK_STREAM)
		return false;

	length = sizeof(type);
	failed = getsockopt((int)fd, SOL_SOCKET, SO_ACCEPTCONN, &type, &length);
	errno = keep;
	if (failed) return false;
	if (type) return false;

	return true;
}
bool net::is_listening(net::socket_t fd) {
	int keep = errno;
	if (!net::is_socket(fd))
		return false;

	int type, failed;
	socklen_t length;

	length = sizeof(type);
	failed = getsockopt((int)fd, SOL_SOCKET, SO_TYPE, &type, &length);
	errno = keep;
	if (failed) return false;
	if (type != SOCK_STREAM)
		return false;

	length = sizeof(type);
	failed = getsockopt((int)fd, SOL_SOCKET, SO_ACCEPTCONN, &type, &length);
	errno = keep;
	if (failed) return false;
	if (type) return false;

	return true;
}

// net::listener::operator net::connection() { return net::connection(*this); }

net::listener::listener(std::string address, uint16_t port, int backlog) {
	addrinfo info = resolve(address, SOCK_STREAM);

	int sock = socket(info.ai_family, info.ai_socktype, info.ai_protocol);
	if (sock < 0)
		throw std::system_error(errno, std::system_category(), "could not create socket");

	if (port && !sa_getport(info.ai_addr))
		sa_setport(info.ai_addr, port);

	if (bind(sock, info.ai_addr, info.ai_addrlen))
		throw std::system_error(errno, std::system_category(), "could not bind");

	if (listen(sock, backlog))
		throw std::system_error(errno, std::system_category(), "could not listen");

	fd = (net::socket_t)sock;
}

net::stream::stream(std::string address, uint16_t port) {
	addrinfo info = resolve(address, SOCK_STREAM);

	int sock = socket(info.ai_family, info.ai_socktype, info.ai_protocol);
	if (sock < 0)
		throw std::system_error(errno, std::system_category(), "could not create socket");

	if (port && !sa_getport(info.ai_addr))
		sa_setport(info.ai_addr, port);

	if (::connect(sock, info.ai_addr, info.ai_addrlen))
		throw std::system_error(errno, std::system_category(), "could not connect");

	fd = (net::socket_t)sock;
}

void net::stream::shutdown_read() {
	int keep = errno;
	if (!net::is_socket(fd)) {
		errno = keep;
		return ;
	}

	if (::shutdown((int)fd, SHUT_RD))
		errno = keep;
}
void net::stream::shutdown_write() {
	int keep = errno;
	if (!net::is_socket(fd)) {
		errno = keep;
		return;
	}

	if (::shutdown((int)fd, SHUT_WR))
		errno = keep;
}

net::stream::stream(listener& server) {
	struct sockaddr addr;
	socklen_t length = sizeof(addr);

	int client = ::accept((int)server, &addr, &length);
	if (fd != socket_t::invalid) {
		shutdown();
		::close((int)fd);
	}

	fd = (socket_t)client;
	if (fd == socket_t::invalid)
		throw std::system_error(errno, std::system_category(), std::to_string((int)fd));
}
