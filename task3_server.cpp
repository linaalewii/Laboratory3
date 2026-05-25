#include <boost/asio.hpp>
#include <iostream>
#include <memory>
#include <string>

using boost::asio::ip::tcp;

class Session : public std::enable_shared_from_this<Session> {
public:
    Session(tcp::socket socket)
        : socket_(std::move(socket)),
        timer_(socket_.get_executor()),
        strand_(socket_.get_executor()) {}

    void start() { read(); }

private:
    void read() {
        auto self = shared_from_this();
        boost::asio::async_read_until(
            socket_, buf_, '\n',
            boost::asio::bind_executor(strand_,
                [self](boost::system::error_code ec, std::size_t) {
                    if (ec) return;

                    std::istream is(&self->buf_);
                    std::string line;
                    std::getline(is, line);

                    const std::string prefix = "Timer ";
                    if (line.rfind(prefix, 0) != 0) {
                        self->write("ERROR\n");
                        return;
                    }

                    int sec = 0;
                    try { sec = std::stoi(line.substr(prefix.size())); }
                    catch (...) {
                        self->write("ERROR\n");
                        return;
                    }

                    self->timer_.expires_after(std::chrono::seconds(sec));
                    self->timer_.async_wait(boost::asio::bind_executor(
                        self->strand_,
                        [self, sec](boost::system::error_code tec) {
                            if (!tec) self->write("It has been " + std::to_string(sec) + " seconds\n");
                        }));
                }));
    }

    void write(const std::string& s) {
        auto self = shared_from_this();
        boost::asio::async_write(
            socket_, boost::asio::buffer(s),
            boost::asio::bind_executor(strand_,
                [self](boost::system::error_code ec, std::size_t) {
                    if (!ec) self->read();
                }));
    }

    tcp::socket socket_;
    boost::asio::steady_timer timer_;
    boost::asio::strand<boost::asio::any_io_executor> strand_;
    boost::asio::streambuf buf_;
};

int main() {
    try {
        boost::asio::io_context io;
        tcp::acceptor acceptor(io, tcp::endpoint(tcp::v4(), 9002));

        std::function<void()> do_accept;
        do_accept = [&]() {
            acceptor.async_accept([&](boost::system::error_code ec, tcp::socket socket) {
                if (!ec) std::make_shared<Session>(std::move(socket))->start();
                do_accept();
                });
            };
        do_accept();

        io.run();
    }
    catch (const std::exception& e) {
        std::cerr << "Server error: " << e.what() << "\n";
    }
}