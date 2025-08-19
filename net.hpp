
#ifndef net_hpp
#define net_hpp

// C
#include <cstdint>

// C++
#include <stdexcept>
#include <system_error>
#include <string>
#include <vector>


// Platform
#include <unistd.h>

namespace net {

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


	class stream;
	class connection;
	class listener;
	class datagram;

	connection connect(std::string address, uint16_t port = 0);
	listener listen(std::string address = "", uint16_t port = 0);
	datagram bind(std::string address = "", uint16_t port = 0); // use empty address to auto bind when sending

	bool is_listening(socket_t sock);
	bool is_datagram(socket_t sock);
	bool is_stream(socket_t sock);
	bool is_connected(socket_t sock);

	class listener {
	private: socket_t fd;
		inline listener(socket_t sock) : fd(is_listening(sock) ? sock : socket_t::invalid) {
			if (!is_listening(sock))
				throw std::system_error(EINVAL, std::generic_category(), std::to_string((int)sock));
		};
		friend listener listen(std::string, uint16_t);
	public:
		// throws if not a valid socket (listening SOCK_STREAM)
		listener(std::string address = "", uint16_t port = 0);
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

		explicit operator bool() noexcept { return fd != socket_t::invalid; }
		explicit operator int()  noexcept { return (int)fd; }
		explicit operator socket_t() noexcept { return fd; }
	};

	class connection {
	private: socket_t fd;
		friend connection connect(std::string, uint16_t);
		stream(socket_t sock);
	public:
		// only way to obtain an invalid SOCK_STREAM socket
		inline stream() : fd(socket_t::invalid) {};
		inline stream(listener& server) : fd(socket_t::invalid) {
			fd = ::accept();
		};

		// throws if not a valid socket (not listening SOCK_STREAM)
		// stream(int fd);
		stream(std::string address, uint16_t port = 0);
		inline stream(stream&& other) : fd(other.fd) { other.fd = socket_t::invalid; }

		inline stream& operator=(stream&& other) {
			fd = other.fd;
			other.fd = socket_t::invalid;
			return *this;
		}

		inline ~stream() {
			if (fd != socket_t::invalid) {
				shutdown(); 
				::close((int)fd);
			}
			fd = socket_t::invalid;
		}

		void shutdown_read();
		void shutdown_write();
		inline void shutdown() { shutdown_read(); shutdown_write(); }

		explicit operator bool() noexcept { return fd != socket_t::invalid; }
		explicit operator int()  noexcept { return (int)fd; }
		explicit operator socket_t() noexcept { return fd; }

		inline stream& operator=(listener& server) {
			
			int client = ::accept((int)server, nullptr, 0);
		}
	};

	class stream_copy : private stream {
		
		inline ~stream() { fd = socket_t::invalid; }
	};

	class datagram {
	private: socket_t fd;
	public:
		// throws if not a valid socket (SOCK_DGRAM)
		datagram(int fd);
		datagram(socket_t fd);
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



	// huge block of extract and expand:

	// extract
	template<typename Type>
	struct extract
	{
		using type = Type;
		Type operator()(span& data);
	};

	template<typename Type>
	struct expand
	{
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

	template<> struct expand<buffer>
	{
		buffer& operator()(buffer& data, buffer& value) {
			data.insert(data.end(), value.cbegin(), value.cend());
			return data;
		}
	};

	template<> struct expand<std::string>
	{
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

// const net::socket_t operator<<(const net::socket_t socket, const net::buffer& data);

template<typename Type>
net::buffer& operator<<(net::buffer& data, Type value) {
	return net::expand<Type>{}(data, value);
}

template<typename Type>
net::span operator>>(net::span data, Type& value) {
	value = net::extract<Type>{}(data);
	return data;
}

net::span operator>>(net::span data, net::buffer value);


#endif /* net_hpp */
