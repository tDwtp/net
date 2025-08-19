
#include "net.hpp"

namespace net {

	class datagram;

	bool is_datagram(socket_t sock);

	// datagram bind(std::string address = "", uint16_t port = 0); // use empty address to auto bind when sending

	class datagram {
	private: socket_t fd;
	public:
		// throws if not a valid socket (SOCK_DGRAM)
		// datagram(int fd);
		// datagram(socket_t fd);
		datagram(std::string address = "", uint16_t port = 0);
		inline datagram(datagram&& other) : fd(other.fd) { other.fd = socket_t::invalid; }

		inline datagram& operator=(datagram&& other) {
			fd = other.fd;
			other.fd = socket_t::invalid;
			return *this;
		}
		inline ~datagram() {
			if (fd != socket_t::invalid)
				::close((int)fd);
			fd = socket_t::invalid;
		}

		// for multicast
		void subscribe(std::string address, uint16_t port = 0);
		void unsubscribe(std::string address, uint16_t port = 0);

		explicit operator bool() noexcept { return fd != socket_t::invalid; }
		explicit operator int()  noexcept { return (int)fd; }
		explicit operator socket_t() noexcept { return fd; }
	};

	class multicast {
	private: socket_t fd;
	public:
			multicast(std::string interface, std::string address, uint16_t port = 0);
	};


}
