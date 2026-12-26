#include <linux/cpumask.h>
#include <linux/module.h>
#include <linux/skbuff.h>
#include <linux/sprintf.h>
#include <linux/string.h>
#include <linux/timekeeping.h>
#include <linux/utsname.h>
#include <net/net_namespace.h>
#include <net/netlink.h>

#include "protocol.h"

static struct sock* netlink_socket;

static void receive_message(struct sk_buff* request_packet) {
    struct nlmsghdr* request_header = nlmsg_hdr(request_packet);
    struct sk_buff* reply_packet;
    struct nlmsghdr* reply_header;
    char reply[128];
    int payload_len;
    int reply_len;
    int send_status;

    if (!nlmsg_ok(request_header, request_packet->len)) {
        return;
    }

    payload_len = nlmsg_len(request_header);

    if (payload_len == 0 || payload_len > NETLINK_LAB_MAX_TEXT) {
        return;
    }

    pr_info("netlink_lab: received: %.*s\n", payload_len, (const char*)nlmsg_data(request_header));

    reply_len = scnprintf(
        reply, sizeof(reply),
        "Kernel: %s\nCPUs online: %u\nUptime: %lld sec",
        init_utsname()->release, 
        num_online_cpus(),
        (long long)ktime_get_boottime_seconds()
    ) + 1;

    reply_packet = nlmsg_new(reply_len, GFP_KERNEL);

    if (!reply_packet) {
        pr_err("netlink_lab: cannot allocate a reply packet\n");
        return;
    }

    reply_header = nlmsg_put(
        reply_packet, 
        0, 
        request_header->nlmsg_seq, 
        NLMSG_MIN_TYPE, 
        reply_len, 
        0
    );

    if (!reply_header) {
        nlmsg_free(reply_packet);
        pr_err("netlink_lab: cannot create reply header\n");
        return;
    }

    memcpy(nlmsg_data(reply_header), reply, reply_len);
    send_status = nlmsg_unicast(request_packet->sk, reply_packet, NETLINK_CB(request_packet).portid);

    if (send_status < 0) {
        pr_err("netlink_lab: cannot send reply (%d)\n", send_status);
    }
}

static int __init netlink_lab_init(void) {
    struct netlink_kernel_cfg config = {
        .input = receive_message,
    };

    netlink_socket = netlink_kernel_create(&init_net, NETLINK_LAB_PROTOCOL, &config);

    if (!netlink_socket) {
        pr_err("netlink_lab: cannot open Netlink protocol %d\n", NETLINK_LAB_PROTOCOL);
        return -ENODEV;
    }

    return 0;
}

static void __exit netlink_lab_exit(void) {
    netlink_kernel_release(netlink_socket);
}

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Ivan Gorbunov");
MODULE_DESCRIPTION("Send kernel information through a Netlink socket");
module_init(netlink_lab_init);
module_exit(netlink_lab_exit);
