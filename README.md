
# net.hpp
somewhat single header file for tcp streams and udp datagrams (includes multicast support).

## Types
- `net::socket_t`: mostly internal. `enum class socket_t : int { invalid = -1 };`
- `net::address`: conveniance type to store IPv6 and IPv4 addresses (may also support AF_LOCAL, check header file)
- `net::listener`: (SOCK_STREAM) acceptor. Can prettymuch accept and thats it.
- `net::stream`: (SOCK_STREAM) streaming socket. receive and send messages... thats it.
- `net::datagram`: (SOCK_DGRAM) send and receive messages. unlinke `net::stream` auto sizes messages
- `net::message`: simply holds a `net::datagram` and a `net::address`. used to send packages.

## `net::socket_t`
Mostly used internally. A somewhat typesafe way to handle sockets. Simply an enum with only `invalid` socket defined.
Can be used for checking some information about the socket.

This is a list of functions it can be used in:
- `net::is_socket`
- `net::is_listening`
- `net::is_stream`
- `net::is_datagram`
- `net::is_`
- `net::is_`
- `net::is_`
- `net::is_`
- `net::is_`
- `net::is_`
Most functions are overloaded to use
