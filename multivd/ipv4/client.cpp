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
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

#include <iostream>

using namespace android;
using namespace android::sdv::samples::multivd::ipv4;
using namespace std::literals;

int main(int argc, char** argv) {
    base::SetDefaultTag("multivd-ipv4-client");
    base::SetMinimumLogSeverity(base::VERBOSE);

    if (argc < 2) {
        LOG(ERROR) << "Please provide IPv4 address of server";
    }

    LOG(DEBUG) << "Hello Minidroid client! Address of server : " << argv[1];

    int sock_fd = -1;
    struct sockaddr_in server_addr;
    int ret;
    char ch = 'a';

    /* Create socket for communication with server */
    sock_fd = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (sock_fd == -1) {
        perror("socket()");
        return EXIT_FAILURE;
    }

    /* Connect to server running on localhost */
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = inet_addr(argv[1]);
    server_addr.sin_port = htons(server_port);  // Any local port will do

    /* Try to do TCP handshake with server */
    ret = connect(sock_fd, (struct sockaddr*)&server_addr, sizeof(server_addr));
    if (ret == -1) {
        perror("connect()");
        close(sock_fd);
        return EXIT_FAILURE;
    }

    /* Send data to server */
    ret = write(sock_fd, &ch, 1);
    if (ret == -1) {
        perror("write()");
        close(sock_fd);
        return EXIT_FAILURE;
    }

    /* Wait for data from server */
    ret = read(sock_fd, &ch, 1);
    if (ret == -1) {
        perror("read()");
        close(sock_fd);
        return EXIT_FAILURE;
    }

    LOG(DEBUG) << "Received " << ch << " from server.";

    /* DO TCP teardown */
    ret = close(sock_fd);
    if (ret == -1) {
        perror("close()");
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}
