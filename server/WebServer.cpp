#include "WebServer.h"

#include "../http/HttpConnection.h"

#include <iostream>
#include <cstring>
#include <unistd.h>
#include <fcntl.h>
#include <cerrno>
#include <cstdio>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/epoll.h>

WebServer::WebServer(int port, int threadCount)
    : port(port),
      listenfd(-1),
      initOk(false),
      epoller(1024),
      threadPool(threadCount)
{
    initOk = initSocket();
}

WebServer::~WebServer()
{
    if (listenfd != -1)
    {
        close(listenfd);
    }
}

bool WebServer::initSocket()
{
    listenfd = socket(AF_INET, SOCK_STREAM, 0);

    if (listenfd == -1)
    {
        perror("socket");
        return false;
    }

    int opt = 1;

    setsockopt(
        listenfd,
        SOL_SOCKET,
        SO_REUSEADDR,
        &opt,
        sizeof(opt)
    );

    sockaddr_in address;
    memset(&address, 0, sizeof(address));

    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(port);

    int ret = bind(
        listenfd,
        reinterpret_cast<sockaddr*>(&address),
        sizeof(address)
    );

    if (ret == -1)
    {
        perror("bind");
        close(listenfd);
        listenfd = -1;
        return false;
    }

    ret = listen(listenfd, 1024);

    if (ret == -1)
    {
        perror("listen");
        close(listenfd);
        listenfd = -1;
        return false;
    }

    setNonBlocking(listenfd);

    bool addOk = epoller.addFd(listenfd, EPOLLIN | EPOLLET);

    if (!addOk)
    {
        perror("epoll add listenfd");
        return false;
    }

    return true;
}

void WebServer::start()
{
    if (!initOk)
    {
        std::cerr << "WebServer init failed." << std::endl;
        return;
    }

    std::cout << "WebServer start at port " << port << std::endl;

    while (true)
    {
        int eventCount = epoller.wait(-1);

        if (eventCount < 0)
        {
            if (errno == EINTR)
            {
                continue;
            }

            perror("epoll_wait");
            break;
        }

        for (int i = 0; i < eventCount; ++i)
        {
            epoll_event event = epoller.getEvent(i);
            int sockfd = event.data.fd;

            if (sockfd == listenfd)
            {
                acceptClient();
            }
            else if (event.events & (EPOLLHUP | EPOLLERR | EPOLLRDHUP))
            {
                epoller.delFd(sockfd);
                close(sockfd);
            }
            else if (event.events & EPOLLIN)
            {
                epoller.delFd(sockfd);

                threadPool.addTask([sockfd]() {
                    HttpConnection connection(sockfd);
                    connection.process();
                });
            }
        }
    }
}

void WebServer::acceptClient()
{
    while (true)
    {
        sockaddr_in clientAddress;
        socklen_t clientLength = sizeof(clientAddress);

        int connfd = accept(
            listenfd,
            reinterpret_cast<sockaddr*>(&clientAddress),
            &clientLength
        );

        if (connfd < 0)
        {
            if (errno == EAGAIN || errno == EWOULDBLOCK)
            {
                break;
            }

            perror("accept");
            break;
        }

        setNonBlocking(connfd);

        epoller.addFd(
            connfd,
            EPOLLIN | EPOLLET | EPOLLRDHUP
        );

        std::cout << "New client connected, fd = " << connfd << std::endl;
    }
}

int WebServer::setNonBlocking(int fd)
{
    int oldFlag = fcntl(fd, F_GETFL);

    int newFlag = oldFlag | O_NONBLOCK;

    fcntl(fd, F_SETFL, newFlag);

    return oldFlag;
}