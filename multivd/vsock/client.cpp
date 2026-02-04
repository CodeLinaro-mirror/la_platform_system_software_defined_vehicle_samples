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
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

// Mandatory comment required for clang formatting to succeed.
#include <linux/vm_sockets.h>

using namespace android;

int main(int argc, char** argv) {
    base::SetDefaultTag("multivd-vsock-client");
    base::SetMinimumLogSeverity(base::VERBOSE);

    if (argc < 3) {
        printf("Please provide cid and port number.");
    }

    printf("Hello SDV Multivd Vsock Client! Starting cid %s on port %s.\n", argv[1], argv[2]);
    LOG(DEBUG) << "Hello SDV Multivd Vsock Client! Starting cid " << argv[1] << "on port "
               << argv[2];

    int sock_fd = -1;
    struct sockaddr_vm server_addr = {.svm_family = AF_VSOCK,
                                      .svm_flags = VMADDR_FLAG_TO_HOST,
                                      .svm_cid = static_cast<unsigned int>(atoi(argv[1])),
                                      .svm_port = static_cast<unsigned int>(atoi(argv[2]))};
    int ret;
    char ch = 'a';

    /* Create socket for communication with server */
    sock_fd = socket(AF_VSOCK, SOCK_STREAM, 0);
    if (sock_fd == -1) {
        perror("socket()");
        return EXIT_FAILURE;
    }

    /* Try to do TCP handshake with server */
    ret = connect(sock_fd, (struct sockaddr*)&server_addr, sizeof(server_addr));
    if (ret == -1) {
        perror("connect()");
        close(sock_fd);
        return EXIT_FAILURE;
    }

    /* Send data to server */
    printf("Sent %c to server.\n", ch);
    LOG(DEBUG) << "Sent " << ch << " to server.";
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
    printf("Received %c from server.\n", ch);
    LOG(DEBUG) << "Received " << ch << " from server.";

    /* DO TCP teardown */
    ret = close(sock_fd);
    if (ret == -1) {
        perror("close()");
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}
