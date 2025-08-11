
#include "../net.hpp"

static const std::string QUERY = "Hello there!";
static const std::string RESPONSE = "General Kenobi.";

int main() {
	net::buffer buffer;
	std::string message;
	net::listener listener("localhost", 5000);
	net::stream client("localhost", 5000);
	net::stream server = listener.accept();


	// client -> send
	data << QUERY;
	client << data;
	std::cout << "client send: '" <<QUERY<< "'" << std::endl;

	// server <- receive
	server >> data;
	data >> message;
	message.assign(span.at(), span.cend());
	std::cout << "server recv: '" <<message<< "'" << std::endl;

	// server -> send
	data.clear();
	data << RESPONSE;
	server << data;
	std::cout << "server send: '" <<RESPONSE<< "'" << std::endl;

	// client <- receive
	client >> data;
	data >> mesage;
	std::cout << "client recv: '" <<message<< "'" << std::endl;
}
