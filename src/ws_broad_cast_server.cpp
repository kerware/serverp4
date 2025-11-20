#include <boost/asio.hpp>
#include <boost/beast.hpp>
#include <iostream>
#include <memory>
#include <string>
#include <vector>
#include <mutex>

namespace asio  = boost::asio;
namespace beast = boost::beast;
namespace http  = beast::http;
namespace ws    = beast::websocket;
using tcp       = asio::ip::tcp;

// Déclaration
class WebSocketSession;

// État partagé : liste de sessions pour faire du broadcast
class SharedState : public std::enable_shared_from_this<SharedState>
{
public:
    void join(std::shared_ptr<WebSocketSession> session) {
        std::lock_guard<std::mutex> lock(mutex_);
        sessions_.push_back(session);
    }

    void leave(std::shared_ptr<WebSocketSession> session) {
        std::lock_guard<std::mutex> lock(mutex_);
        sessions_.erase(
            std::remove_if(sessions_.begin(), sessions_.end(),
                [&](const std::weak_ptr<WebSocketSession>& w) {
                    auto s = w.lock();
                    return !s || s == session;
                }),
            sessions_.end());
    }

    // Broadcast vers tous les clients
    void broadcast(const std::string& msg);

private:
    std::mutex mutex_;
    std::vector<std::weak_ptr<WebSocketSession>> sessions_;
};

// Une session WebSocket = un client connecté
class WebSocketSession : public std::enable_shared_from_this<WebSocketSession>
{
public:
    WebSocketSession(tcp::socket socket,
                     std::shared_ptr<SharedState> state)
        : ws_(std::move(socket)),
          state_(std::move(state))
    {}

    void run() {
        // Options WebSocket
        ws_.set_option(ws::stream_base::timeout::suggested(beast::role_type::server));
        ws_.set_option(ws::stream_base::decorator(
            [](ws::response_type& res) {
                res.set(http::field::server,
                        std::string(BOOST_BEAST_VERSION_STRING) + " ws-broadcast-server");
            }));

        // Handshake
        ws_.async_accept(
            beast::bind_front_handler(
                &WebSocketSession::onAccept,
                shared_from_this()));
    }

    void send(const std::string& msg) {
        auto self = shared_from_this();
        // On copie le message dans un shared_ptr pour la durée de l'async_write
        auto data = std::make_shared<std::string>(msg);
        ws_.text(true);
        ws_.async_write(
            asio::buffer(*data),
            [self, data](beast::error_code ec, std::size_t) {
                if (ec) {
                    std::cerr << "Write error: " << ec.message() << "\n";
                }
            });
    }

private:
    ws::stream<beast::tcp_stream> ws_;
    beast::flat_buffer buffer_;
    std::shared_ptr<SharedState> state_;

    void onAccept(beast::error_code ec) {
        if (ec) {
            std::cerr << "Accept error: " << ec.message() << "\n";
            return;
        }

        // S'enregistrer dans l'état partagé
        state_->join(shared_from_this());

        // Lire le premier message
        doRead();
    }

    void doRead() {
        auto self = shared_from_this();
        ws_.async_read(
            buffer_,
            [self](beast::error_code ec, std::size_t bytes_transferred) {
                self->onRead(ec, bytes_transferred);
            });
    }

    void onRead(beast::error_code ec, std::size_t bytes_transferred) {
        if (ec == ws::error::closed) {
            // Déconnexion propre
            state_->leave(shared_from_this());
            return;
        }
        if (ec) {
            std::cerr << "Read error: " << ec.message() << "\n";
            state_->leave(shared_from_this());
            return;
        }

        // Récupérer le message reçu
        std::string msg(
            static_cast<const char*>(buffer_.data().data()),
            bytes_transferred);
        buffer_.consume(buffer_.size());

        std::cout << "Reçu: " << msg << "\n";

        // Broadcast à tous les clients
        state_->broadcast(msg);

        // Lire la suite
        doRead();
    }
};

// Implémentation du broadcast maintenant que WebSocketSession est connu
void SharedState::broadcast(const std::string& msg) {
    std::lock_guard<std::mutex> lock(mutex_);
    for (auto it = sessions_.begin(); it != sessions_.end();) {
        if (auto s = it->lock()) {
            s->send(msg);
            ++it;
        } else {
            it = sessions_.erase(it);
        }
    }
}

// Listener : accepte les connexions TCP et crée les sessions
class Listener : public std::enable_shared_from_this<Listener>
{
public:
    Listener(asio::io_context& ioc, tcp::endpoint endpoint,
             std::shared_ptr<SharedState> state)
        : ioc_(ioc),
          acceptor_(ioc),
          state_(std::move(state))
    {
        beast::error_code ec;

        acceptor_.open(endpoint.protocol(), ec);
        if (ec) { std::cerr << "Open error: " << ec.message() << "\n"; return; }

        acceptor_.set_option(asio::socket_base::reuse_address(true), ec);
        if (ec) { std::cerr << "Set_option error: " << ec.message() << "\n"; return; }

        acceptor_.bind(endpoint, ec);
        if (ec) { std::cerr << "Bind error: " << ec.message() << "\n"; return; }

        acceptor_.listen(asio::socket_base::max_listen_connections, ec);
        if (ec) { std::cerr << "Listen error: " << ec.message() << "\n"; return; }
    }

    void run() { doAccept(); }

private:
    asio::io_context& ioc_;
    tcp::acceptor acceptor_;
    std::shared_ptr<SharedState> state_;

    void doAccept() {
        auto self = shared_from_this();
        acceptor_.async_accept(
            asio::make_strand(ioc_),
            [self](beast::error_code ec, tcp::socket socket) {
                self->onAccept(ec, std::move(socket));
            });
    }

    void onAccept(beast::error_code ec, tcp::socket socket) {
        if (ec) {
            std::cerr << "Accept error: " << ec.message() << "\n";
        } else {
            std::cout << "Nouveau client connecté\n";
            std::make_shared<WebSocketSession>(std::move(socket), state_)->run();
        }

    // Continuer d'accepter
    doAccept();
    }
};

int main() {
try {
    asio::io_context ioc;

    auto state = std::make_shared<SharedState>();
    tcp::endpoint endpoint(tcp::v4(), 9002); // ws://localhost:9002

    auto listener = std::make_shared<Listener>(ioc, endpoint, state);
    listener->run();

    std::cout << "Serveur WebSocket broadcast sur ws://localhost:9002\n";
    ioc.run();
}
catch (const std::exception& ex) {
    std::cerr << "Exception: " << ex.what() << "\n";
}
} 