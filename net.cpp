
// base
#include "net.hpp"

// C++
#include <functional>
#include <memory>

// Platform
#include <arpa/inet.h>
#include <netdb.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

const char* net::gai_category::name() const noexcept {
	return "getaddrinfo-error";
}
std::string net::gai_category::message(int code) const noexcept {
	return gai_strerror(code);
}
std::error_condition net::gai_category::default_error_condition(int code) const noexcept {
	return std::error_condition(code, *this);
}
bool net::gai_category::equivalent(int code, const std::error_condition& condition) const noexcept {
	return default_error_condition(code) == condition;
}
bool net::gai_category::equivalent(const std::error_code& code, int condition) const noexcept {
	return *this == code.category() && code.value() == condition;
}

static std::string to_string(struct sockaddr* addr);

bool net::is_socket(int fd) {
	if (fd == (int)net::socket_t::invalid)
		return false;

	struct stat fd_stat;
	if (fstat(fd, &fd_stat) == -1) {
		errno = 0;
		return false;
	}
	return !!S_ISSOCK(fd_stat.st_mode);
}
bool net::is_socket(net::socket_t fd) { return is_socket((int)fd); }

std::string sockname(net::socket_t socket) {
	socklen_t length = 0;
	struct sockaddr_storage address;
	struct sockaddr* addr = (struct sockaddr*)&address;

	if (getsockname((int)socket, addr, &length))
		throw std::system_error(errno, std::system_category(), "could not get peer address");

	return to_string(addr);
}
std::string peername(net::socket_t socket) {
	socklen_t length = 0;
	struct sockaddr_storage address;
	struct sockaddr* addr = (struct sockaddr*)&address;

	if (getpeername((int)socket, addr, &length))
		throw std::system_error(errno, std::system_category(), "could not get peer address");

	return to_string(addr);
}


