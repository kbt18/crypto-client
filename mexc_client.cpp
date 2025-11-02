
#include "mexc_client.h"

#include "proto/mexc/gen/PushDataV3ApiWrapper.pb.h"
#include "proto/mexc/gen/PublicAggreDealsV3Api.pb.h"

#include <boost/asio/connect.hpp>
#include <boost/asio/ip/tcp.hpp>
#include <boost/asio/ssl.hpp>
#include <boost/asio/ssl/host_name_verification.hpp>
#include <boost/beast/core.hpp>
#include <boost/beast/core/flat_buffer.hpp>
#include <boost/beast/core/buffers_to_string.hpp>
#include <boost/beast/ssl.hpp>
#include <boost/beast/websocket/stream.hpp>
#include <boost/beast/websocket/stream_base.hpp>
#include <openssl/err.h>
#include <openssl/ssl.h>

#include <chrono>
#include <iostream>
#include <string>
#include <string_view>

namespace beast = boost::beast;
namespace websocket = beast::websocket;
namespace net = boost::asio;
namespace ssl = net::ssl;
using tcp = net::ip::tcp;

namespace {
    constexpr std::string_view kHost = "wbs-api.mexc.com";
    constexpr std::string_view kPort = "443";
    constexpr std::string_view kPath = "/ws";
    constexpr std::string_view kSubscriptionPayload =
        R"({"method":"SUBSCRIPTION","params":["spot@public.aggre.deals.v3.api.pb@100ms@BTCUSDT"]})";

    void log_public_aggre_deals(const PublicAggreDealsV3Api& message) {
        std::cout << "  event=" << message.eventtype() << std::endl;
        for (const auto& deal : message.deals()) {
            std::cout << "    price=" << deal.price()
                      << " quantity=" << deal.quantity()
                      << " tradeType=" << deal.tradetype()
                      << " time=" << deal.time()
                      << std::endl;
        }
    }

    void log_message(const PushDataV3ApiWrapper& wrapper) {
        std::cout << "Channel: " << wrapper.channel();
        if (wrapper.has_symbol()) {
            std::cout << " symbol=" << wrapper.symbol();
        }
        std::cout << std::endl;

        if (wrapper.has_publicaggredeals()) {
            log_public_aggre_deals(wrapper.publicaggredeals());
        } else {
            std::cout << "  Unhandled payload for channel " << wrapper.channel() << std::endl;
        }
    }
}

mexc_client::mexc_client(const std::size_t max_messages) : max_messages_(max_messages) {}

void mexc_client::start() const {
    net::io_context io_context;
    ssl::context ssl_context{ssl::context::tls_client};

    // Allow the system to verify certificates using its default store.
    ssl_context.set_default_verify_paths();
    ssl_context.set_verify_mode(ssl::verify_peer);
    ssl_context.set_verify_callback(ssl::host_name_verification(std::string{kHost}));

    tcp::resolver resolver{io_context};
    using ssl_stream = beast::ssl_stream<beast::tcp_stream>;
    websocket::stream<ssl_stream> ws{io_context, ssl_context};

    try {
        const std::string host{kHost};
        const std::string port{kPort};
        const std::string path{kPath};
        const std::string payload{kSubscriptionPayload};

        auto const results = resolver.resolve(host, port);

        auto& lowest_layer = beast::get_lowest_layer(ws);
        beast::error_code ec;

        auto endpoint = lowest_layer.connect(results, ec);
        if (ec) {
            throw beast::system_error{ec, "connect"};
        }

        lowest_layer.expires_after(std::chrono::seconds(30));

        if (!SSL_set_tlsext_host_name(ws.next_layer().native_handle(), host.c_str())) {
            beast::error_code ssl_ec{
                static_cast<int>(::ERR_get_error()),
                net::error::get_ssl_category()
            };
            throw beast::system_error{ssl_ec, "SNI set"};
        }

        ws.next_layer().handshake(ssl::stream_base::client);

        lowest_layer.expires_never();

        ws.set_option(websocket::stream_base::timeout::suggested(beast::role_type::client));

        ws.handshake(host + ":" + std::to_string(endpoint.port()), path);
        ws.text(true); // subscription payload must be sent as text JSON
        ws.write(net::buffer(payload));

        for (std::size_t message_index = 0; message_index < max_messages_; ++message_index) {
            beast::flat_buffer buffer;
            ws.read(buffer);

            if (ws.got_text()) {
                std::cout << "Message " << (message_index + 1) << " (text): "
                          << beast::buffers_to_string(buffer.data()) << std::endl;
                continue;
            }

            const auto size = buffer.size();
            if (size == 0) {
                std::cerr << "Received empty websocket frame" << std::endl;
                continue;
            }

            const auto data = buffer.cdata();
            const auto* raw = static_cast<const char*>(data.data());

            PushDataV3ApiWrapper wrapper;
            if (!wrapper.ParseFromArray(raw, static_cast<int>(size))) {
                std::cerr << "Failed to parse protobuf payload (" << size << " bytes). Dumping as text for debugging:"
                          << std::endl;
                std::cerr << beast::buffers_to_string(buffer.data()) << std::endl;
                continue;
            }

            std::cout << "Message " << (message_index + 1) << ":" << std::endl;
            log_message(wrapper);
        }

        websocket::close_reason reason{websocket::close_code::normal};
        ws.close(reason);
    } catch (const std::exception& ex) {
        std::cerr << "mexc_client error: " << ex.what() << std::endl;
        if (ws.is_open()) {
            beast::error_code close_ec;
            websocket::close_reason reason{websocket::close_code::abnormal};
            ws.close(reason, close_ec);
        }
        throw;
    }
}
