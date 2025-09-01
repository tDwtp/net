
#ifndef net_hpp
#define net_hpp

// DEBUG
#include <iostream>

// C
#include <cstdint>

// C++
#include <memory>
#include <stdexcept>
#include <string>
#include <system_error>
#include <vector>


// Platform
#include <netdb.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <sys/un.h>

namespace net {

	using unix_address = std::tuple<socklen_t, std::shared_ptr<struct sockaddr_un>>;
	unix_address local_address(std::string path, socklen_t& length);



	enum class socket_t : int { invalid = -1 };
	enum class family : sa_family_t {
		unspecified = AF_UNSPEC,
		local = AF_LOCAL,
		inet4 = AF_INET,
		inet6 = AF_INET6,
	};
	static_assert(sizeof(family) == sizeof(sa_family_t), "net::family is not in line with type sa_family_t");

	using buffer = std::vector<uint8_t>;

	// check if file descriptor is a socket
	bool is_socket(int fd) noexcept;
	inline bool is_socket(socket_t fd) noexcept { return is_socket((int)fd); }
	bool is_listening(socket_t sock);
	bool is_stream(socket_t sock);
	bool is_datagram(socket_t sock);



	constexpr union {
		uint32_t value;
		char bytes[4];
		char little;
	} endian = {0x00000001};

	template<typename Type>
	constexpr Type convert(Type value) {
		if (!endian.little) {
			return value;
		} else {
			union Access {
				Type value;
				uint8_t byte[sizeof(Type)];
			};
			const Access in = {value};
			Access out = {0};
			for (std::size_t at = 0; at < sizeof(Type); ++at) {
				out.byte[sizeof(Type) - 1 - at] = in.byte[at];
			}
			return out.value;
		}
	}

	union address {
		net::family family;   // always valid
		struct sockaddr_in v4;
		struct sockaddr_in6 v6;
		struct sockaddr_un local;

		constexpr inline address(const address& addr) : family(addr.family) { *this = addr; }

		constexpr inline address& operator=(const address& addr) {
			switch(addr.family) {
			case family::inet4: v4    = addr.v4;    break;
			case family::inet6: v6    = addr.v6;    break;
			case family::local: local = addr.local; break;
			default:  family = family::unspecified; break;
			}
			return *this;
		}
		constexpr inline address(address&& addr) : family(addr.family) {
			switch(family) {
			case family::inet4: v4    = addr.v4;    break;
			case family::inet6: v6    = addr.v6;    break;
			case family::local: local = addr.local; break;
			default:  family = family::unspecified; break;
			}
			addr.family = family::unspecified;
		}

		inline address(const address& addr, uint16_t port) : family(addr.family) {
			*this = addr;
			if (port)
				this->port(port);
		}

		constexpr inline address() : family(family::unspecified) { }

		address(struct sockaddr* addr);
		address(struct sockaddr* addr, socklen_t length);

		constexpr inline address(struct sockaddr_in& native) : v4(native) { family = net::family::inet4; }
		constexpr inline address(struct in_addr address, uint16_t port = 0) : family(net::family::inet4) {
			v4.sin_port = convert<uint16_t>(port);
			v4.sin_addr = address;
		}
		constexpr inline address(in_addr_t address, uint16_t port = 0) : family(net::family::inet4) {
			v4.sin_port = convert<uint16_t>(port);
			v4.sin_addr.s_addr = address;
		}
		constexpr inline address(struct sockaddr_in6& native) : v6(native) { family = net::family::inet6; }
		constexpr inline address(struct in6_addr address, uint16_t port = 0) : family(net::family::inet6) {
			v6.sin6_port = convert<uint16_t>(port);
			v6.sin6_flowinfo = 0;
			v6.sin6_addr = address;
			v6.sin6_scope_id = 0;
		}
		inline address(int fd) {
			socklen_t length = sizeof(net::address);
			if (getsockname(fd, (struct sockaddr*)this, &length) == -1)
				throw std::system_error(errno, std::system_category(), "could not determin socket address");
		}
		address(std::string address, uint16_t port = 0); // FEATURE: can make AF_UNIX/AF_LOCAL?

		inline uint16_t port() const {
			switch(family) {
			case net::family::inet4: return ntohs(v4.sin_port);
			case net::family::inet6: return ntohs(v6.sin6_port);
			}
			return 0;
		}
		inline void port(uint16_t port) {
			switch(family) {
			case net::family::inet4: v4.sin_port  = htons(port);
			case net::family::inet6: v6.sin6_port = htons(port);
			}
		}

		explicit operator struct sockaddr_in();
		explicit operator struct sockaddr_in6();
		explicit operator struct sockaddr_un();
		explicit operator std::string() const;
	};

	extern const address any_ipv4;
	extern const address loopback_ipv4;
	extern const address broadcast_ipv4;

	extern const address any_ipv6;
	extern const address loopback_ipv6;

	// std::string address_to_string(const address& addr);
	inline std::string address_to_string(const address& addr) { return (std::string)addr; }

	/*
	enum class address_flags : int {
		numeric_host = AI_NUMERICHOST,
		passive = AI_PASSIVE,
		numeric_service = AI_NUMERICSERV,
		canonical_name = AI_CANONNAME,
		configured_address = AI_ADDRCONFIG,
		v4mapped = AI_V4MAPPED,

		all = AI_ALL,
		idn = AI_IDN,
		canonical_idn = AI_CANONIDN
	};
	//*/


