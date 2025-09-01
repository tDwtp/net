
#include "multicast-common.h"

#include <errno.h>
#include <stdlib.h>
#include <string.h>

// Platform
#include <arpa/inet.h>
#include <unistd.h>



static char buffer[1<<16];
int main(int count, char* arg[]) {
	const int is_tty = isatty(STDIN_FILENO);
	size_t    length = 1;
	ssize_t   received = 0;
	int       result = 0;
	int       sock = -1;

	// these sockaddrs share the same memory space
	struct sockaddr_in6 remote_store;
	struct sockaddr_in* local_address = (struct sockaddr_in*)&remote_store;
	struct sockaddr* remote = (struct sockaddr*)&remote_store;
	socklen_t remote_length = sizeof(remote_store);
	struct ip_mreq group;

	if (count < 2) {
		usage(stdout, arg[0], 2);
		exit(EXIT_SUCCESS);
	}

	if (count < 3 + (*arg[1] == '-')) {
		fprintf(stderr, "not enough arguments\n");
		usage(stderr, arg[0], 2);
		exit(EXIT_FAILURE);
	}

	// parse arguments
	if (*arg[1] == '-')
		parse_opt(arg[length++], arg[0], 2);
	parse_interface(arg[length++]);
	parse_address(arg[length++]);


	// socketing
	sock = socket(AF_INET, SOCK_DGRAM, 0);
	if (sock < 0) {
		fprintf(stderr, "error: could not create client-socket\n");
		goto finalize;
	}
	if (debug) printf("info: client-socket created\n");

	local_address->sin_family = AF_INET;
	local_address->sin_port = multicast_address.sin_port;
	local_address->sin_addr.s_addr = INADDR_ANY;
	result = bind(sock, remote, remote_length);
	if (result < 0) {
		fprintf(stderr, "error: could not bind to %s\n", straddr(remote));
		goto finalize;
	}
	if (debug) printf("info: bound to %s\n", straddr(remote));

	result = setsockopt(sock, IPPROTO_IP, IP_MULTICAST_LOOP, (char*)&loop, sizeof(loop));
	if (result < 0) {
		fprintf(stderr, "error: could not %sable multicast-loopback\n", loop ? "en" : "dis");
		goto finalize;
	}
	if (debug) printf("info: %sabled multicast-loop\n", loop ? "en" : "dis");

	/*
	result = setsockopt(sock, IPPROTO_IP, IP_MULTICAST_IF, (char*)&multicast_interface.sin_addr, sizeof(multicast_interface.sin_addr));
	if (result < 0) {
		fprintf(stderr, "error: could not set local interface\n");
		goto finalize;
	}
	if (debug) printf("info: local interface set\n");
	//*/

	group.imr_multiaddr.s_addr = multicast_address.sin_addr.s_addr;
	group.imr_interface.s_addr = multicast_interface.sin_addr.s_addr;
	result = setsockopt(sock, IPPROTO_IP, IP_ADD_MEMBERSHIP, (char*)&group, sizeof(group));
	if (result < 0) {
		fprintf(stderr, "error: could not add membership for %s\n", straddr((struct sockaddr*)&multicast_address));
		goto finalize;
	}
	if (debug) printf("info: now receiving multicast packets from %s\n", straddr((struct sockaddr*)&multicast_address));



	// main loop
	received = length = 0;
	while(!feof(stdin) && !ferror(stdin) && length >= 0) {
		remote_length = sizeof(remote);
		received = recvfrom(sock, buffer, sizeof(buffer), 0, remote, &remote_length);
		if (received < 0) break;

		if (!is_tty || debug) {
			printf("info: received %zi bytes from %s\n", received, straddr(remote));
		}
		if (received) {
			length = fwrite(buffer, sizeof(char), received, stdout);
			if (debug) printf("\n");
		}
		if (received != length)
			break;
		if (length == 1 && *buffer == '\n')
			break;
	}

	if (errno || ferror(stdout)) {
		if (ferror(stdout))
			fprintf(stderr, "error: could not read from stdin: %s\n", strerror(errno));
		if (errno)
			fprintf(stderr, "error: sendto failed: %s\n", strerror(errno));
		goto finalize;
	}
	if (received != length) {
		fprintf(stderr, "error: could not write all data\n");
		goto finalize;
	}

	close(sock);
	sock = -1;
	return EXIT_SUCCESS;

finalize:
	if (sock >= 0)
		close(sock);
	sock = -1;
	return EXIT_FAILURE;
}

