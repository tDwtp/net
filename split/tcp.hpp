
#ifndef tcp_hpp
#define tcp_hpp

#include "net.hpp"

#include <sys/socket.h>

// dbg
#include <iostream>


namespace net {

	class stream;
	class connection;
	class listener;

	bool is_listening(socket_t sock);
	bool is_stream(socket_t sock);
	// bool is_connected(socket_t sock);

	// connection connect(std::string address, uint16_t port = 0);
	// listener listen(std::string address = "", uint16_t port = 0, int backlog = 5);

	class listener {
	private: socket_t fd;
		inline listener(socket_t sock) : fd(is_listening(sock) ? sock : socket_t::invalid) {
			if (!is_listening(sock))
				throw std::system_error(EINVAL, std::generic_category(), std::to_string((int)sock));
		};
		// friend listener listen(std::string address, uint16_t port);
	public:
		// throws if not a valid socket (listening SOCK_STREAM)
		listener(std::string address = "", uint16_t port = 0, int backlog = 5);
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

		inline explicit operator bool() noexcept { return fd != socket_t::invalid; }
		inline explicit operator int()  noexcept { return (int)fd; }
		inline explicit operator socket_t() noexcept { return fd; }

//		explicit operator connection();
	};

	/*
	class stream {
	private: socket_t fd;
	public:
		inline stream(socket_t sock) : fd(is_stream(sock) ? sock : socket_t::invalid) {
			if (!is_stream(sock))
				throw std::system_error(EINVAL, std::generic_category(), std::to_string((int)sock));
		};
		inline stream() noexcept : fd(socket_t::invalid) {};

		explicit operator bool() noexcept { return fd != socket_t::invalid; }
		explicit operator int()  noexcept { return (int)fd; }
		explicit operator socket_t() noexcept { return fd; }
	};

	class connection {
	private: socket_t fd;
		friend connection connect(std::string address, uint16_t port);
		inline connection(socket_t sock) : fd(is_stream(sock) ? sock : socket_t::invalid) {
			if (!is_stream(sock))
				throw std::system_error(EINVAL, std::generic_category(), std::to_string((int)sock));
		};
	public:
		// only way to obtain an invalid SOCK_STREAM socket
		inline connection() noexcept : fd(socket_t::invalid) {};

		// throws if not a valid socket (not listening SOCK_STREAM)
		// stream(int fd);
		connection(std::string address, uint16_t port = 0);
		inline connection(connection&& other) : fd(other.fd) { other.fd = socket_t::invalid; }
		connection(listener& server);

		inline connection& operator=(connection&& other) {
			fd = other.fd;
			other.fd = socket_t::invalid;
			return *this;
		}

		inline ~connection() {
			shutdown(); 
			close(fd);
			fd = socket_t::invalid;
		}

		void shutdown_read();
		void shutdown_write();
		inline void shutdown() { shutdown_read(); shutdown_write(); }

		explicit operator bool() noexcept { return fd != socket_t::invalid; }
		explicit operator int()  noexcept { return (int)fd; }
		explicit operator socket_t() noexcept { return fd; }
		explicit operator stream() noexcept { return stream(fd); }

	};
	//*/

	class stream {
	private: socket_t fd;
		friend stream connect(std::string address, uint16_t port);
		inline stream(socket_t sock) : fd(is_stream(sock) ? sock : socket_t::invalid) {
			if (!is_stream(sock))
				throw std::system_error(EINVAL, std::generic_category(), std::to_string((int)sock));
		};
	public:
		// only way to obtain an invalid SOCK_STREAM socket
		inline stream() noexcept : fd(socket_t::invalid) {};

		// throws if not a valid socket (not listening SOCK_STREAM)
		// stream(int fd);
		stream(std::string address, uint16_t port = 0);
		inline stream(stream&& other) : fd(other.fd) { other.fd = socket_t::invalid; }
		stream(listener& server);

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

		void shutdown_read();
		void shutdown_write();
		inline void shutdown() { shutdown_read(); shutdown_write(); }

		explicit operator bool() noexcept { return fd != socket_t::invalid; }
		explicit operator int()  noexcept { return (int)fd; }
		explicit operator socket_t() noexcept { return fd; }

	};

}

net::stream& operator>>(net::stream& in, net::buffer& out); // recv
net::stream& operator<<(net::stream& out, net::buffer& in); // send

#endif /* tcp_hpp */