	class span {
	public:
		using iterator = buffer::const_iterator;
	private:
		iterator begin;
		iterator end;
	public:
		iterator at;

		inline span(const span& b, size_t offset = 0) : begin(b.begin), end(b.end), at(b.at + offset) { }
		// inline span(span&& b, size_t offset = 0) : begin(buf.cbegin()), end(b.end), at(b.at + offset) { }
		inline span(const buffer& buf) : begin(buf.cbegin()), end(buf.cend()), at(buf.cbegin()) { }
		// inline span(buffer&& buf) : begin(buf.cbegin()), end(buf.cend()), at(buf.cbegin()) { }

		inline iterator cbegin() const { return begin; };
		inline iterator cend() const { return end; };

		inline operator bool() const { return at < end; }
		inline bool operator!() const { return at >= end; }

		inline span& operator=(const buffer& buf) {
			begin = buf.cbegin();
			end = buf.cend();
			at = buf.cbegin();
			return *this;
		}
		inline span& operator=(const span& buf) {
			begin = buf.begin;
			end = buf.end;
			at = buf.at;
			return *this;
		}
	};

	// close only if it is a socket
	inline int close(socket_t fd) {
		if (is_socket(fd)) {
			errno = ENOTSOCK;
			return -1;
		}
		return ::close((int)fd);
	}

	inline socket_t as_socket(int fd) noexcept { return is_socket(fd) ? (socket_t)fd : socket_t::invalid; }
	inline socket_t as_socket(socket_t sock) noexcept { return is_socket(sock) ? sock : socket_t::invalid; }

	inline socket_t to_socket(int fd) {
		if (!is_socket(fd))
			throw std::system_error(ENOTSOCK, std::system_category(), std::to_string(fd));
		return (socket_t)fd;
	}
	inline socket_t to_socket(socket_t sock) {
		if (!is_socket(sock))
			throw std::system_error(ENOTSOCK, std::system_category(), std::to_string((int)sock));
		return sock;
	}

	// using addrinfo = std::shared_ptr<struct addrinfo>;
	net::address resolve(std::string address, const int socktype);
	//uint16_t sa_getport(struct sockaddr* addr);
	//void sa_setport(struct sockaddr* addr, uint16_t port);

	std::string sockname(net::socket_t socket);
	std::string peername(net::socket_t socket);

	class gai_category : public std::error_category {
	public:
		~gai_category() override { }

		const char* name() const noexcept override;
		std::string message(int code) const noexcept override;

		std::error_condition default_error_condition(int code) const noexcept override;
		bool equivalent(int code, const std::error_condition& condition) const noexcept override;
		bool equivalent(const std::error_code& code, int condition) const noexcept override;
	};


	// ////////////////////////////////////////////////////////////////////////
	// TCP ////////////////////////////////////////////////////////////////////
	// ////////////////////////////////////////////////////////////////////////
	
	
	class stream;
	class listener;

	class listener {
	private: socket_t fd;
		inline listener(socket_t sock) : fd(is_listening(sock) ? sock : socket_t::invalid) {
			if (!is_listening(sock))
				throw std::system_error(EINVAL, std::generic_category(), std::to_string((int)sock));
		};
	public:
		// throws if not a valid socket (listening SOCK_STREAM)
		listener(address name, uint16_t port = 0, int backlog = 5);
		listener(std::string address = "", uint16_t port = 0, int backlog = 5);
//		listener(address address = address::any, int backlog = 5);
		inline listener(listener&& other) : fd(other.fd) { other.fd = socket_t::invalid; }

		inline listener& operator=(listener&& other) {
			fd = other.fd;
			other.fd = socket_t::invalid;
			return *this;
		}

		inline ~listener() {
			if (fd != socket_t::invalid)
				::close((int)fd);
			fd = socket_t::invalid;
		}

		stream accept();

		inline explicit operator bool() noexcept { return fd != socket_t::invalid; }
		inline explicit operator int()  noexcept { return (int)fd; }
		inline explicit operator socket_t() noexcept { return fd; }
		inline explicit operator address() { return address((int)fd); }
	};

	class stream {
	private: socket_t fd;
		friend stream listener::accept();
		inline stream(socket_t sock) : fd(is_stream(sock) ? sock : socket_t::invalid) {
			if (!is_stream(sock))
				throw std::system_error(EINVAL, std::generic_category(), std::to_string((int)sock));
		};
	public:
		// only way to obtain an invalid SOCK_STREAM socket without throwing
		inline stream() noexcept : fd(socket_t::invalid) { };

		// throws if not a valid socket (not listening SOCK_STREAM)
		// stream(int fd);
		stream(address peer, uint16_t port = 0);
		stream(std::string address, uint16_t port = 0);
		inline stream(stream&& other) : fd(other.fd) { other.fd = socket_t::invalid; }
		// stream(listener& server);

		inline stream& operator=(stream&& other) {
			fd = other.fd;
			other.fd = socket_t::invalid;
			return *this;
		}

		inline ~stream() {
			shutdown(); 
			close(fd);
			fd = socket_t::invalid;
		}

