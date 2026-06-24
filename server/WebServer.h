#ifndef WEB_SERVER_H
#define WEB_SERVER_H

#include "../net/Epoller.h"
#include "../threadpool/ThreadPool.h"

class WebServer
{
public:
    WebServer(int port = 8080, int threadCount = 4);
    ~WebServer();

    void start();

private:
    int port;
    int listenfd;
    bool initOk;

    Epoller epoller;
    ThreadPool threadPool;

    bool initSocket();
    void acceptClient();

    int setNonBlocking(int fd);
};

#endif