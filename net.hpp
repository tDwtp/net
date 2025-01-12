
#ifndef net_hpp
#define net_hpp

// C
#include <cstdint>

// C++
#include <string>
#include <vector>
#include <functional>



namespace net {
	enum class socket_t : int { invalid = -1 };
	bool is_socket(socket_t fd); // check if file descriptor is a socket
	bool is_socket(int fd); // check if file descriptor is a socket
	socket_t tcp(std::string address, uint16_t port);
	socket_t udp(std::string address, uint16_t port);

	using buffer = std::vector<uint8_t>;

	template<typename Type>
	buffer& operator<<(buffer& data, Type value);

	class span {
	public:
		buffer::const_iterator at;
		buffer::const_iterator end;

		inline span(span& b, size_t offset = 0) : at(b.at + offset), end(b.end) { }
		// inline span(span&& b, size_t offset = 0) : at(b.at + offset), end(b.end) { }
		inline span(buffer& buf) : at(buf.cbegin()), end(buf.cend()) { }
		// inline span(buffer&& buf) : at(buf.cbegin()), end(buf.cend()) { }

		inline buffer::const_iterator cbegin() { return at; };
		inline buffer::const_iterator cend() { return end; };

		inline operator bool() const { return at < end; }
		inline bool operator!() const { return at >= end; }

		inline span& operator=(buffer& buf) {
			at = buf.cbegin();
			end = buf.cend();
			return *this;
		}
		inline span& operator=(span& buf) {
			at = buf.cbegin();
			end = buf.cend();
			return *this;
		}
	};



	// huge block of extract and expand:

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
				integer_t _;
				decimal_t ue;
			} val = { expand_integer<integer_t>{}(data) };
			return val.ue;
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
		buffer& operator()(buffer& data, buffer value) {
			data.insert(data.end(), value.cbegin(), value.cend());
			return data;
		}
	};

}

template<typename Type>
net::buffer& operator<<(net::buffer& data, Type value){
	return net::expand<Type>{}(data, value);
}
template<typename Type>
net::span operator>>(net::span data, Type& value) {
	value = net::extract<Type>{}(data);
	return data;
}

net::span operator>>(net::span data, net::buffer value);

#endif /* net_hpp */
