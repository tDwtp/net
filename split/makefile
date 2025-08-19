

run: test.cpp tcp.o net.o # udp.o
	g++ -o "$@" $^


%.o: %.cpp %.hpp
	g++ -c -o "$@" "$<"

net.o: net.cpp net.hpp buffer.hpp
	g++ -c -o "$@" "$<"

