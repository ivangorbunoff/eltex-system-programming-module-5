#include <linux/netlink.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#include "protocol.h"

struct netlink_message {
    struct nlmsghdr header;
    char text[NETLINK_LAB_MAX_TEXT];
};

static int exchange_message(int socket_fd, const char* text, size_t text_size) {
    struct sockaddr_nl kernel_address = { .nl_family = AF_NETLINK };
    struct sockaddr_nl sender_address = {0};
    socklen_t sender_size = sizeof(sender_address);
    struct netlink_message message = {0};
    ssize_t received_bytes;

    message.header.nlmsg_len = NLMSG_LENGTH(text_size);
    message.header.nlmsg_type = NLMSG_MIN_TYPE;
    message.header.nlmsg_flags = NLM_F_REQUEST;
    memcpy(message.text, text, text_size);

    if (sendto(
        socket_fd, 
        &message, 
        message.header.nlmsg_len, 
        0,
        (const struct sockaddr*)&kernel_address, 
        sizeof(kernel_address)
    ) < 0) {
        perror("sendto");
        return EXIT_FAILURE;
    }

    printf("Sent: %s\n", text);

    received_bytes = recvfrom(
        socket_fd, 
        &message, 
        sizeof(message), 
        MSG_TRUNC,
        (struct sockaddr*)&sender_address, 
        &sender_size
    );
                              
    if (received_bytes < 0) {
        perror("recvfrom");
        return EXIT_FAILURE;
    }

    if (sender_size != sizeof(sender_address) || sender_address.nl_pid != 0) {
        fprintf(stderr, "Reply did not come from the kernel\n");
        return EXIT_FAILURE;
    }

    if ((size_t)received_bytes > sizeof(message) || !NLMSG_OK(&message.header, received_bytes)) {
        fprintf(stderr, "Invalid Netlink reply\n");
        return EXIT_FAILURE;
    }

    printf("Kernel replied:\n%.*s\n", (int)(message.header.nlmsg_len - NLMSG_HDRLEN), message.text);
    return EXIT_SUCCESS;
}

int main(int argc, char** argv) {
    struct sockaddr_nl client_address = { .nl_family = AF_NETLINK };
    size_t text_size;
    int socket_fd;
    int exchange_status;

    if (argc != 2) {
        fprintf(stderr, "Usage: %s MESSAGE\n", argv[0]);
        return EXIT_FAILURE;
    }

    text_size = strlen(argv[1]) + 1;

    if (text_size > NETLINK_LAB_MAX_TEXT) {
        fprintf(stderr, "Message must be at most %d bytes\n", NETLINK_LAB_MAX_TEXT - 1);
        return EXIT_FAILURE;
    }

    socket_fd = socket(AF_NETLINK, SOCK_RAW, NETLINK_LAB_PROTOCOL);

    if (socket_fd < 0) {
        perror("socket");
        return EXIT_FAILURE;
    }

    if (bind(socket_fd, (const struct sockaddr*)&client_address, sizeof(client_address)) < 0) {
        perror("bind");
        close(socket_fd);
        return EXIT_FAILURE;
    }

    exchange_status = exchange_message(socket_fd, argv[1], text_size);
    close(socket_fd);
    return exchange_status;
}
