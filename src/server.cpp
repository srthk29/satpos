#include <csignal>
#include <cstdlib>
#include <iostream>
#include <string>
#include <thread>
#include <filesystem>

#include <grpcpp/grpcpp.h>
#include <grpcpp/security/server_credentials.h>
#include <grpcpp/server.h>
#include <grpcpp/server_builder.h>
#include <grpcpp/server_context.h>
#include <grpcpp/support/status.h>

#include "api/v5/sat.grpc.pb.h"
#include "api/v5/sat.pb.h"
#include "client.h"
#include "server.h"
#include "utils.h"

namespace orbit = api::v5;

// Each RPC becomes a virtual method you override
class PropogationServiceImpl final : public orbit::PropagationService::Service {
  public:
    grpc::Status GetPropagation(grpc::ServerContext* context,
                                const orbit::GetPropagationRequest* request,
                                orbit::GetPropagationResponse* reply) override {

        try {
            if (request->has_satellite_number()) {
                std::string tles = get_tle(request->satellite_number());
                parse_and_propagate(tles, reply);
            } else {
                orbit::TleInput _tle = request->tle();
                libsgp4::Tle tle(_tle.raw_line0(), _tle.raw_line1(),
                                 _tle.raw_line2());

                propagate(tle, reply);
            }

            return grpc::Status::OK;
        } catch (const std::exception& e) {
            return grpc::Status(grpc::INTERNAL, e.what());
        }
    }
};

std::unique_ptr<grpc::Server> server;

/*
Shutdown():
1. Stops accepting new connections
2. Waits for in-flight RPCs to finish
3. Safe to call multiple times
*/
// https://grpc.github.io/grpc/cpp/classgrpc_1_1_server_interface.html#a6a1d337270116c95f387e0abf01f6c6c
void signal_handler(int signum) {
    std::cout << "Interrupt signal (" << signum
              << ") received. Shutting down server..." << std::endl;
    if (server) {
        std::thread shutdown_thread([] { server->Shutdown(); });
        shutdown_thread.join();
    }
}

std::shared_ptr<grpc::ServerCredentials> creds() {
    // 1. Load the server's private key and certificate
    grpc::SslServerCredentialsOptions::PemKeyCertPair key_cert_pair;
    // key_cert_pair.private_key =
    // utils::read_file(GRPC_SERVER_TLS_SERVER_KEY_PATH);
    key_cert_pair.private_key = utils::read_file(
        std::filesystem::path(GRPC_SERVER_TLS_SERVER_KEY_PATH));
    key_cert_pair.cert_chain = utils::read_file(
        std::filesystem::path(GRPC_SERVER_TLS_SERVER_CERTIFICATE_CHAIN_PATH));

    // 2. Configure SSL options
    grpc::SslServerCredentialsOptions ssl_opts;
    ssl_opts.pem_key_cert_pairs.push_back(key_cert_pair);

#ifdef GRPC_SERVER_ENABLE_MUTUAL_TLS

    // Load the CA certificate used to verify client certificates
    ssl_opts.pem_root_certs = utils::read_file(
        std::filesystem::path(GRPC_SERVER_MUTUAL_TLS_CLIENT_ROOT_CA_PATH));

    // Require and verify client certificates
    ssl_opts.client_certificate_request =
        GRPC_SSL_REQUEST_AND_REQUIRE_CLIENT_CERTIFICATE_AND_VERIFY;

#endif

    return grpc::SslServerCredentials(ssl_opts);
}

void run_server() {
    std::string server_address{"127.0.0.1:50051"};
#ifdef GRPC_SERVER_PRODUCTION
    server_address = "0.0.0.0:50051";
#endif

    PropogationServiceImpl service;

    grpc::ServerBuilder builder;
#ifdef GRPC_SERVER_ENABLE_TLS
    builder.AddListeningPort(server_address, creds());
#else
    builder.AddListeningPort(server_address, grpc::InsecureServerCredentials());
#endif

    builder.RegisterService(&service);

    // std::unique_ptr<grpc::Server> server;
    server = builder.BuildAndStart();

    std::cout << "server listening on " << server_address << '\n';

    // void(*signal(int, void (*)(int)))(int);
    std::signal(SIGINT, signal_handler);
    std::signal(SIGTERM, signal_handler);

    server->Wait();

    std::cout << "server shutdown gracefully\n";
}
