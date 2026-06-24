# 高性能 HTTP 并发 Web 服务器

## 一、项目简介

本项目基于 Linux 环境，使用 C++11 实现了一个轻量级高性能 HTTP Web 服务器。

服务器采用 epoll IO 多路复用技术和非阻塞 IO 模型，实现了对多客户端连接的高效管理；同时引入线程池，将主线程事件监听与工作线程业务处理分离，提高服务器并发处理能力。

项目支持基础 HTTP GET 请求解析、静态资源访问、404/403/405 响应处理，能够通过浏览器、curl 以及 ab 压测工具进行访问和并发测试。

---

## 二、技术栈

- C++11
- Linux
- Socket 网络编程
- epoll IO 多路复用
- 非阻塞 IO
- 线程池
- Reactor 模型
- HTTP 协议基础解析
- Makefile

---

## 三、项目功能

- 支持 TCP 连接建立与关闭
- 支持 epoll 事件驱动模型
- 支持非阻塞 IO
- 支持多客户端并发连接
- 支持 HTTP GET 请求解析
- 支持访问静态资源
- 支持 `/` 自动映射到 `/index.html`
- 支持 404 Not Found 响应
- 支持 403 Forbidden 响应，防止路径穿越
- 支持 405 Method Not Allowed 响应
- 使用线程池处理客户端请求任务
- 支持 ab 工具并发压测

---

## 四、项目目录结构

```text
WebServer/
├── main.cpp
├── Makefile
├── README.md
├── net/
│   ├── Epoller.h
│   └── Epoller.cpp
├── http/
│   ├── HttpRequest.h
│   ├── HttpRequest.cpp
│   ├── HttpResponse.h
│   ├── HttpResponse.cpp
│   ├── HttpConnection.h
│   └── HttpConnection.cpp
├── server/
│   ├── WebServer.h
│   └── WebServer.cpp
├── threadpool/
│   └── ThreadPool.h
└── www/
    └── index.html