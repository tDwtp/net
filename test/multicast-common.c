
#include "multicast-common.h"

// C
#include <errno.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


// platform
#include <arpa/inet.h>
#include <ifaddrs.h>
#include <net/if.h>
#include <sys/socket.h>
#include <sys/types.h>

// helpers
static const char* ifname_by_addr(const char* address);
static in_addr_t ifaddr_by_index(unsigned int index);

// args
char loop = 0;
char debug = 0;
struct sockaddr_in multicast_interface = {AF_INET, INADDR_ANY, 0};
struct sockaddr_in multicast_address = {AF_INET, INADDR_ANY, 0};

// conveniance
struct sockaddr*const addr    = (struct sockaddr*) &multicast_address;
const  socklen_t      addrlen = sizeof(multicast_address);


void parse_opt(const char*const opt, const char* name, int port_arg) {
	for (size_t n = 1; opt[n]; ++n) {
		switch (opt[n]) {
		case 'd': debug = 1; break; // debug == !debug; break;
		case 'l': loop = 1; break; // loop = !loop; break;
		case '?':
		case 'h': usage(stdout, name, port_arg); break;
		default: if (debug) fprintf(stderr, "error: unknown argument '%c'\n", opt[n]); break;
		}
	}
}


void parse_interface(const char* arg) {
	unsigned long long value = 0;
	unsigned int index = 0;
	char* end = NULL;
	const char* name = NULL;
	const char* addr = NULL;

	errno = 0;
	value = strtoull(arg, &end, 10);

	index = (value > UINT_MAX) || (!value) || (!end);
	if (errno || index) {
		fprintf(stderr, "error: invalid interface\n");
		exit(EXIT_FAILURE);
	}

	index = 0;
	while (end && *end) {
		end = NULL;
		index = if_nametoindex(name = arg);
		if (index || !errno) break;

		errno = 0;
		name = ifname_by_addr(arg);
		if (name == NULL) break;

		index = if_nametoindex(name);
		if (!index && errno) break;
		addr = arg;
	}

	if (errno || !name) {
		if (errno)
			perror("error: invalid interface name");
		else
			fprintf(stderr, "error: invalid interface name\n");
		exit(EXIT_FAILURE);
	}

	index = value;

	if (!addr) {
		// find address for interface
		multicast_interface.sin_addr.s_addr = ifaddr_by_index(index);
		if (multicast_interface.sin_addr.s_addr == INADDR_ANY) {
			fprintf(stderr, "error: invalid interface name\n");
			exit(EXIT_FAILURE);
		}
	} else if (inet_pton(AF_INET, addr, &multicast_interface.sin_addr) < 1) {
		fprintf(stderr, "error: invalid interface name\n");
		exit(EXIT_FAILURE);
	}
}


void parse_address(const char* arg) {
	char host[INET_ADDRSTRLEN] = {'\0'};
	const char* port = arg;
	char* end = NULL;
	unsigned long long value = 0;
	uint32_t addr = 0;

	multicast_address.sin_family = AF_INET;
	multicast_address.sin_addr.s_addr = INADDR_ANY;
	multicast_address.sin_port = 0;

	while (*port && *port != ':') port++;
	port += *port == ':';

	errno = 0;
	value = strtoull(port, &end, 10);
	if (!end || *end || value >= (1<<16)) {
		fprintf(stderr, "error: invalid port\n");
		exit(EXIT_FAILURE);
	}
	multicast_address.sin_port = htons(value);
	value = port - arg;
	strncpy(host, arg, value);
	host[value] = '\0';
	if (value) host[value-1] = '\0';
	

	if (inet_pton(AF_INET, host, &multicast_address.sin_addr) != 1) {
		fprintf(stderr, "error: invalid address\n");
		exit(EXIT_FAILURE);
	}
	addr = ntohl(multicast_address.sin_addr.s_addr);
	if ((addr & 0xF0000000) != 0xE0000000) {
		fprintf(stderr, "error: address is not a multicast address\n");
		exit(EXIT_FAILURE);
	}
}



