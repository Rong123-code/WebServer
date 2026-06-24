#include "server/WebServer.h"

int main()
{
    WebServer server(8080, 4);
    server.start();

    return 0;
}