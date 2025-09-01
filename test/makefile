
all: run mc


mc: mc-sendto mc-listen

mc-sendto: multicast-sender.c mc-common.o
	gcc -o "$@" $^

mc-listen: multicast-receiver.c mc-common.o
	gcc -o "$@" $^
mc-common.o: multicast-common.c multicast-common.h
	gcc -c -o "$@" "$<"


run: test.cpp net.o
	g++ -o "$@" $^


net.o: ../net.hpp
	g++ -Dnet_cpp -xc++ -c -o "$@" "$<"