static char if_name[IF_NAMESIZE] = {'\0'};
static const char* ifname_by_addr(const char* address) {
	struct in_addr  addr    = {INADDR_ANY};
	struct ifaddrs* ifaddrs = NULL;
	struct ifaddrs* ifaddr  = NULL;

	if (inet_pton(AF_INET, address, &addr) < 1)
		goto finalize;

	if (getifaddrs(&ifaddrs) == -1)
		goto finalize;

	for (ifaddr = ifaddrs; ifaddr; ifaddr = ifaddr->ifa_next) {
		struct sockaddr_in* if_in = (struct sockaddr_in*) ifaddr->ifa_addr;
		in_addr_t if_inaddr = INADDR_ANY;

		if (!ifaddr->ifa_addr) continue;
		if (!ifaddr->ifa_name) continue;
		if (ifaddr->ifa_addr->sa_family != AF_INET) continue;

		if_inaddr = if_in->sin_addr.s_addr;
		if (if_inaddr == addr.s_addr) {
			strncpy(if_name, ifaddr->ifa_name, IF_NAMESIZE);
			break;
		}
	}

finalize:
	if (ifaddrs)
		freeifaddrs(ifaddrs);
	if (!*if_name)
		return NULL;
	return if_name;
}


static in_addr_t ifaddr_by_index(unsigned int index) {
	in_addr_t addr = INADDR_ANY;
	struct ifaddrs* ifaddrs = NULL;
	struct ifaddrs* ifaddr  = NULL;

	if (getifaddrs(&ifaddrs) == -1)
		goto finalize;

	for (ifaddr = ifaddrs; ifaddr; ifaddr = ifaddr->ifa_next) {
		if (!ifaddr->ifa_addr) continue;
		if (!ifaddr->ifa_name) continue;
		if (ifaddr->ifa_addr->sa_family != AF_INET) continue;

		if (index == if_nametoindex(ifaddr->ifa_name)) {
			addr = ((struct sockaddr_in*)ifaddr->ifa_addr)->sin_addr.s_addr;
			break;
		}
	}

finalize:
	if (ifaddrs)
		freeifaddrs(ifaddrs);
	return addr;
}


void usage(FILE*out, const char* name, int port_arg) {
	const char* port = ":<port>";
	const char* interface = "";
	const char* multicast = "";
	
	switch(port_arg) {
	case 1: interface = port; break;
	case 2: multicast = port; break;
	default: break;
	}
	fprintf(out,
		"usage: %s [-dlh?] <interface>%s <multicast>%s\n",
		name, interface, multicast
	);
}

char straddr_buffer[INET6_ADDRSTRLEN + 8]; // strlen("[]:65536") == 6
const char* straddr(const struct sockaddr* address) {
	const char* fail = NULL;
	struct sockaddr_in * ipv4 = (struct sockaddr_in *)address;
	struct sockaddr_in6* ipv6 = (struct sockaddr_in6*)address;
	size_t at = 0;

	switch(address->sa_family) {
	case AF_INET:
		fail = inet_ntop(address->sa_family,
			&ipv4->sin_addr,
			straddr_buffer, sizeof(straddr_buffer)
		);
		break;
	case AF_INET6:
		fail = inet_ntop(address->sa_family,
			&ipv6->sin6_addr,
			straddr_buffer, sizeof(straddr_buffer)
		);
		break;
	break;
	default: return "unsupported address-family";
	}

	if (!fail) return "could not stringify address";
	while(at < sizeof(straddr_buffer) && straddr_buffer[at]) at++;

	switch(address->sa_family) {
	case AF_INET:
		if (ipv4->sin_port)
			snprintf(straddr_buffer + at, sizeof(straddr_buffer) - at,
				":%hu", (unsigned)ntohs(ipv4->sin_port)
			);
		break;
	case AF_INET6:
		if (ipv6->sin6_port)
			snprintf(straddr_buffer + at, sizeof(straddr_buffer) - at,
				":%hu", (unsigned)ntohs(ipv6->sin6_port)
			);
		break;
	default: return "unsupported address-family";
	}

	return straddr_buffer;
}

