#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/ioctl.h>
#include <linux/netlink.h>
#include <linux/rtnetlink.h>
#include <arpa/inet.h>
#include <net/if.h>
#include <errno.h>

#define BUFFER_SIZE 8192

// 获取接口的IP地址
int get_interface_ip(const char *ifname) {
    int sockfd;
    struct ifreq ifr;
    int ret = -1; 
    sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0) {
        perror("socket");
        return ret;
    }
    
    strncpy(ifr.ifr_name, ifname, IFNAMSIZ-1);
    
    // 获取IPv4地址
    if (ioctl(sockfd, SIOCGIFADDR, &ifr) == 0) {
        struct sockaddr_in *ipaddr = (struct sockaddr_in *)&ifr.ifr_addr;
        printf("接口 %s 获取到IP地址: %s\n", ifname, 
               inet_ntoa(ipaddr->sin_addr));
	ret = 0;
    } else {
        printf("接口 %s 尚未获取到IP地址\n", ifname);
    }
    
    close(sockfd);
    return ret;
}

// 解析netlink消息
int parse_netlink_message(struct nlmsghdr *nlh) {
    struct ifinfomsg *ifi;
    struct ifaddrmsg *ifa;
    struct rtattr *rta;
    int rta_len;
    char ifname[IFNAMSIZ];
    int ret = -1;
    
    switch (nlh->nlmsg_type) {
        case RTM_NEWLINK:  // 接口状态变化
            ifi = NLMSG_DATA(nlh);
            if_indextoname(ifi->ifi_index, ifname);
            
            if (strcmp(ifname, "wlan0") == 0) {
                printf("wlan0 接口状态变化: %s\n", 
                       (ifi->ifi_flags & IFF_UP) ? "UP" : "DOWN");
                
                if (ifi->ifi_flags & IFF_UP) {
                    // 接口启动，稍等片刻后获取IP
                    sleep(2);
                    get_interface_ip("wlan0");
                }
            }
            break;
            
        case RTM_NEWADDR:  // 新增IP地址
            ifa = NLMSG_DATA(nlh);
            if_indextoname(ifa->ifa_index, ifname);
            
            if (strcmp(ifname, "wlan0") == 0) {
                rta = IFA_RTA(ifa);
                rta_len = IFA_PAYLOAD(nlh);
                
                while (RTA_OK(rta, rta_len)) {
                    if (rta->rta_type == IFA_LOCAL) {
                        struct in_addr *addr = (struct in_addr *)RTA_DATA(rta);
                        printf("wlan0 获取到新IP地址: %s\n", inet_ntoa(*addr));
			ret = 0;
                    }
                    rta = RTA_NEXT(rta, rta_len);
                }
            }
            break;
            
        case RTM_DELADDR:  // 删除IP地址
            ifa = NLMSG_DATA(nlh);
            if_indextoname(ifa->ifa_index, ifname);
            
            if (strcmp(ifname, "wlan0") == 0) {
                printf("wlan0 IP地址被删除\n");
            }
            break;
    }
    return ret;
}

int wait_wlan_connect() {
    int sockfd;
    struct sockaddr_nl sa;
    struct nlmsghdr *nlh;
    char buffer[BUFFER_SIZE];
    ssize_t len;
    
    // 创建netlink套接字
    sockfd = socket(AF_NETLINK, SOCK_RAW, NETLINK_ROUTE);
    if (sockfd < 0) {
        perror("socket");
        return -1;
    }
    
    // 绑定套接字
    memset(&sa, 0, sizeof(sa));
    sa.nl_family = AF_NETLINK;
    sa.nl_groups = RTMGRP_LINK | RTMGRP_IPV4_IFADDR;
    
    if (bind(sockfd, (struct sockaddr *)&sa, sizeof(sa)) < 0) {
        perror("bind");
        close(sockfd);
        return -1;
    }
    
    // 检查当前状态
    if (0 == get_interface_ip("wlan0"))
    {
        close(sockfd);
        return 0;
    }
    
    // 主循环：监听网络事件
    while (1) {
        len = recv(sockfd, buffer, sizeof(buffer), 0);
        if (len < 0) {
            if (errno == EINTR) {
                continue;
            }
            perror("recv");
            break;
        }
        
        // 解析netlink消息
        for (nlh = (struct nlmsghdr *)buffer; NLMSG_OK(nlh, len); 
             nlh = NLMSG_NEXT(nlh, len)) {
            
            if (nlh->nlmsg_type == NLMSG_DONE) {
                break;
            }
            
            if (nlh->nlmsg_type == NLMSG_ERROR) {
                fprintf(stderr, "Netlink错误\n");
                continue;
            }
            
            if ( 0 == parse_netlink_message(nlh))
	    {
	       break;
	    }
        }
    }
    
    close(sockfd);
    return 0;
}
