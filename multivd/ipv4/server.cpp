/*
 * Copyright (C) 2026 The Android Open Source Project
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include "ipv4_constants.h"

#include <android-base/logging.h>
#include <arpa/inet.h>
#include <netinet/in.h>

#include <stdio.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

#include <string>

using namespace android;
using namespace android::sdv::samples::multivd::ipv4;
using namespace std::literals;

int main() {
    base::SetDefaultTag("multivd-ipv4-server");
    base::SetMinimumLogSeverity(base::VERBOSE);

    LOG(DEBUG) << "Hello Minidroid server!";

    int listen_sock_fd = -1, client_sock_fd = -1;
    struct sockaddr_in server_addr, client_addr;
    socklen_t client_addr_len;
    char str_addr[INET_ADDRSTRLEN];
    int ret, flag;
    char ch;

    /* Create socket for listening (client requests) */
    listen_sock_fd = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (listen_sock_fd == -1) {
        perror("socket()");
        return EXIT_FAILURE;
    }

    /* Set socket to reuse address */
    flag = 1;
    ret = setsockopt(listen_sock_fd, SOL_SOCKET, SO_REUSEADDR, &flag, sizeof(flag));
    if (ret == -1) {
        perror("setsockopt()");
        return EXIT_FAILURE;
    }

    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;  // 0.0.0.0
    server_addr.sin_port = htons(server_port);

    /* Bind address and socket together */
    ret = bind(listen_sock_fd, (struct sockaddr*)&server_addr, sizeof(server_addr));
    if (ret == -1) {
        perror("bind()");
        close(listen_sock_fd);
        return EXIT_FAILURE;
    }

    /* Create listening queue (client requests) */
    ret = listen(listen_sock_fd, client_queue_len);
    if (ret == -1) {
        perror("listen()");
        close(listen_sock_fd);
        return EXIT_FAILURE;
    }

    client_addr_len = sizeof(client_addr);

    while (1) {
        /* Do TCP handshake with client */
        client_sock_fd = accept(listen_sock_fd, (struct sockaddr*)&client_addr, &client_addr_len);
        if (client_sock_fd == -1) {
            perror("accept()");
            close(listen_sock_fd);
            return EXIT_FAILURE;
        }

        inet_ntop(AF_INET, &(client_addr.sin_addr.s_addr), str_addr, sizeof(str_addr));
        LOG(DEBUG) << "New connection from: " << str_addr << " " << ntohs(client_addr.sin_port);

        /* Wait for data from client */
        ret = read(client_sock_fd, &ch, 1);
        if (ret == -1) {
            perror("read()");
            close(client_sock_fd);
            continue;
        }

        /* Do very useful thing with received data :-) */
        LOG(DEBUG) << "Received " << ch << " from client.";
        ch++;

        /* Send response to client */
        ret = write(client_sock_fd, &ch, 1);
        if (ret == -1) {
            perror("write()");
            close(client_sock_fd);
            continue;
        }

        /* Do TCP teardown */
        ret = close(client_sock_fd);
        if (ret == -1) {
            perror("close()");
            client_sock_fd = -1;
        }

        printf("Connection closed\n");
    }
    return EXIT_SUCCESS;
}
