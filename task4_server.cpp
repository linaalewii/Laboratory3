#include <boost/asio.hpp>
#include <iostream>
#include <memory>
#include <string>
#include <thread>
#include <vector>

using boost::asio::ip::tcp;

class Session : public std::enable_shared_from_this<Session> {
public:
    explicit Session(tcp::socket socket)
        : socket_(std::move(socket)), strand_(socket_.get_executor()) {}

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

                    std::string out = "Echo: " + line + "\n";
                    self->write(out);
                }));
    }

    void write(const std::string& msg) {
        auto self = shared_from_this();
        boost::asio::async_write(
            socket_, boost::asio::buffer(msg),
            boost::asio::bind_executor(strand_,
                [self](boost::system::error_code ec, std::size_t) {
                    if (!ec) self->read();
                }));
    }

    tcp::socket socket_;
    boost::asio::strand<boost::asio::any_io_executor> strand_;
    boost::asio::streambuf buf_;
};

int main() {
    try {
        boost::asio::io_context io;
        tcp::acceptor acceptor(io, tcp::endpoint(tcp::v4(), 9003));

        std::function<void()> do_accept;
        do_accept = [&]() {
            acceptor.async_accept([&](boost::system::error_code ec, tcp::socket socket) {
                if (!ec) std::make_shared<Session>(std::move(socket))->start();
                do_accept();
                });
            };
        do_accept();

        const unsigned threads_count = std::max(2u, std::thread::hardware_concurrency());
        std::vector<std::thread> threads;
        threads.reserve(threads_count);

        for (unsigned i = 0; i < threads_count; ++i) {
            threads.emplace_back([&io] { io.run(); });
        }
        for (auto& t : threads) t.join();
    }
    catch (const std::exception& e) {
        std::cerr << "Server error: " << e.what() << "\n";
    }
}