net::span operator>>(net::span data, net::buffer value) {
	value.insert(value.begin(), data.at, data.cend());
	data.at = data.cend();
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
uint16_t sa_getport(struct sockaddr* addr) {
	if (!addr) return 0;

	if (addr->sa_family == AF_INET) {
		struct sockaddr_in* addr4 = (struct sockaddr_in*)addr;
		return ntohs(addr4->sin_port);
	}
	if (addr->sa_family == AF_INET6) {
		struct sockaddr_in6* addr6 = (struct sockaddr_in6*)addr;
		return ntohs(addr6->sin6_port);
	}

	return 0;
}

const net::socket_t operator<<(const net::socket_t socket, const net::buffer& data) {
	//REM: throw std::system_error(errno, std::system_category());
	if (socket == net::socket_t::invalid)
		throw std::system_error(EBADF, std::system_category(), "supplied socket is an invalid fd");
	if (!is_socket(socket))
		throw std::system_error(EBADF, std::system_category(), "supplied fd does not name a socket");

	if (send(int(socket), &data[0], data.size(), MSG_WAITALL) < (ssize_t)data.size())
		throw std::system_error(errno, std::system_category(), "could not send data");

	return socket;
}



struct addrinfo resolve(std::string address, const int socktype);

net::socket_t net::tcp(std::string address, uint16_t port) {
	struct addrinfo info = resolve(address, SOCK_STREAM);

	int fd = socket(info.ai_family, info.ai_socktype, info.ai_protocol);
	if (fd < 0)
		throw std::system_error(errno, std::system_category(), "could not create socket");

	if (port && !sa_getport(info.ai_addr))
		sa_setport(info.ai_addr, port);

	if (connect(fd, info.ai_addr, info.ai_addrlen))
		throw std::system_error(errno, std::system_category(), "could not connect");

	return (net::socket_t) fd;
}

net::socket_t net::udp(std::string address, uint16_t port) {
	struct addrinfo info = resolve(address, SOCK_DGRAM);

	int fd = socket(info.ai_family, info.ai_socktype, info.ai_protocol);
	if (fd < 0)
		throw std::system_error(errno, std::system_category(), "could not create socket");

	if (port && !sa_getport(info.ai_addr))
		sa_setport(info.ai_addr, port);

	if (connect(fd, info.ai_addr, info.ai_addrlen))
		throw std::system_error(errno, std::system_category(), "could not connect");

	return (net::socket_t) fd;
}


class cleanup {
private:
	using cleaner = std::function<void(void)>;
	cleaner clean;
public:
	cleanup(cleaner c) : clean(c) { }
	~cleanup() { clean(); }
};

#include <iostream>
void cleanup_addrinfo(struct addrinfo* list) {
	std::cout << "freaddrinfo(*" << (void*)list << ")" << std::endl;
	freeaddrinfo(list);
}


// DBG
#include <iostream>
static std::string extract_port(std::string& name);

static thread_local struct sockaddr_storage ai_addr;
struct addrinfo resolve(std::string address, const int socktype) {
	struct addrinfo hints = {0};
	struct addrinfo *list = NULL;
	struct addrinfo *info = NULL;

	struct sockaddr *addr = (struct sockaddr*)&ai_addr;
	std::string portstr = extract_port(address);
	const char* ports = portstr.empty() ? NULL : portstr.c_str();
	const char* hosts = address.empty() ? NULL : address.c_str();

	//cleanup info_cleanup([&list](){if (list) freeaddrinfo(list);});
	//cleanup info_cleanup([&list](){if (list) cleanup_addrinfo(list);});

	hints.ai_family = AF_UNSPEC;
	hints.ai_socktype = socktype;

	if (ports == NULL && hosts == NULL)
		return {0};

	int gaierr = getaddrinfo(hosts, ports, &hints, &list);
	if (gaierr) {
		if (gaierr == EAI_SYSTEM)
			throw std::system_error(errno, std::system_category(), gai_strerror(gaierr));
		throw std::system_error(gaierr, net::gai_category(), "cannot get address info");
	}
	using cleanup_aiptr = std::unique_ptr<struct addrinfo, decltype(freeaddrinfo)*>;
	cleanup_aiptr list_cu{list, freeaddrinfo};

	for (info = list; info; info = info->ai_next)
		if (info->ai_socktype == socktype)
			break;

	if (!info)
		throw std::system_error(EFAULT, std::system_category(), "no host found");

	hints = *info;
	hints.ai_next = NULL; // should not point anywhere
	hints.ai_canonname = NULL; // unused
	*addr = *hints.ai_addr;
	hints.ai_addr = addr;

	return hints;
}
static std::string extract_port(std::string& name) {
	using size_type = std::string::size_type;
	constexpr static const size_type npos = std::string::npos;

	size_type last_colon = name.find_last_of(':');
	size_type colons = 0;

	for (char ch : name)
		colons += ch == ':';

	if (colons == 0 || colons == 2)
		return "";
	if (colons != 1) {
		size_type last_bracket = name.find_last_of(']');
		if (last_bracket == npos || last_bracket > last_colon)
			return "";
	}

	std::string port = name.substr(last_colon + 1);
	name.erase(last_colon);
	if (!name.empty() && name.front() == '[' && name.back() == ']') {
		name.erase(name.size()-1);
		if (!name.empty())
			name.erase(0,1);
	}
	return port;
}

static std::string to_string(struct sockaddr* addr) {
	char addrbuf[INET_ADDRSTRLEN];

	if (!addr)
		return "";

	const char* address;
	void*    host = NULL;
	uint16_t port = 0;

	switch (addr->sa_family) {
	case AF_INET: {
		struct sockaddr_in *addr4 = (struct sockaddr_in*)addr;
		host = &addr4->sin_addr;
		port = ntohs(addr4->sin_port);
	} break;
	case AF_INET6: {
		struct sockaddr_in6 *addr6 = (struct sockaddr_in6*)addr;
		host = &addr6->sin6_addr;
		port = ntohs(addr6->sin6_port);
	} break;
	default:
		throw std::invalid_argument("cannot represent sockaddr");
	}

	address = inet_ntop(addr->sa_family, host, addrbuf, INET_ADDRSTRLEN);
	if (!address)
		return "";

	std::string host_address(address);
	if (addr->sa_family == AF_INET6)
		host_address = "[" + host_address + "]";

	return host_address + ":" + std::to_string(port);
}

