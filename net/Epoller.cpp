#include "Epoller.h"

#include <unistd.h>
#include <cstdio>

Epoller::Epoller(int maxEvent)
    : epollfd(-1), events(maxEvent)
{
    epollfd = epoll_create(1);

    if (epollfd == -1)
    {
        perror("epoll_create");
    }
}

Epoller::~Epoller()
{
    if (epollfd != -1)
    {
        close(epollfd);
    }
}

bool Epoller::addFd(int fd, uint32_t eventFlag)
{
    epoll_event event;
    event.data.fd = fd;
    event.events = eventFlag;

    return epoll_ctl(epollfd, EPOLL_CTL_ADD, fd, &event) == 0;
}

bool Epoller::modFd(int fd, uint32_t eventFlag)
{
    epoll_event event;
    event.data.fd = fd;
    event.events = eventFlag;

    return epoll_ctl(epollfd, EPOLL_CTL_MOD, fd, &event) == 0;
}

bool Epoller::delFd(int fd)
{
    return epoll_ctl(epollfd, EPOLL_CTL_DEL, fd, nullptr) == 0;
}

int Epoller::wait(int timeoutMs)
{
    return epoll_wait(
        epollfd,
        events.data(),
        static_cast<int>(events.size()),
        timeoutMs
    );
}

epoll_event Epoller::getEvent(int index) const
{
    return events[index];
}