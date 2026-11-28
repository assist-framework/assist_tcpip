#pragma once

#include <sys/socket.h>
#include <netdb.h>
#include <arpa/inet.h>

#include <boost/thread.hpp>

#include <assist/core/model/nodes/SimpleTaskNode.h>
#include <assist/core/model/tasks/TaskInputs.h>
#include <assist/core/model/Base.h>
#include <assist/core/components/RTScheduler.h>
#include <assist/image/data/ImageData.h>
#include <assist/opencv/task/BaseOpenCVFilter.h>

#include <atomic>
#include <mutex>
#include <iostream>
#include <fstream>

typedef int SOCKET;
#define SOCKET_ERROR   -1
#define INVALID_SOCKET  -1

namespace assist::tcpipclient {

class tcpipclient : public virtual core::SimpleTaskNode,
                    public core::TaskInput_OnSignal<core::RTEvent>
{
public:
    void on_signal(core::RTEvent* /*event*/) override { execute(); }

    core::DataLinkOut<opencv::OpenCVImageData> d_image;

    core::Params<std::string> d_addr;
    core::Params<int> d_port;
    core::Params<double> d_scale;

    opencv::OpenCVImageData m_image;
    std::atomic<int> m_readyThread;
    bool m_init;
    boost::thread * m_thread;
    bool m_runThread;
    std::mutex m_mutex;
    unsigned int m_imageSizeWidth;
    unsigned int m_imageSizeHeight;
    unsigned int m_imageSizeChannel;
    unsigned int m_bufferSize;
    std::vector<unsigned char> m_readBuffer;
    bool m_newData;

    tcpipclient();
    virtual ~tcpipclient();

    void init() override;
    void getData();

    virtual void execute()
    {
        if(m_init)
            getData();
    }
};

class tcpipClientThread{
public:
    SOCKET m_dataSocket;
    struct sockaddr_in m_mySocketAddr;
    int m_numberBitesRead;
    int m_numberBitesToRead;
    std::vector<unsigned char> m_writeBuffer;

    tcpipclient *simu;

    tcpipClientThread(tcpipclient *tcpipclientClasse, const std::string & addr, int port);

    void init(const char * addr,int port);
    void switchBuffer();
    void threadReceiveFunction();

    void operator()();

};

}