		inline address peer() {
			net::address peer;
			socklen_t peer_len = sizeof(peer);
			if (getpeername((int)fd, (struct sockaddr*)&peer, &peer_len) == -1)
				throw std::system_error(errno, std::system_category(), "no peer");
		}

		void shutdown_read();
		void shutdown_write();
		inline void shutdown() { shutdown_read(); shutdown_write(); }

		inline explicit operator bool() noexcept { return fd != socket_t::invalid; }
		inline explicit operator int()  noexcept { return (int)fd; }
		inline explicit operator socket_t() noexcept { return fd; }
		inline explicit operator address() { return address((int)fd); }

	};



	inline listener listen(std::string address = "", uint16_t port = 0, int backlog = 5) {
		return listener(address, port, backlog);
	}

	inline stream connect(std::string address, uint16_t port = 0) {
		return stream(address, port);
	}


	// ////////////////////////////////////////////////////////////////////////
	// UDP ////////////////////////////////////////////////////////////////////
	// ////////////////////////////////////////////////////////////////////////

	class datagram;

	class message {
	private:
		datagram& dgram;
		const address& addr;

		inline message(datagram& dgram, const address& addr) : dgram(dgram), addr(addr) { }
		friend class datagram;

	public:
		inline message(message& other) : dgram(other.dgram), addr(other.addr) { }
		// ~message();

		message& operator<<(buffer& in);
	};

	class datagram {
	private: socket_t fd;
	public:
		// throws if not a valid socket (SOCK_DGRAM)
		// datagram(int fd);
		// datagram(socket_t fd);
		datagram(address name, uint16_t port = 0);
		datagram(std::string address = "", uint16_t port = 0);
		datagram(family family); // unbound socket

		inline datagram(datagram&& other) noexcept : fd(other.fd) {
			other.fd = socket_t::invalid;
		}

		inline datagram& operator=(datagram&& other) noexcept {
			fd = other.fd;
			other.fd = socket_t::invalid;
			return *this;
		}
		inline ~datagram() {
			if (fd != socket_t::invalid)
				close(fd);
			fd = socket_t::invalid;
		}

		// for multicast
		void multicast_setup(std::string interface = ""); // required for sending multicast packets
		void multicast_setup(const address& interface); // required for sending multicast packets
		void multicast_loop(bool active);
		void subscribe(const address& multicast, const address& local = any_ipv4);
		void unsubscribe(const address& multicast);
		
		inline void subscribe(std::string address) {
			net::address multicast(address);
			subscribe(multicast);
		}
		inline void unsubscribe(std::string address) {
			net::address multicast(address);
			unsubscribe(multicast);
		}

		inline message operator[](const address& address) { return message(*this, address); }

		address operator>>(buffer& out);

		inline explicit operator bool() noexcept { return fd != socket_t::invalid; }
		inline explicit operator int()  noexcept { return (int)fd; }
		inline explicit operator socket_t() noexcept { return fd; }
		inline explicit operator address() { return address((int)fd); }
	};


	///////////////////////////////////////
	// huge block of extract and expand: //
	///////////////////////////////////////


	// extract
	template<typename Type>
	struct extract {
		using type = Type;
		Type operator()(span& data);
	};

	template<typename Type>
	struct expand {
		using type = Type;
		buffer& operator()(buffer& data, Type value);
	};

	// extract
	template<typename integer_t>
	struct extract_integer {
		integer_t operator()(span& data) {
			integer_t value = 0;
			if (sizeof(integer_t) > (size_t)(data.cend() - data.at))
				throw std::out_of_range("not enough bytes");

			if constexpr (sizeof(integer_t) >= 8) value |= (uint64_t) ((*data.at++ & 0xFFuLL) << 56ll);
			if constexpr (sizeof(integer_t) >= 7) value |= (uint64_t) ((*data.at++ & 0xFFuLL) << 48ll);
			if constexpr (sizeof(integer_t) >= 6) value |= (uint64_t) ((*data.at++ & 0xFFuLL) << 40ll);
			if constexpr (sizeof(integer_t) >= 5) value |= (uint64_t) ((*data.at++ & 0xFFuLL) << 32ll);
			if constexpr (sizeof(integer_t) >= 4) value |= (uint32_t) ((*data.at++ & 0xFFuLL) << 24ll);
			if constexpr (sizeof(integer_t) >= 3) value |= (uint32_t) ((*data.at++ & 0xFFuLL) << 16ll);
			if constexpr (sizeof(integer_t) >= 2) value |= (uint16_t) ((*data.at++ & 0xFFuLL) <<  8ll);
			if constexpr (sizeof(integer_t) >= 1) value |= (uint8_t )  (*data.at++ & 0xFFuLL);

			return value;
		}
	};

	template<typename integer_t, typename decimal_t>
	struct extract_decimal {
		decimal_t operator()(span& data) {
			union {
				integer_t _;
				decimal_t ue;
			} val = { extract_integer<integer_t>{}(data) };
			return val.ue;
		}
	};

