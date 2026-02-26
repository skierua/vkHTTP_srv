//
//  main.cpp
//  httpServer
//
//  Created by Iurii Vasurchak on 29.12.2025.
//

#include <iostream>
#include <string>
#include <cerrno>
#include <cstdint>
#include <cstring>
#include <sys/socket.h>
#include <sys/poll.h>
#include <netinet/in.h>
#include <unistd.h>

#include <span>

#include "RaiiSocket.h"
#include "HttpReqData.h"
#include "HttpResponse.h"
#if(true)
#include "drivers/drvsqlite3.h"
#define Db DrvSQLITE3
#endif


constexpr std::uint16_t VK_HTTP_PORT  =   34223;   // default port to listen to

int main(int argc, const char * argv[]) {

    uint16_t httpPort =  VK_HTTP_PORT;

    std::string strArg;
    for (auto i{1}; i < argc; ++i) {
        strArg = argv[i];
        // std::string substring(argv[i],2);
        // std::cout << " main i=" << i << " argv[]=" << argv[i] << " ww=" << strArg.substr(0,2) << " len=" << strArg.substr(2) << "\n";
        if (strArg.substr(0,2) == "-p") httpPort = std::stoi(strArg.substr(2));
            // std::cout << " main port=" << httpPort << "\n";
    }
    // std::cout << "\n";

/*    string dbFileName{"data/dummy.sqlite"};
    auto dbDrv = std::make_unique<Db>(dbFileName.c_str());
    if (dbDrv->get() == nullptr) {
        std::cerr << "Database connection error: DB " << dbFileName << " doesn't exist.\n";
        return 1;
    } */
    static Db dbDrv;
    if (!dbDrv.connect()) {
        std::cerr << "Database connection error: DB folder /data is empty.\n";
        return 1;
    }

    auto resp = std::make_unique<HttpResponse>(&dbDrv);

    // auto dbDrv = std::make_unique<Db>();
    // if (!dbDrv->connect()) {
    //     std::cerr << "Database connection error: DB folder /data is empty.\n";
    //     return 1;
    // }
    // auto resp = std::make_unique<HttpResponse>(dbDrv.get());


    resp->setEndpoints("endpoints.yml");


    // auto server = std::make_unique<RaiiSocket>(AF_INET, SOCK_STREAM, 0);
    static RaiiSocket server(AF_INET, SOCK_STREAM, 0);
    if (!server.bind(httpPort) || !server.listen()) {
        //        std::cout << "Server listening on port=" << std::to_string(httpPort) << " fd=" << std::to_string(server.get()) << " ..." << std::endl;
        std::perror("Socket creation error");
        return 1;   // EXIT_FAILURE

    }

    auto l_poll = [&resp] (/*auto&& server*/) {
        std::vector<pollfd> fds;

        fds.push_back({server.get(), POLLIN, 0});

        while (true) {
            // Wait for activity. Timeout is in milliseconds (-1 means wait forever).
            int ret = poll(fds.data(), fds.size(), 10000);

            if (ret == -1) {
                perror("poll error");
                break;
            } else if (ret == 0) {
                // std::cout << "main Timeout: No activity for 10 seconds." << std::endl;
                continue;
            }

            for (size_t i = 0; i < fds.size(); ++i) {
                if (fds[i].revents & POLLIN) {

                    if (fds[i].fd == server.get()) {    // It's the server socket -> Accept new client
                        int client_fd = accept(server.get(), nullptr, nullptr);
                        if (client_fd >= 0) {
                            // std::cout << "main New client connected!" << std::endl;
                            fds.push_back({client_fd, POLLIN, 0});
                        }
                    } else {    // It's a client socket -> Read data
                        // char buf[1024]{0};
                        // int bytes = recv(fds[i].fd, buf, sizeof(buf)-1, 0);

                        std::vector<char> buf(1024);
                        // buf.reserve(1024);
                        int bytes = recv(fds[i].fd, buf.data(), buf.size(), 0);

                        if (bytes <= 0) {
                            // std::cout << "main Client disconnected." << std::endl;
                            close(fds[i].fd);
                            fds.erase(fds.begin() + i);
                            --i; // Adjust index after erase
                        } else {
                            // std::cout << "Received: " << std::string(buf, bytes) << std::endl;
                            buf.resize(bytes);
                            HttpReqData req;
                            // std::cout << "main #286 req=" << &req << " \n";
                            if (req.parse(buf)){
                                resp->reply(fds[i].fd, std::move(req));
                            } else {
                                std::cerr << "main: HttpReqData parse error."<< std::endl;
                            }
                        }
                    }
                }
            }
        }
    };


    l_poll();

    return 0;   // EXIT_SUCCESS = 0;
}
