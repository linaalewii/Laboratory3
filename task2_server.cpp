#include <boost/asio.hpp>
#include <iostream>
#include <memory>
#include <string>
#include <thread>
#include <vector>

using boost::asio::ip::tcp;

unsigned long long factorial(unsigned int n) {
    unsigned long long r = 1;
    for (unsigned int i = 2; i <= n; ++i) r *= i;
    return r;
}

class Session : public std::enable_shared_from_this<Session> {
public:
    Session(tcp::socket socket) : socket_(std::move(socket)), strand_(socket_.get_executor()) {}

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

                    unsigned int n = 0;
                    try { n = static_cast<unsigned int>(std::stoul(line)); }
                    catch (...) {
                        self->write("Ошибка: отправьте число\n");
                        return;
                    }

               
                    boost::asio::post(self->socket_.get_executor(), [self, n]() {
                        auto result = factorial(n);
                        self->write(std::to_string(result) + "\n");
                        });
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
    boost::asio::strand<boost::asio::any_io_executor> strand_;
    boost::asio::streambuf buf_;
};

int main() {
    try {
        boost::asio::io_context io;
        tcp::acceptor acceptor(io, tcp::endpoint(tcp::v4(), 9001));

        std::function<void()> do_accept;
        do_accept = [&]() {
            acceptor.async_accept([&](boost::system::error_code ec, tcp::socket socket) {
                if (!ec) std::make_shared<Session>(std::move(socket))->start();
                do_accept();
                });
            };
        do_accept();

        std::vector<std::thread> pool;
        const int threads = 4;
        for (int i = 0; i < threads; ++i) pool.emplace_back([&] { io.run(); });
        for (auto& t : pool) t.join();
    }
    catch (const std::exception& e) {
        std::cerr << "Server error: " << e.what() << "\n";
    }
}