	template<> struct extract<int8_t>   : extract_integer<int8_t> { };
	template<> struct extract<int16_t>  : extract_integer<int16_t> { };
	template<> struct extract<int32_t>  : extract_integer<int32_t> { };
	template<> struct extract<int64_t>  : extract_integer<int64_t> { };
	template<> struct extract<uint8_t>  : extract_integer<uint8_t> { };
	template<> struct extract<uint16_t> : extract_integer<uint16_t> { };
	template<> struct extract<uint32_t> : extract_integer<uint32_t> { };
	template<> struct extract<uint64_t> : extract_integer<uint64_t> { };
	template<> struct extract<float >   : extract_decimal<uint32_t, float > { };
	template<> struct extract<double>   : extract_decimal<uint64_t, double> { };


	// expand
	template<typename integer_t>
	struct expand_integer {
		buffer& operator()(buffer& data, integer_t value) {
			if constexpr (sizeof(integer_t) >= 8) data.push_back((uint8_t) (value >> 56ll));
			if constexpr (sizeof(integer_t) >= 7) data.push_back((uint8_t) (value >> 48ll));
			if constexpr (sizeof(integer_t) >= 6) data.push_back((uint8_t) (value >> 40ll));
			if constexpr (sizeof(integer_t) >= 5) data.push_back((uint8_t) (value >> 32ll));
			if constexpr (sizeof(integer_t) >= 4) data.push_back((uint8_t) (value >> 24ll));
			if constexpr (sizeof(integer_t) >= 3) data.push_back((uint8_t) (value >> 16ll));
			if constexpr (sizeof(integer_t) >= 2) data.push_back((uint8_t) (value >> 8ll));
			if constexpr (sizeof(integer_t) >= 1) data.push_back((uint8_t) (value));

			return data;
		}
	};

	template<typename integer_t, typename decimal_t>
	struct expand_decimal {
		buffer& operator()(buffer& data, decimal_t value) {
			union {
				decimal_t _;
				integer_t ue;
			} val = { value };
			return expand_integer<integer_t>{}(data, val.ue);
		}
	};

	template<> struct expand<int8_t>   : expand_integer<int8_t> { };
	template<> struct expand<int16_t>  : expand_integer<int16_t> { };
	template<> struct expand<int32_t>  : expand_integer<int32_t> { };
	template<> struct expand<int64_t>  : expand_integer<int64_t> { };
	template<> struct expand<uint8_t>  : expand_integer<uint8_t> { };
	template<> struct expand<uint16_t> : expand_integer<uint16_t> { };
	template<> struct expand<uint32_t> : expand_integer<uint32_t> { };
	template<> struct expand<uint64_t> : expand_integer<uint64_t> { };
	template<> struct expand<float >   : expand_decimal<uint32_t, float > { };
	template<> struct expand<double>   : expand_decimal<uint64_t, double> { };

	template<> struct expand<buffer> {
		buffer& operator()(buffer& data, buffer& value) {
			data.insert(data.end(), value.cbegin(), value.cend());
			return data;
		}
	};

	template<> struct expand<std::string> {
		buffer& operator()(buffer& data, std::string& value) {
			auto end = value.find('\0');
			if (end == std::string::npos)
				end = value.cend() - value.cbegin();
			data.insert(data.end(), value.cbegin(), value.cbegin() + end);
			data.insert(data.end(), '\0');
			return data;
		}
	};

}

/*
inline net::address_flags operator|(net::address_flags a, net::address_flags b) {
	return (net::address_flags)((int)a | (int)b);
}
//*/

net::stream& operator>>(net::stream& in, net::buffer& out); // recv
net::stream& operator<<(net::stream& out, net::buffer& in); // send


template<typename Type>
net::buffer& operator<<(net::buffer& data, Type value) {
	return net::expand<Type>{}(data, value);
}

template<typename Type>
net::span operator>>(net::span data, Type& value) {
	value = net::extract<Type>{}(data);
	return data;
}

net::span operator>>(net::span data, net::buffer& value);


#endif /* net_hpp */


/*//////////////////////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////////*/


#if defined(net_cpp) && !defined(implement_net_cpp)
#define implement_net_cpp

#include <cstring>

// #include <iostream>
#include <memory>

#include <arpa/inet.h>
#include <ifaddrs.h>
#include <net/if.h>
#include <netdb.h>
#include <sys/stat.h>
#include <sys/types.h>


const net::address net::any_ipv4(INADDR_ANY);
const net::address net::loopback_ipv4(INADDR_LOOPBACK);
const net::address net::broadcast_ipv4(INADDR_BROADCAST);

const net::address net::any_ipv6(in6addr_any);
const net::address net::loopback_ipv6(in6addr_loopback);

static std::string family_name(net::family family) {
	switch(family) {
	case net::family::inet4: return "ipv4";
	case net::family::inet6: return "ipv6";
	case net::family::local: return "unix";
	case net::family::unspecified: return "unknown";
	default: return "unsupported";
	}
}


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



net::unix_address net::local_address(std::string path, socklen_t& length) {
	length = offsetof(struct sockaddr_un, sun_path) + path.size() + 1;
	void* storage = new char[length];
	struct sockaddr_un* ptr = static_cast<struct sockaddr_un*>(storage);

	ptr->sun_family = AF_LOCAL;
	memcpy(ptr->sun_path, path.data(), path.size());
	ptr->sun_path[path.size()] = '\0';

	return std::make_tuple(length, std::shared_ptr<struct sockaddr_un>(ptr));
}


/*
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
//*/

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
	*this = net::resolve(address, 0);
	if (port && !this->port())
		this->port(port);
}

