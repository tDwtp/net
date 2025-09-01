
#include <arpa/inet.h>
#include <ifaddrs.h>
#include <net/if.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "multicast-common.h"

static char buffer[1024];
int main(int count, char* arg[]) {
	const int is_tty = isatty(STDIN_FILENO);
	size_t    length = 1;
	int       result = 0;
	ssize_t   sent = 0;
	int       sock = -1;

	if (count < 2) {
		usage(stdout, arg[0], 1);
		exit(EXIT_SUCCESS);
	}

	if (count < 3 + (*arg[1] == '-')) {
		fprintf(stderr, "not enough arguments\n");
		usage(stderr, arg[0], 1);
		exit(EXIT_FAILURE);
	}

	// parse arguments
	if (*arg[1] == '-')
		parse_opt(arg[length++], arg[0], 1);
	parse_interface(arg[length++]);
	parse_address(arg[length++]);



	// socketing
	sock = socket(AF_INET, SOCK_DGRAM, 0);
	if (sock < 0) {
		fprintf(stderr, "error: could not create client-socket\n");
		goto finalize;
	}
	if (debug) printf("info: client-socket created\n");

	result = setsockopt(sock, IPPROTO_IP, IP_MULTICAST_LOOP, (char*)&loop, sizeof(loop));
	if (result < 0) {
		fprintf(stderr, "error: could not %sable multicast-loopback\n", loop ? "en" : "dis");
		goto finalize;
	}
	if (debug) printf("info: %sabled multicast-loop\n", loop ? "en" : "dis");

	result = setsockopt(sock, IPPROTO_IP, IP_MULTICAST_IF, (char*)&multicast_interface, sizeof(multicast_interface));
	if (result < 0) {
		fprintf(stderr, "error: could not set local interface\n");
		goto finalize;
	}
	if (debug) printf("info: local interface set %s\n", straddr((struct sockaddr*)&multicast_interface));
	if (debug) printf("info: sending to %s\n", straddr((struct sockaddr*)&multicast_address));

	if (is_tty) {
		printf("Type a message and press ^D (CTRL+D) to stop sending\n");
		fflush(stdout);
	}



	// main loop
	sent = length = 0;
	while(!feof(stdin) && !ferror(stdin) && sent >= 0) {
		if (!is_tty)
			length = fread(buffer, sizeof(char), sizeof(buffer), stdin);
		else {
			if (!fgets(buffer, sizeof(buffer)-1, stdin))
				break;
			buffer[sizeof(buffer)-1] = '\0';
			length = strlen(buffer);
		}
		if (!length)
			continue;
		if (debug) printf("info: read %zu bytes from stdin\n", length);

		sent = sendto(sock, buffer, length, 0, addr, addrlen);
		if (sent == -1) {
			break;
		}
		if (debug) printf("info: sent %zi bytes to multicast\n", sent);
		if (length != sent)
			break;
	}
	if (errno || ferror(stdin)) {
		if (ferror(stdin))
			fprintf(stderr, "error: could not read from stdin: %s\n", strerror(errno));
		if (errno)
			fprintf(stderr, "error: sendto failed: %s\n", strerror(errno));
		goto finalize;
	}
	if (sent != length) {
		fprintf(stderr, "error: could not send all data\n");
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


