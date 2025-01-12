
// base
#include "net.hpp"

// C++
#include <system_error>

// Platform
#include <netdb.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

bool net::is_socket(net::socket_t fd) {
	struct stat fd_stat;
	fstat(int(fd), &fd_stat);
	return !!S_ISSOCK(fd_stat.st_mode);
}
bool net::is_socket(int fd) {
	struct stat fd_stat;
	fstat(fd, &fd_stat);
	return !!S_ISSOCK(fd_stat.st_mode);
}

net::span operator>>(net::span data, net::buffer value) {
	value.insert(value.begin(), data.at, data.end);
	data.at = data.end;
	return data;
}

static void sa_setport(struct sockaddr* addr, uint16_t port) {
	if (!addr) return;
	if (addr->sa_family == AF_INET) {
		struct sockaddr_in * in4 = (struct sockaddr_in *) addr;
		in4->sin_port = htons(port);
	}
	if (addr->sa_family == AF_INET6) {
		struct sockaddr_in6* in6 = (struct sockaddr_in6*) addr;
		in6->sin6_port = htons(port);
	}
}

class autoclean {
private:
	using cleaner = std::function<void(void)>;
	cleaner cleanup;
public:
	autoclean(cleaner c) : cleanup(c) { }
	~autoclean() { cleanup(); }
};

struct addrinfo resolve(std::string address, const int socktype) {
	struct addrinfo hints = {0};
	struct addrinfo *info = NULL;
	struct addrinfo *addr = NULL;

	hints.ai_family = AF_UNSPEC;
	hints.ai_socktype = socktype;
	int gaierr = getaddrinfo(address.c_str(), NULL, &hints, &info);
	if (gaierr)
		throw std::system_error(gaierr == EAI_SYSTEM ? errno : EFAULT, std::system_category(), gai_strerror(gaierr));

	for (addr = info; addr; addr = addr->ai_next)
		if (addr->ai_socktype == SOCK_STREAM)
			break;
	if (!addr) {
		freeaddrinfo(info);
		throw std::system_error(EFAULT, std::system_category(), "no host found");
	} else {
		hints = *addr;
		freeaddrinfo(info);
		return hints;
	}
}

net::socket_t net::tcp(std::string address, uint16_t port) {
	struct addrinfo addr = resolve(address, SOCK_STREAM);

	int fd = socket(addr.ai_family, SOCK_STREAM, 0);
	if (fd < 0)
		throw std::system_error(errno, std::system_category(), "could not create socket");

	sa_setport(addr.ai_addr, port);

	if (connect(fd, addr.ai_addr, addr.ai_addrlen))
		throw std::system_error(errno, std::system_category(), "could not connect");

	return (net::socket_t) fd;
}

net::socket_t net::udp(std::string address, uint16_t port) {
	struct addrinfo addr = resolve(address, SOCK_DGRAM);

	int fd = socket(addr.ai_family, SOCK_DGRAM, 0);
	if (fd < 0)
		throw std::system_error(errno, std::system_category(), "could not create socket");

	sa_setport(addr.ai_addr, port);

	if (connect(fd, addr.ai_addr, addr.ai_addrlen))
		throw std::system_error(errno, std::system_category(), "could not connect");

	return (net::socket_t) fd;
}
