#ifndef HTTP_CONNECTION_H
#define HTTP_CONNECTION_H

#include <string>

class HttpConnection
{
public:
    explicit HttpConnection(int sockfd);

    void process();

private:
    int sockfd;

    bool readRequest(std::string& request);
    bool sendAll(const std::string& data);
};

#endif