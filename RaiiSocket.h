//
//  RaiiSocket.h
//  httpServer
//
//  Created by Iurii Vasurchak on 29.12.2025.
//

#ifndef RaiiSocket_h
#define RaiiSocket_h

#include <iostream>
#include <cstdint>
#include <stdexcept>
#include <stdio.h>
#include <sys/socket.h>
#include <unistd.h>

class RaiiSocket {
private:
    // Private constructor used by accept() to wrap an existing FD
    explicit RaiiSocket(pid_t fd) : m_fileDescriptor(fd) {}
    pid_t m_fileDescriptor{-1};
    std::uint16_t m_port;
    
public:
    RaiiSocket() = delete;
    RaiiSocket(int domain, int type, int protocol)
    : m_fileDescriptor(socket(AF_INET, SOCK_STREAM, 0)) {
        if (m_fileDescriptor >= 0) {
            int opt = 1;
            setsockopt(m_fileDescriptor, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
        }

    }
    
    ~RaiiSocket() noexcept{
        std::cout << "~RaiiSocket() socket " << std::to_string(m_fileDescriptor) << " is closing..." << std::endl;
        if (m_fileDescriptor >= 0)  ::close(m_fileDescriptor);
    }
    
    // 3. Prevent Copying (RAII rule of thumb)
    RaiiSocket(const RaiiSocket&) = delete;
    RaiiSocket& operator=(const RaiiSocket&) = delete;
    
    pid_t get() const { return m_fileDescriptor; }
    bool isValid() const { return m_fileDescriptor >= 0; }
    std::uint16_t port() const { return m_port; }
    
    // 4. Allow Moving (Transfer ownership)
    RaiiSocket(RaiiSocket&& other) noexcept
        : m_fileDescriptor(other.m_fileDescriptor) { other.m_fileDescriptor = -1; }

    RaiiSocket& operator=(RaiiSocket&& other) noexcept {
        if (this != &other) {
            if (m_fileDescriptor >= 0) ::close(m_fileDescriptor); // Close current before taking new
            m_fileDescriptor = other.m_fileDescriptor;
            other.m_fileDescriptor = -1;
        }
        return *this;
    }
    
    // Bind the socket to a specific port
    bool bind(int port) {
        m_port = port;
        sockaddr_in addr{};
        addr.sin_family = AF_INET;
        addr.sin_addr.s_addr = INADDR_ANY;
        addr.sin_port = htons(m_port);

        // if (::bind(m_fileDescriptor, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
        if (::bind(m_fileDescriptor, reinterpret_cast<struct sockaddr*>(&addr), sizeof(addr)) < 0) {
            perror("Bind failed");
            return false;
        }
        return true;
    }
    
    // Start listening for connections
    bool listen(int queue = 5) {
        if (::listen(m_fileDescriptor, queue) < 0) {
            perror("Listen failed");
            return false;
        }
        return true;
    }
    
    // Accept a connection and return a NEW SafeSocket
    RaiiSocket accept() {
//        std::cout << "RaiiSocket accept() started" << std::endl;
//        struct sockaddr_in client_addr;
//        socklen_t client_addr_len = sizeof(client_addr);
        pid_t client_fd = ::accept(m_fileDescriptor, nullptr, nullptr);
//        int client_fd = ::accept(m_fileDescriptor, (struct sockaddr *)&client_addr, &client_addr_len);
//        std::cout << "RaiiSocket Client fd=" << std::to_string(client_fd) << " ..." << std::endl;
        if (client_fd < 0) perror("Accept failed");
        
        // Use the private constructor to wrap the new FD
        return RaiiSocket(client_fd);
    }
};

#endif /* RaiiSocket_h */
