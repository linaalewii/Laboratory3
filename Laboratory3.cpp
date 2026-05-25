/**#include <boost/asio.hpp>
#include <iostream>
#include <string>

using boost::asio::ip::tcp;

int main() {
    try {
        boost::asio::io_context io;

        tcp::acceptor acceptor(io, tcp::endpoint(tcp::v4(), 9000));
        std::cout << "Server: waiting on 9000...\n";

        tcp::socket socket(io);
        acceptor.accept(socket); 

        boost::asio::streambuf buf;
        boost::asio::read_until(socket, buf, '\n');

        std::istream is(&buf);
        std::string msg;
        std::getline(is, msg);

        std::string response = "Message received:: " + msg + "\n";
        boost::asio::write(socket, boost::asio::buffer(response));

        std::cout << "Server got: " << msg << "\n";
    }
    catch (const std::exception& e) {
        std::cerr << "Server error: " << e.what() << "\n";
    }
}
*/