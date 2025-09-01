
#ifndef multicast_h
#define multicast_h

#include <stdio.h>
#include <sys/socket.h>

// args
extern char loop;
extern char debug;
extern struct sockaddr_in multicast_interface;
extern struct sockaddr_in multicast_address;

// conveniance
extern struct sockaddr*const addr;
extern const  socklen_t      addrlen;
void usage(FILE*out, const char* name, int port_arg);
const char* straddr(const struct sockaddr* address);

// parsing
void parse_opt(const char*const opt, const char* name, int port_arg);
void parse_interface(const char* arg);
void parse_address(const char* arg);

#endif /* multicast_h */