static std::string cannot_convert_sockaddr(net::family from, net::family to) {
	std::string from_name = "";
	std::string to_name = "";

	switch(from) {
	case net::family::inet4:  from_name = "sockaddr_in"; break;
	case net::family::inet6: from_name = "sockaddr_in6"; break;
	case net::family::local: from_name = "sockaddr_un"; break;
	default: from_name = "unkown address type"; break;
	}

	switch(to) {
	case net::family::inet4:  to_name = "sockaddr_in"; break;
	case net::family::inet6: to_name = "sockaddr_in6"; break;
	case net::family::local: to_name = "sockaddr_un"; break;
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
	if (family == net::family::inet4) {
		v4.sin_family = (sa_family_t) family;
		return v4;
	}
	throw std::domain_error(cannot_convert_sockaddr(family, net::family::inet4));
}
net::address::operator struct sockaddr_in6() {
	if (family == net::family::inet6) {
		v6.sin6_family = (sa_family_t)family;
		return v6;
	}
	if (family == net::family::inet4) {
		// map to v6
		in_port_t port = v4.sin_port;
		in_addr_t addr = v4.sin_addr.s_addr;
			v6.sin6_family = (sa_family_t)net::family::inet6;
			v6.sin6_port = port;
			v6.sin6_flowinfo = 0;
			v6.sin6_addr = map4to6(addr);
			v6.sin6_scope_id = 0;
		return v6;
	}

	throw std::domain_error(cannot_convert_sockaddr(family, net::family::inet6));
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

// std::string net::address_to_string(const net::address& addr) {
net::address::operator std::string() const {
	std::string address(5 + sizeof(struct sockaddr_un), '\0');

	switch(family) {
	case net::family::inet4:
		address = inet_ntop(AF_INET, &v4.sin_addr, address.data(), address.size()-1);
		if (v4.sin_port)
			address += ':' + std::to_string(ntohs(v4.sin_port));
		return address;
	case net::family::inet6:
		address = inet_ntop(AF_INET6, &v6.sin6_addr, address.data(), address.size()-1);
		if (v6.sin6_port)
			address += ':' + std::to_string(ntohs(v6.sin6_port));
		return address;
	}
	throw std::domain_error("unsupported family " + family_name(family));
}

net::address::address(struct sockaddr* addr) : family(net::family::unspecified) {
	if (!addr) return;
	family = (net::family)addr->sa_family;
	switch(family) {
	case net::family::inet4:
		v4 = *(struct sockaddr_in*)addr;
		family = net::family::inet4;
		break;
	case net::family::inet6:
		v6 = *(struct sockaddr_in6*)addr;
		family = net::family::inet6;
		break;
	default:
		family = net::family::unspecified;
	}
}
net::address::address(struct sockaddr* addr, socklen_t length) : family(net::family::unspecified) {
	if (!addr) return;
	family = (net::family)addr->sa_family;
	switch(family) {
	case net::family::inet4:
		v4 = *(struct sockaddr_in*)addr;
		family = net::family::inet4;
		break;
	case net::family::inet6:
		v6 = *(struct sockaddr_in6*)addr;
		family = net::family::inet6;
		break;
	default:
		family = net::family::unspecified;
	}
}




static std::string extract_port(std::string& name);

static thread_local struct sockaddr_storage ai_addr;
net::address net::resolve(std::string address, const int socktype) {
	struct addrinfo hints = {0};
	struct addrinfo *list = NULL;
	struct addrinfo *info = NULL;

	struct sockaddr *addr = (struct sockaddr*)&ai_addr;
	std::string portstr = extract_port(address);
	const char* ports = portstr.empty() ? NULL : portstr.c_str();
	const char* hosts = address.empty() ? NULL : address.c_str();

	//cleanup info_cleanup([&list](){if (list) freeaddrinfo(list);});
	//cleanup info_cleanup([&list](){if (list) cleanup_addrinfo(list);});

	hints.ai_flags = AI_NUMERICSERV | AI_V4MAPPED | AI_ADDRCONFIG;
	hints.ai_family = AF_UNSPEC;
	hints.ai_socktype = socktype;

	if (ports == NULL && hosts == NULL)
		return net::address();

	int gaierr = getaddrinfo(hosts, ports, &hints, &list);
	if (gaierr) {
		if (gaierr == EAI_SYSTEM)
			throw std::system_error(errno, std::system_category(), gai_strerror(gaierr));
		throw std::system_error(gaierr, net::gai_category(), "cannot get address info");
	}
	
	std::unique_ptr<struct addrinfo, decltype(freeaddrinfo)*>
		finalize_list{list, freeaddrinfo};

	for (info = list; info; info = info->ai_next)
		if (!socktype || info->ai_socktype == socktype)
			break;

	if (!info || !info->ai_addr)
		throw std::system_error(EAI_NONAME, net::gai_category(), "no host found");

	switch(info->ai_family) {
	case AF_INET:  return net::address(*(struct sockaddr_in *)info->ai_addr);
	case AF_INET6: return net::address(*(struct sockaddr_in6*)info->ai_addr);
	default:
		throw std::system_error(EAI_NONAME, net::gai_category(), "no host found for address family");
	}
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
		name.erase(0,1);
	}
	return port;
}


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

net::listener::listener(net::address name, uint16_t port, int backlog) {
	if (port && !name.port())
		name.port(port);

	struct sockaddr* saddr = (struct sockaddr*) &name;

	int sock = socket((sa_family_t)name.family, SOCK_STREAM, 0);
	if (sock < 0)
		throw std::system_error(errno, std::system_category(), "could not create socket");

	if (bind(sock, saddr, sizeof(name)))
		throw std::system_error(errno, std::system_category(), "could not bind");

	if (::listen(sock, backlog))
		throw std::system_error(errno, std::system_category(), "could not listen");

	fd = (net::socket_t)sock;
}
net::listener::listener(std::string address, uint16_t port, int backlog) {
	net::address name = resolve(address, SOCK_STREAM);
	if (port && !name.port())
		name.port(port);

	struct sockaddr* saddr = (struct sockaddr*) &name;

	int sock = socket((sa_family_t)name.family, SOCK_STREAM, 0);
	if (sock < 0)
		throw std::system_error(errno, std::system_category(), "could not create socket");

	if (bind(sock, saddr, sizeof(name)))
		throw std::system_error(errno, std::system_category(), "could not bind");

	if (::listen(sock, backlog))
		throw std::system_error(errno, std::system_category(), "could not listen");

	fd = (net::socket_t)sock;
}

net::stream net::listener::accept() {
	struct sockaddr addr;
	socklen_t length = sizeof(addr);

	socket_t sfd = (socket_t) ::accept((int)fd, &addr, &length);
	if (sfd == socket_t::invalid)
		throw std::system_error(errno, std::system_category(), "could not accept socket");

	return stream(sfd);
}

net::stream::stream(net::address peer, uint16_t port) {
	if (port && !peer.port())
		peer.port(port);

	struct sockaddr* saddr = (struct sockaddr*) &peer;

	int sock = socket((sa_family_t)peer.family, SOCK_STREAM, 0);
	if (sock < 0)
		throw std::system_error(errno, std::system_category(), "could not create socket");

	if (::connect(sock, saddr, sizeof(peer)))
		throw std::system_error(errno, std::system_category(), "could not connect");

	fd = (net::socket_t)sock;
}
net::stream::stream(std::string address, uint16_t port) {
	net::address peer = resolve(address, SOCK_STREAM);
	if (port && !peer.port())
		peer.port(port);

	struct sockaddr* saddr = (struct sockaddr*) &peer;

	int sock = socket((sa_family_t)peer.family, SOCK_STREAM, 0);
	if (sock < 0)
		throw std::system_error(errno, std::system_category(), "could not create socket");

	if (::connect(sock, saddr, sizeof(peer)))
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



bool net::is_datagram(net::socket_t fd) {
	int keep = errno;
	if (!net::is_socket(fd))
		return false;

	int type, failed;
	socklen_t length;

	length = sizeof(type);
	failed = getsockopt((int)fd, SOL_SOCKET, SO_TYPE, &type, &length);
	errno = keep;
	if (failed) return false;
	if (type != SOCK_DGRAM)
		return false;

	return true;
}

net::message& net::message::operator<<(net::buffer& in) {
	// sendmsg

	int sent = sendto((int)dgram,
		in.data(), in.size(), 0,
		(struct sockaddr*)&addr, sizeof(addr)
	);
	if (sent < 0)
		throw std::system_error(errno, std::system_category(), "sendto failed");
	if (in.size() != sent)
		throw std::system_error(EMSGSIZE, std::generic_category(), "incomplete send");

	return *this;
}

thread_local char iov_buffer[65536];
net::address net::datagram::operator>>(net::buffer& out) {
	int received = 0;
	net::address addr;
	socklen_t addr_length = sizeof(addr);

//*
	received = recvfrom((int)fd,
		iov_buffer, sizeof(iov_buffer), 0,
		(struct sockaddr*)&addr, &addr_length
	);
	if (received < 0)
		throw std::system_error(errno, std::system_category(), "recvfrom failed");

	out.clear();
	if (received != 0) {
		out.reserve(received);
		out.assign(iov_buffer, iov_buffer + received);
	}

	return addr;
/*/
	// recvmsg (unused)
	struct iovec iov = {0};
	struct msghdr message = {0};

	// prep data
	iov.iov_base = iov_buffer;
	iov.iov_len = sizeof(iov_buffer);

	message.msg_name = &addr;
	message.msg_namelen = addr_length;
	message.msg_iov = &iov;
	message.msg_iovlen = 1;
	message.msg_control = NULL;
	message.msg_controllen = 0;
	message.msg_flags = 0;

	// do actual receive
	received = recvmsg((int)*this, &message, 0);
	if (received < 0)
		throw std::system_error(errno, std::system_category(), "recvmsg failed");

	addr = addr;

	out.clear();
	if (received == 0)
		return addr;

	if (message.msg_iovlen) {
		iov = message.msg_iov[0];
		out.reserve(received);
		out.assign(iov_buffer, iov_buffer + received);
	}

	return addr;
//*/
}

net::datagram::datagram(std::string address, uint16_t port) {
	net::address name = resolve(address, SOCK_DGRAM);
	if (port && !name.port())
		name.port(port);

	struct sockaddr* saddr = (struct sockaddr*) &name;

	int sock = socket((sa_family_t)name.family, SOCK_DGRAM, 0);
	if (sock < 0)
		throw std::system_error(errno, std::system_category(), "could not create socket");

	if (bind(sock, saddr, sizeof(name)))
		throw std::system_error(errno, std::system_category(), "could not bind");

	fd = (net::socket_t)sock;
}
net::datagram::datagram(net::address name, uint16_t port) {
	if (port && !name.port())
		name.port(port);

	struct sockaddr* saddr = (struct sockaddr*) &name;

	int sock = socket((sa_family_t)name.family, SOCK_DGRAM, 0);
	if (sock < 0)
		throw std::system_error(errno, std::system_category(), "could not create socket");

	if (bind(sock, saddr, sizeof(name)))
		throw std::system_error(errno, std::system_category(), "could not bind");

	fd = (net::socket_t)sock;
}
net::datagram::datagram(net::family family) {
	int sock = socket((sa_family_t)family, SOCK_DGRAM, 0);
	if (sock < 0)
		throw std::system_error(errno, std::system_category(), "could not create socket");
	fd = (net::socket_t)sock;
}


bool is_multicast(struct sockaddr_in* addr);
bool is_multicast(struct sockaddr_in6* addr);
bool is_multicast(struct sockaddr_un* addr);

bool is_multicast(net::address addr) {
	switch(addr.family) {
	case net::family::inet4: return is_multicast(&addr.v4);
	case net::family::inet6: return is_multicast(&addr.v6);
	case net::family::local: return is_multicast(&addr.v6);
	}
	return false;
}

bool is_multicast(struct sockaddr* addr) {
	if (!addr) return false;
	switch(addr->sa_family) {
	case (sa_family_t)net::family::inet4: return is_multicast((struct sockaddr_in *)addr);
	case (sa_family_t)net::family::inet6: return is_multicast((struct sockaddr_in6*)addr);
	case (sa_family_t)net::family::local: return is_multicast((struct sockaddr_un *)addr);
	}
	return false;
}

bool is_multicast(struct sockaddr_un* addr) { return false; }
bool is_multicast(struct sockaddr_in* addr) {
	uint32_t ip = ntohl(addr->sin_addr.s_addr);
	return (ip & 0xF0000000) == 0xE0000000;
	// return ip >= 0xE0000000 && ip <= 0xEFFFFFFF;
}
bool is_multicast(struct sockaddr_in6* addr) {
	return addr->sin6_addr.s6_addr[0] == 0xff;
}



// for multicast
static std::string interface_name_of(const net::address& addr) {
	std::string name = "";
	struct ifaddrs *interfaces = nullptr;
	if (getifaddrs(&interfaces) == -1)
		throw std::system_error(errno, std::system_category(), "could not get address informations");

	std::unique_ptr<ifaddrs, void(*)(struct ifaddrs*)>
		finalize_interfaces{interfaces, freeifaddrs};

	for (; interfaces; interfaces = interfaces->ifa_next) {
		if (!interfaces->ifa_addr) continue;
		if (!interfaces->ifa_name) continue;
		if (interfaces->ifa_addr->sa_family != (sa_family_t)addr.family) continue;

		net::address ifaddr(interfaces->ifa_addr, sizeof(net::address));
		switch(addr.family) {
		case net::family::inet4: {
			if (ifaddr.v4.sin_addr.s_addr == addr.v4.sin_addr.s_addr)
				return interfaces->ifa_name;
		} break;
		case net::family::inet6: {
			const char* ifv6 = (const char*) ifaddr.v6.sin6_addr.s6_addr;
			const char* ipv6 = (const char*) addr.v6.sin6_addr.s6_addr;
			if (!std::strncmp(ifv6, ipv6, 16))
				return interfaces->ifa_name;
		} break;
		}
	}

	throw std::domain_error("no interface found for address '"+ net::address_to_string(addr) +"'");
}
static unsigned int interface_index_of(const net::address& addr) {
	try {
		std::string name = interface_name_of(addr);
		return if_nametoindex(name.c_str());
	}
	catch(std::domain_error e) {
		return 0;
	}
}
static std::invalid_argument family_dont_match(net::family socket, net::family multicast) {
	std::string what = "";
	what += "socket address family (";
	what += family_name(socket);
	what += ") != (";
	what += family_name(multicast);
	what += ") multicast address family";
	return std::invalid_argument(what);
}
void net::datagram::multicast_loop(bool active) {
	int value = 0;
	net::address name;
	socklen_t addr_len = sizeof(net::address);
	if (getsockname((int)fd, (struct sockaddr*)&name, &addr_len) == -1)
		throw std::system_error(errno, std::system_category(), "could not get socket address");

	value = active ? 1 : 0;
	switch(name.family) {
	case net::family::inet4:
		value = setsockopt((int)fd, IPPROTO_IP, IP_MULTICAST_LOOP, &value, sizeof(value));
		break;
	case net::family::inet6:
		value = setsockopt((int)fd, IPPROTO_IPV6, IPV6_MULTICAST_LOOP, &value, sizeof(value));
		break;
	}

	if (value == -1) {
		std::string what = "could not ";
		if (!active) what += "un";
		what += "set multicast loopback";
		throw std::system_error(errno, std::system_category(), what);
	}
}
static bool is_any(const net::address& addr);
void net::datagram::subscribe(const net::address& multicast, const address& interface) {
	union {
		struct ipv6_mreq ipv6;
		struct ip_mreq   ipv4;
	} mreq;
	net::address local;
	std::string address(multicast);
	socklen_t addr_len = sizeof(local);
	int fail;

	if (!is_any(interface)) {
		local = interface;
	}
	else {
		if (getsockname((int)fd, (struct sockaddr*)&local, &addr_len) == -1)
			throw std::system_error(errno, std::system_category(), "could not get socket address");
	}

	if (local.family != multicast.family)
		throw family_dont_match(local.family, multicast.family);

	switch(local.family) {
	case net::family::inet4: {
		mreq.ipv4.imr_multiaddr.s_addr = multicast.v4.sin_addr.s_addr;
		mreq.ipv4.imr_interface.s_addr = local.v4.sin_addr.s_addr;
		// when using ip_mreqn: (no imr_interface)
		// mreq.ipv4.imr_address = local.v4.sin_addr;
		// mreq.ipv4.imr_ifindex = interface_index_of(local);
		fail = setsockopt((int)fd, IPPROTO_IP, IP_ADD_MEMBERSHIP, &mreq.ipv4, sizeof(mreq.ipv4));
	} break;
	case net::family::inet6: {
		mreq.ipv6.ipv6mr_multiaddr = multicast.v6.sin6_addr;
		mreq.ipv6.ipv6mr_interface = interface_index_of(local);;
		fail = setsockopt((int)fd, IPPROTO_IPV6, IPV6_ADD_MEMBERSHIP, &mreq.ipv4, sizeof(struct ip_mreqn));
	} break;
	default: throw std::domain_error("cannot join multicast on anything but IPv4 or IPv6");
	}

	if (fail == -1)
		throw std::system_error(errno, std::system_category(), "could not subscribe to " + address);
}
void net::datagram::unsubscribe(const net::address& multicast) {
	union {
		struct ipv6_mreq ipv6;
		struct ip_mreqn  ipv4;
	} mreq;
	std::string address(multicast);
	net::address local;
	socklen_t addr_len = sizeof(buffer);
	int fail;

	if (getsockname((int)fd, (struct sockaddr*)&local, &addr_len) == -1)
		throw std::system_error(errno, std::system_category(), "could not get socket address");

	if (local.family != multicast.family)
		throw family_dont_match(local.family, multicast.family);

	switch(local.family) {
	case net::family::inet4: {
		mreq.ipv4.imr_multiaddr = multicast.v4.sin_addr;
		mreq.ipv4.imr_address = local.v4.sin_addr;
		mreq.ipv4.imr_ifindex = interface_index_of(local);
		fail = setsockopt((int)fd, IPPROTO_IP, IP_DROP_MEMBERSHIP, &mreq.ipv4, sizeof(struct ip_mreqn));
	} break;
	case net::family::inet6: {
		mreq.ipv6.ipv6mr_multiaddr = multicast.v6.sin6_addr;
		mreq.ipv6.ipv6mr_interface = interface_index_of(local);;
		fail = setsockopt((int)fd, IPPROTO_IPV6, IPV6_DROP_MEMBERSHIP, &mreq.ipv6, sizeof(struct ipv6_mreq));
	} break;
	default: throw std::domain_error("cannot join multicast on anything but IPv4 or IPv6");
	}

	if (fail == -1)
		throw std::system_error(errno, std::system_category(), "could not subscribe to " + address);
}
void net::datagram::multicast_setup(std::string address) {
	net::address local = net::resolve(address, SOCK_DGRAM);
	multicast_setup(local);
}
void net::datagram::multicast_setup(const net::address& local) {
	int fail = 0;
	if (is_any(local)) {
		socklen_t addr_len = sizeof(net::address);
		if (getsockname((int)fd, (struct sockaddr*)&local, &addr_len) == -1)
			throw std::system_error(errno, std::system_category(), "could not get socket address");
	}

	switch(local.family) {
	case net::family::inet4: {
		struct in_addr ipv4 = local.v4.sin_addr;
		fail = setsockopt((int)fd, IPPROTO_IP, IP_MULTICAST_IF, &ipv4, sizeof(struct in_addr));
	} break;
	case net::family::inet6: {
		int interface_index = interface_index_of(local);
		fail = setsockopt((int)fd, IPPROTO_IPV6, IPV6_MULTICAST_IF, &interface_index, sizeof(int));
	} break;
	default: throw std::domain_error("cannot join multicast on anything but IPv4 or IPv6");
	}

	if (fail == -1)
		throw std::system_error(errno, std::system_category(), "could not setup interface");
}

bool ipv6_addr_equal(const struct in6_addr& a, const struct in6_addr& b) {
	for (std::size_t i = 0; i < 16; ++i)
		if (a.s6_addr[i] != b.s6_addr[i])
			return false;
	return true;
}

static bool is_any(const net::address& addr) {
	switch(addr.family) {
	case net::family::inet4: return addr.v4.sin_addr.s_addr == INADDR_ANY;
	case net::family::inet6: return ipv6_addr_equal(addr.v6.sin6_addr, in6addr_any);
	}
	return false;
}

#endif /* implement_net_cpp */
