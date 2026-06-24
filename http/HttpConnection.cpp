#include "HttpConnection.h"

#include "HttpRequest.h"
#include "HttpResponse.h"

#include <unistd.h>
#include <sys/socket.h>
#include <cerrno>
#include <cstdio>
#include <iostream>

const int BUFFER_SIZE = 4096;

HttpConnection::HttpConnection(int sockfd)
    : sockfd(sockfd)
{
}

void HttpConnection::process()
{
    std::string rawRequest;

    bool readOk = readRequest(rawRequest);

    if (!readOk || rawRequest.empty())
    {
        close(sockfd);
        return;
    }

    std::cout << "Request from client:" << std::endl;
    std::cout << rawRequest << std::endl;

    HttpRequest request;
    request.parse(rawRequest);

    HttpResponse response;
    std::string responseData = response.makeResponse(request);

    sendAll(responseData);

    close(sockfd);
}

bool HttpConnection::readRequest(std::string& request)
{
    char buffer[BUFFER_SIZE];

    while (true)
    {
        ssize_t len = recv(sockfd, buffer, sizeof(buffer), 0);

        if (len > 0)
        {
            request.append(buffer, len);
        }
        else if (len == 0)
        {
            return false;
        }
        else
        {
            if (errno == EAGAIN || errno == EWOULDBLOCK)
            {
                break;
            }

            perror("recv");
            return false;
        }
    }

    return true;
}

bool HttpConnection::sendAll(const std::string& data)
{
    size_t totalSent = 0;
    size_t dataSize = data.size();

    while (totalSent < dataSize)
    {
        ssize_t sent = send(
            sockfd,
            data.c_str() + totalSent,
            dataSize - totalSent,
            0
        );

        if (sent < 0)
        {
            if (errno == EAGAIN || errno == EWOULDBLOCK)
            {
                continue;
            }

            perror("send");
            return false;
        }
        else if (sent == 0)
        {
            return false;
        }

        totalSent += sent;
    }

    return true;
}