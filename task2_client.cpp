#include <boost/asio.hpp>
#include <iostream>
#include <string>

using boost::asio::ip::tcp;

int main() {
    try {
        boost::asio::io_context io;
        tcp::resolver resolver(io);
        tcp::socket socket(io);
        boost::asio::connect(socket, resolver.resolve("127.0.0.1", "9001"));

        std::cout << "Enter a number: ";
        std::string line;
        std::getline(std::cin, line);
        line += "\n";

        boost::asio::write(socket, boost::asio::buffer(line));

        boost::asio::streambuf buf;
        boost::asio::read_until(socket, buf, '\n');
        std::istream is(&buf);
        std::string response;
        std::getline(is, response);

        std::cout << "The result: " << response << "\n";
    }
    catch (const std::exception& e) {
        std::cerr << "Client error: " << e.what() << "\n";
    }
}