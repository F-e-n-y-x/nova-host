/**
 * @file tests/unit/test_nvhttp_https.cpp
 * @brief Test the HTTPS connections devices use.
 */
// test includes
#include "../tests_common.h"

// standard includes
#include <chrono>
#include <filesystem>
#include <format>
#include <fstream>
#include <future>
#include <memory>
#include <string>
#include <thread>

// lib includes
#include <boost/asio/ssl.hpp>
#include <Simple-Web-Server/client_https.hpp>

// local includes
#include <src/crypto.h>
#include <src/nvhttp.h>
#include <src/utility.h>

namespace {
  using namespace std::literals;
  namespace fs = std::filesystem;

  /**
   * @brief Small server on the connection type Nova uses for paired devices.
   */
  class TestHttpsServer: public SimpleWeb::ServerBase<nvhttp::SunshineHTTPS> {
  public:
    TestHttpsServer(const std::string &cert, const std::string &key):
        ServerBase<nvhttp::SunshineHTTPS>::ServerBase(0),
        context(boost::asio::ssl::context::tls_server) {
      context.use_certificate_chain_file(cert);
      context.use_private_key_file(key, boost::asio::ssl::context::pem);
    }

  protected:
    boost::asio::ssl::context context;  ///< TLS settings with the test certificate.

    void accept() override {
      auto connection = create_connection(*io_service, context);
      acceptor->async_accept(connection->socket->lowest_layer(), [this, connection](const SimpleWeb::error_code &ec) {
        auto lock = connection->handler_runner->continue_lock();
        if (!lock || ec) {
          return;
        }
        accept();
        auto session = std::make_shared<Session>(config.max_request_streambuf_size, connection);
        session->connection->socket->async_handshake(boost::asio::ssl::stream_base::server, [this, session](const SimpleWeb::error_code &ec) {
          auto lock = session->connection->handler_runner->continue_lock();
          if (lock && !ec) {
            read(session);
          }
        });
      });
    }
  };
}  // namespace

TEST(NvhttpHttpsTest, ADeviceThatVanishesDoesNotBlockTheNextOne) {
  const auto dir = fs::temp_directory_path() / "nova_nvhttp_https_test";  // NOSONAR(cpp:S5443): safe for tests
  fs::create_directories(dir);
  const auto remove_dir = util::fail_guard([&dir]() {
    std::error_code ec;
    fs::remove_all(dir, ec);
  });
  const auto creds = crypto::gen_creds("Nova test", 2048);
  std::ofstream(dir / "cert.pem") << creds.x509;
  std::ofstream(dir / "key.pem") << creds.pkey;

  TestHttpsServer server {(dir / "cert.pem").string(), (dir / "key.pem").string()};
  server.config.address = "127.0.0.1";
  server.io_service = std::make_shared<boost::asio::io_context>();
  server.resource["^/ping$"]["GET"] = [](auto response, auto) {
    response->write("ok");
  };
  std::promise<unsigned short> bound;
  server.start([&bound](unsigned short port) {
    bound.set_value(port);
  });
  std::jthread io {[&server]() {
    server.io_service->run();
  }};
  const auto stop = util::fail_guard([&server]() {
    server.io_service->stop();
  });

  auto bound_port = bound.get_future();
  ASSERT_EQ(bound_port.wait_for(5s), std::future_status::ready);
  const auto port = bound_port.get();

  // Both keep their connection open and stop answering once they have the reply.
  const auto address = std::format("127.0.0.1:{}", port);
  using client_t = SimpleWeb::Client<SimpleWeb::HTTPS>;
  client_t first {address, false};
  client_t second {address, false};
  for (auto *client : {&first, &second}) {
    client->io_service = std::make_shared<boost::asio::io_context>();
    std::string answer;
    client->request("GET", "/ping", "", {{"Connection", "close"}}, [&answer, client](auto response, const auto &ec) {
      if (!ec) {
        answer = response->content.string();
      }
      client->io_service->stop();
    });
    client->io_service->run_for(5s);
    EXPECT_EQ(answer, "ok") << (client == &first ? "first" : "second") << " device";
  }
}
