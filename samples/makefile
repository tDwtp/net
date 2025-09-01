
all: udp tcp multicast

%: %.cpp net.o
	g++ -o "$@" $^

net.o: ../net.hpp
	gcc -Dnet_cpp -xc++ -c -o "$@" $^
