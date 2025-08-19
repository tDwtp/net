
#include "net.hpp"

namespace net {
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

