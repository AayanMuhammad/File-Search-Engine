/*
 * Copyright ©2026 Naomi Alterman. All rights reserved.
 * Permission is hereby granted to students registered for University of
 * Washington CSE 333 for use solely during Spring Quarter 2026 for
 * purposes of the course. No other use, copying, distribution, or
 * modification is permitted without prior written consent. Copyrights
 * for third-party components of this work must be honored. Instructors
 * interested in reusing these course materials should contact the
 * authors.
 */

#include <stdio.h>       // for snprintf()
#include <unistd.h>      // for close(), fcntl()
#include <sys/types.h>   // for socket(), getaddrinfo(), etc.
#include <sys/socket.h>  // for socket(), getaddrinfo(), etc.
#include <arpa/inet.h>   // for inet_ntop()
#include <netdb.h>       // for getaddrinfo()
#include <errno.h>       // for errno, used by strerror()
#include <string.h>      // for memset, strerror()
#include <iostream>      // for std::cerr, etc.

#include "./ServerSocket.h"

extern "C" {
  #include "libhw1/CSE333.h"
}

using std::string;
using std::cerr;
using std::endl;

namespace hw4 {

ServerSocket::ServerSocket(uint16_t port) {
  port_ = port;
  listen_sock_fd_ = -1;
}

ServerSocket::~ServerSocket() {
  // Close the listening socket if it's not zero.  The rest of this
  // class will make sure to zero out the socket if it is closed
  // elsewhere.
  if (listen_sock_fd_ != -1)
    close(listen_sock_fd_);
  listen_sock_fd_ = -1;
}

bool ServerSocket::BindAndListen(int ai_family, int* const listen_fd) {
  // Use "getaddrinfo," "socket," "bind," and "listen" to
  // create a listening socket on port port_.  Return the
  // listening socket through the output parameter "listen_fd"
  // and set the ServerSocket data member "listen_sock_fd_"

  // STEP 1:
  struct addrinfo hints;
  char port_str[16];
  snprintf(port_str, sizeof(port_str), "%u", port_);

  memset(&hints, 0, sizeof(hints));
  hints.ai_family = ai_family;
  hints.ai_socktype = SOCK_STREAM;
  hints.ai_flags = AI_PASSIVE;

  struct addrinfo* result;
  int res = getaddrinfo(nullptr, port_str, &hints, &result);
  if (res != 0) {
    cerr << "getaddrinfo failed " << gai_strerror(res) << endl;
    return false;
  }

  int fd = -1;
  for (struct addrinfo* rp = result; rp != nullptr; rp = rp->ai_next) {
    fd = socket(rp->ai_family, rp->ai_socktype, rp->ai_protocol);
    if (fd == -1) {
      continue;
    }

    if (bind(fd, rp->ai_addr, rp->ai_addrlen) == 0) {
      sock_family_ = rp->ai_family;
      break;
    }

    close(fd);
    fd = -1;
  }

  freeaddrinfo(result);

  if (fd == -1) {
    cerr << "could not bind to any address" << endl;
    return false;
  }

  if (listen(fd, SOMAXCONN) == -1) {
    cerr << "failed to listen " << strerror(errno) << endl;
    close(fd);
    return false;
  }

  listen_sock_fd_ = fd;
  *listen_fd = fd;
  return true;
}

bool ServerSocket::Accept(int* const accepted_fd,
                          string* const client_addr,
                          uint16_t* const client_port,
                          string* const client_dns_name,
                          string* const server_addr,
                          string* const server_dns_name) const {
  // STEP 2:
  struct sockaddr_storage client_storage;
  socklen_t client_storage_addr_len = sizeof(client_storage);

  int client_fd = accept(listen_sock_fd_,
                       reinterpret_cast<struct sockaddr*>(&client_storage),
                       &client_storage_addr_len);

  if (client_fd == -1) {
    cerr << "accept failed " << strerror(errno) << endl;
    return false;
  }

  *accepted_fd = client_fd;

  if (sock_family_ == AF_INET) {
    struct sockaddr_in* in4 =
          reinterpret_cast<struct sockaddr_in*>(&client_storage);
    char addr_buf[INET_ADDRSTRLEN];
    inet_ntop(AF_INET, &in4->sin_addr, addr_buf, INET_ADDRSTRLEN);
    *client_addr = string(addr_buf);
    *client_port = ntohs(in4->sin_port);
  } else {
    struct sockaddr_in6* in6 =
          reinterpret_cast<struct sockaddr_in6*>(&client_storage);
    char addr_buf[INET6_ADDRSTRLEN];
    inet_ntop(AF_INET6, &in6->sin6_addr, addr_buf, INET6_ADDRSTRLEN);
    *client_addr = string(addr_buf);
    *client_port = ntohs(in6->sin6_port);
  }

  char hostname[NI_MAXHOST];
  if (getnameinfo(reinterpret_cast<struct sockaddr*>(&client_storage),
                  client_storage_addr_len,
                  hostname,
                  NI_MAXHOST,
                  nullptr,
                  0,
                  0) != 0) {
    *client_dns_name = *client_addr;
  } else {
    *client_dns_name = string(hostname);
  }

  struct sockaddr_storage server_storage;
  socklen_t server_storage_addr_len = sizeof(server_storage);

  if (getsockname(client_fd,
                  reinterpret_cast<struct sockaddr*>(&server_storage),
                  &server_storage_addr_len) == 0) {
    char saddr_buf[INET6_ADDRSTRLEN];

    if (server_storage.ss_family == AF_INET) {
      struct sockaddr_in* in4 =
          reinterpret_cast<struct sockaddr_in*>(&server_storage);

      inet_ntop(AF_INET, &in4->sin_addr,
                saddr_buf, sizeof(saddr_buf));
    } else {
      struct sockaddr_in6* in6 =
          reinterpret_cast<struct sockaddr_in6*>(&server_storage);

      inet_ntop(AF_INET6, &in6->sin6_addr,
                saddr_buf, sizeof(saddr_buf));
    }

    *server_addr = saddr_buf;

    char server_hostname[NI_MAXHOST];
    if (getnameinfo(reinterpret_cast<struct sockaddr*>(&server_storage),
                    server_storage_addr_len,
                    server_hostname,
                    NI_MAXHOST,
                    nullptr,
                    0,
                    0) != 0) {
      *server_dns_name = *server_addr;
    } else {
      *server_dns_name = string(server_hostname);
    }
  } else {
    *server_addr = "";
    *server_dns_name = "";
  }

  return true;
}

}  // namespace hw4
