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

#include <android-base/logging.h>

#include <errno.h>
#include <fcntl.h>
#include <netdb.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

// Mandatory comment required for clang formatting to succeed.
#include <linux/vm_sockets.h>

using namespace android;

int main(int argc, char** argv) {
    base::SetDefaultTag("multivd-vsock-server");
    base::SetMinimumLogSeverity(base::VERBOSE);

    if (argc < 2) {
        printf("Please provide port number");
    }

    printf("Hello SDV Multivd Vsock server! Starting a vsock server on port : %s\n", argv[1]);
    LOG(DEBUG) << "Hello SDV Multivd Vsock server! Starting a vsock server on port : " << argv[1];

    struct sockaddr_vm server_addr = {.svm_family = AF_VSOCK,
                                      .svm_cid = VMADDR_CID_ANY,
                                      .svm_port = static_cast<unsigned int>(atoi(argv[1]))};
    struct sockaddr_vm client_addr;
    socklen_t client_addr_len = sizeof(client_addr);

    int listen_sock_fd = -1, client_sock_fd = -1;
    int ret, flag;
    char ch;

    /* Create socket for listening (client requests) */
    listen_sock_fd = socket(AF_VSOCK, SOCK_STREAM, 0);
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

    /* Bind address and socket together */
    ret = bind(listen_sock_fd, (struct sockaddr*)&server_addr, sizeof(server_addr));
    if (ret == -1) {
        perror("bind()");
        close(listen_sock_fd);
        return EXIT_FAILURE;
    }

    /* Create listening queue (client requests) */
    ret = listen(listen_sock_fd, 1);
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

        /* Wait for data from client */
        ret = read(client_sock_fd, &ch, 1);
        if (ret == -1) {
            perror("read()");
            close(client_sock_fd);
            continue;
        }

        /* Do very useful thing with received data :-) */
        printf("Received %c from client.\n", ch);
        LOG(DEBUG) << "Received " << ch << " from client.";
        ch++;

        /* Send response to client */
        printf("Send %c to client.\n", ch);
        LOG(DEBUG) << "Send " << ch << " to client";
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
