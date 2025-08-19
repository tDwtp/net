
#include "net.hpp"

#include <cstring>

#include <memory>

#include <netdb.h>
#include <sys/stat.h>

bool net::is_socket(int fd) noexcept {
	if (fd == (int)net::socket_t::invalid)
		return false;

	struct stat fd_stat;
	if (fstat(fd, &fd_stat) == -1) {
		errno = 0;
		return false;
	}
	return !!S_ISSOCK(fd_stat.st_mode);
}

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



std::shared_ptr<struct sockaddr> unix_address(std::string path, socklen_t& length) {
	length = offsetof(struct sockaddr_un, sun_path) + path.size() + 1;
	void* storage = new char[length];
	struct sockaddr* ptr = static_cast<struct sockaddr*>(storage);

	ptr->sa_family = AF_UNIX;
	memcpy(ptr->sa_data, path.data(), path.size());
	ptr->sa_data[path.size()] = '\0';

	return std::shared_ptr<struct sockaddr>(ptr);
}



void net::sa_setport(struct sockaddr* addr, uint16_t port) {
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
uint16_t net::sa_getport(struct sockaddr* addr) {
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

net::address::address(std::string address, uint16_t port) {
#if NET_SUPPORT_UNIX_ADDRESSES
	// check AF_UNIX/AF_LOCAL
	do {
		struct stat addr_stat;
		const size_t SUN_PATH_MAX = sizeof(struct sockaddr_un) - offsetof(struct sockaddr_un, sun_path);

		if (stat(address.c_str(), &addr_stat))
			break; // not a file
		if (!S_ISSOCK(addr_stat.st_mode))
			break; // not a socket

		if (address.size() >= SUN_PATH_MAX)
			throw std::system_error(ENAMETOOLONG, std::generic_category(), "address to long");

		family = AF_LOCAL;
		memcpy(local.sun_path, address.data(), address.size());
		local.sun_path[address.size()] = '\0'; // zero terminate
	} while(false);
#endif

	// not AF_UNIX/AF_LOCAL
	struct addrinfo info = net::resolve(address, 0);
}

static std::string cannot_convert_sockaddr(sa_family_t from, sa_family_t to) {
	std::string from_name = "";
	std::string to_name = "";

	switch(from) {
	case AF_INET:  from_name = "sockaddr_in"; break;
	case AF_INET6: from_name = "sockaddr_in6"; break;
	case AF_LOCAL: from_name = "sockaddr_un"; break;
	default: from_name = "unkown address type"; break;
	}

	switch(to) {
	case AF_INET:  to_name = "sockaddr_in"; break;
	case AF_INET6: to_name = "sockaddr_in6"; break;
	case AF_LOCAL: to_name = "sockaddr_un"; break;
	default: to_name = "unkown address type"; break;
	}

	return "cannot translate "+ from_name +" to "+ to_name;
}
static struct in6_addr map4to6(in_addr_t address) {
	struct in6_addr mapped;

	unsigned i = 0;
	while (i < 10) mapped.s6_addr[i++] = 0x00;
	while (i < 12) mapped.s6_addr[i++] = 0xFF;

	memcpy(mapped.s6_addr + i, &address, sizeof(address));

	return mapped;
}

net::address::operator struct sockaddr_in() {
	if (family == AF_INET) {
		v4.sin_family = family;
		return v4;
	}
	throw std::domain_error(cannot_convert_sockaddr(family, AF_INET));
}
net::address::operator struct sockaddr_in6() {
	if (family == AF_INET6) {
		v6.sin6_family = family;
		return v6;
	}
	if (family == AF_INET) {
		// map to v6
		in_port_t port = v4.sin_port;
		in_addr_t addr = v4.sin_addr.s_addr;
			v6.sin6_family = AF_INET6;
			v6.sin6_port = port;
			v6.sin6_flowinfo = 0;
			v6.sin6_addr = map4to6(addr);
			v6.sin6_scope_id = 0;
		return v6;
	}

	throw std::domain_error(cannot_convert_sockaddr(family, AF_INET6));
}
net::address::operator struct sockaddr_un() {

#if NET_SUPPORT_UNIX_ADDRESSES
	//if constexpr (net::SUPPORT_UNIX_ADDRESSES) {
		if (family == AF_UNIX) {
			local.sun_family = family;
			return local;
		}
		throw std::domain_error(cannot_convert_sockaddr(family, AF_INET6));
	//}
#else /*NET_SUPPORT_UNIX_ADDRESSES*/
	throw std::domain_error("sockaddr_un is unsupported");
#endif /*NET_SUPPORT_UNIX_ADDRESSES*/
}




static std::string extract_port(std::string& name);

static thread_local struct sockaddr_storage ai_addr;
struct addrinfo net::resolve(std::string address, const int socktype) {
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
