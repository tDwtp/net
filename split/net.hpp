
#ifndef net_hpp
#define net_hpp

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

#define NET_SUPPORT_UNIX_ADDRESSES 0

namespace net {

	// set to true to support local addresses
	const bool SUPPORT_UNIX_ADDRESSES = NET_SUPPORT_UNIX_ADDRESSES;

	std::shared_ptr<struct sockaddr> unix_address(std::string path, socklen_t& length);

	union address {
		sa_family_t family;   // always valid
		struct sockaddr_in v4;
		struct sockaddr_in6 v6;
#if NET_SUPPORT_UNIX_ADDRESSES
		struct sockaddr_un local;
#endif

		inline address() : family(AF_UNSPEC) { }

		inline address(struct sockaddr_in native) : v4(native) { family = AF_INET; }
		inline address(struct in_addr address, uint16_t port = 0) : family(AF_INET) {
			v4.sin_port = htons(port);
			v4.sin_addr = address;
		}
		inline address(in_addr_t address, uint16_t port = 0) : family(AF_INET) {
			v4.sin_port = htons(port);
			v4.sin_addr.s_addr = address;
		}
		inline address(struct sockaddr_in6 native) : v6(native) { family = AF_INET6; }
		inline address(struct in6_addr address, uint16_t port = 0) : family(AF_INET6) {
			v6.sin6_port = htons(port);
			v6.sin6_flowinfo = 0;
			v6.sin6_addr = address;
			v6.sin6_scope_id = 0;
		}
		address(std::string address = "", uint16_t port = 0); // can make AF_UNIX/AF_LOCAL ???

		explicit operator struct sockaddr_in();
		explicit operator struct sockaddr_in6();
		explicit operator struct sockaddr_un();
	};

	using buffer = std::vector<uint8_t>;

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
		/*
		inline span& operator=(span buf) {
			begin = buf.begin;
			end = buf.end;
			at = buf.at;
			return *this;
		}
		//*/
	};

	enum class socket_t : int { invalid = -1 };

	// check if file descriptor is a socket
	bool is_socket(int fd) noexcept;
	inline bool is_socket(socket_t fd) noexcept { return is_socket((int)fd); }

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

	struct addrinfo resolve(std::string address, const int socktype);
	uint16_t sa_getport(struct sockaddr* addr);
	void sa_setport(struct sockaddr* addr, uint16_t port);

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

}
#endif /* net_hpp */
