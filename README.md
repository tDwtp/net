# net
networking in c++ with bytes

Note: check the header for the shift operators.
Documentation is currently lacking as it is a work in progress.

## `net::socket_t`
holds either `net::socket_t::invalid` or a file descriptor (hopefully pointing to a socket).

## `net::is_socket(int fd)` `net::is_socket(net::socket_t fd)`
check if `fd` is a socket.

## `net::socket_t tcp(std::string address, uint16_t port = 0)`
open a tcp connection to resolved `address` (optional default port `port`).

## `net::socket_t udp(std::string address, uint16_t port = 0)`
open a udp connection to resolved `address` (optional default port `port`).

## `net::buffer`
byte buffer to read and write data from/to a `net::socket_t`

## `net::span`
Helper to read data from a `net::buffer`.
Holds the ending position in a `net::buffer` (`end`) as well as a current position (`at`).
