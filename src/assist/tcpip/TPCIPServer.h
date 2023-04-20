#pragma once

#include <sys/socket.h>
#include <netdb.h>
#include <arpa/inet.h>
#include <time.h>

#include <boost/thread.hpp>

#include <assist/core/model/TaskNode.h>
#include <assist/core/model/Base.h>
#include <assist/core/components/RTScheduler.h>
#include <assist/image/data/ImageData.h>
#include <assist/core/model/TaskPolicy.h>

#include <atomic>
#include <mutex>
#include <iostream>
#include <fstream>

typedef int SOCKET;
#define SOCKET_ERROR   -1
#define INVALID_SOCKET  -1



namespace assist::tcpipserver {


class tcpipserver : public core::TaskNode
{
public:
    core::DataLinkInOut<core::DataRTScheduler> d_scheduler;
    core::DataLinkOut<assist::image::BufferImageData> d_image;

    core::Params<int> d_port;
    core::Params<double> d_scale;
    core::Params<std::string> d_addr;

    assist::image::BufferImageData m_image;
    std::atomic<int> m_readyThread;
    boost::thread * m_thread;
    bool m_runThread;

    unsigned short m_port;
    bool m_init;
    int m_bufferSize;
    unsigned char* m_sendBufferPtr = nullptr;

    tcpipserver();
    virtual ~tcpipserver();

    void init();
    void sendData();

    void constructImage();

    virtual void execute()
    {
        if(m_init)
            sendData();
    }
};

class tcpipServerThread{
public:
    SOCKET m_serverSocket;
    SOCKET m_clientSocket;
    struct sockaddr_in m_serverSocketAddr;
    struct sockaddr_in m_clientSocketAddr;

    unsigned int m_maxNumberOfConnections;
    const unsigned int m_width_1 = 140;
    const unsigned int m_width_2 = 0;
    const unsigned int m_height_1 = 140;
    const unsigned int m_height_2 = 0;
    int m_port;
    int m_numberBitesSend;
    int m_numberBitesToSend;

    tcpipserver *simu;

    tcpipServerThread(tcpipserver *tcpipserverClasse);

    void init();
    void threadSendFunction();

    void operator()();

};

}


