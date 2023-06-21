#pragma once

#include <sys/socket.h>
#include <netdb.h>
#include <arpa/inet.h>
#include <time.h>

#include <boost/thread.hpp>
#include "opencv2/opencv.hpp"

#include <assist/core/model/TaskNode.h>
#include <assist/core/model/Base.h>
#include <assist/core/components/RTScheduler.h>
#include <assist/image/data/ImageData.h>
#include <assist/core/model/TaskPolicy.h>
#include <assist/opencv/data/OpenCVImageData.h>

#include <atomic>
#include <mutex>
#include <iostream>
#include <fstream>

typedef int SOCKET;
#define SOCKET_ERROR   -1
#define INVALID_SOCKET  -1



namespace assist::tcpipserver {

class tcpipServerThread;

class tcpipServer : public core::TaskNode
{
public:

    core::DataLinkIn<core::DataRTScheduler> d_scheduler;
    core::DataLinkIn<assist::opencv::OpenCVImageData> d_imageIn;


    core::Params<int> d_port;
    core::Params<double> d_scale;
    core::Params<std::string> d_addr;
    core::Params<int> d_numberOfMaxConnections;

    assist::image::BufferImageData m_imageIn;
    std::vector<unsigned char> m_bufferOut;
    std::atomic<int> m_readyThread;
    boost::thread * m_thread;
    bool m_runThread;

    bool m_init;
    int m_bufferSize;

    unsigned int m_numberOfConnectedClient;
    int m_numberBitesToSend;
    std::vector<int> m_numberBitesSend;
    std::vector<SOCKET> m_clientSocketVector;

    std::mutex m_mutex;

    tcpipServer()
        : d_scheduler(initLink(&d_scheduler, "scheduler", "Scheduler"))
        , d_addr(initParams(&d_addr, std::string("192.168.122.38"), "multicastAddress", "MulticastAddress"))
        , d_port(initParams(&d_port, 4013, "dataPort", "DataPort"))
        , d_imageIn(initLink(&d_imageIn, "image", "Image"))
        , d_scale(initParams(&d_scale, 1.0, "scale", "scale markers"))
        , d_numberOfMaxConnections(initParams(&d_numberOfMaxConnections, 5, "NbrConnections", "nbrConections"))
        , m_init(false)
        , m_bufferSize(0)
        , m_clientSocketVector(0)
        , m_numberBitesSend(0)
        , m_numberBitesToSend(0)
        , m_numberOfConnectedClient(0)
    {
        m_thread = NULL;
        m_runThread = false;

        installTask(std::bind(&tcpipServer::execute,this))
                .addRequirements<core::TaskRequirement_Connected>({&d_scheduler})
                .addInputs<core::TaskInput_OnEvent<core::TaskEvent_Modification> >({&d_scheduler})
                .addInputs<core::TaskInput_OnTaskValidation >();

        d_numberOfMaxConnections.addCallback([=](){
            this->resizeVector();;
         });

        init();
    }

    virtual ~tcpipServer() {
        if (m_thread) {
            std::cout << "Waiting to destroy them_thread";
            m_runThread = false;
            m_thread->interrupt();
            delete m_thread;
        }
    }

    void resizeVector(){
        m_clientSocketVector.reserve(d_numberOfMaxConnections.getValue());
    }

    void init(){
    sendData();
    m_init = true;
    }


    void sendData();//{
//        if (d_port.getValue() == 0) return;

//        if (!m_runThread) {
//            if (m_thread != NULL)
//                delete m_thread;
//            m_thread = new boost::thread(tcpipServerThread(this));
//        }

//        if((m_numberOfConnectedClient != 0) && d_imageIn.getValue().width() != 0){

//            unsigned int width = d_imageIn.getValue().width();
//            unsigned int height = d_imageIn.getValue().height();
//            unsigned int channel = d_imageIn.getValue().channels();

//            m_numberBitesToSend = width*height*channel + 3*4;
//            m_bufferSize = m_numberBitesToSend;

//            m_bufferOut.resize(m_numberBitesToSend);

//            m_bufferOut[0] = width & 255;
//            m_bufferOut[1] = (width>>8) & 255;
//            m_bufferOut[2] = (width>>16) & 255;
//            m_bufferOut[3] = (width>>24) & 255;

//            m_bufferOut[4] = height & 255;
//            m_bufferOut[5] = (height>>8) & 255;
//            m_bufferOut[6] = (height>>16) & 255;
//            m_bufferOut[7] = (height>>24) & 255;

//            m_bufferOut[8] = channel & 255;
//            m_bufferOut[9] = (channel>>8) & 255;
//            m_bufferOut[10] = (channel>>16) & 255;
//            m_bufferOut[11] = (channel>>24) & 255;

//            memcpy(m_bufferOut.data()+3*4, (const unsigned char*)d_imageIn.getValue().data() , m_numberBitesToSend*sizeof(unsigned char));
//            //d_bufferOut->setValue(m_bufferOut);

//            std::vector<int> numberBitesSendLoop;
//            numberBitesSendLoop.resize(m_numberOfConnectedClient);
//            m_numberBitesSend.resize(m_numberOfConnectedClient);

//            for (unsigned int i=0; i<m_numberOfConnectedClient; i++){
//                while (m_numberBitesSend[i] < m_numberBitesToSend) {

//                    numberBitesSendLoop[i] =
//                            send(m_clientSocketVector[i], &m_bufferOut[m_numberBitesSend[i]], m_numberBitesToSend - m_numberBitesSend[i], MSG_NOSIGNAL);

//                    if (numberBitesSendLoop[i] == SOCKET_ERROR){
//                        m_clientSocketVector[i] = SOCKET_ERROR;
//                        break;
//                    }

//                    else
//                        m_numberBitesSend[i] += numberBitesSendLoop[i];
//                    }
//                    m_numberBitesSend[i] = 0;
//                }
//            m_numberBitesToSend = 0;
//            m_imageIn.copyFrom(width,height,channel,1,&m_bufferOut[3*4]);

//        }
//    }

    virtual void execute()
    {
        if(m_init)
            sendData();
    }
};

class tcpipServerThread{
public:
    SOCKET m_serverSocket;
    struct sockaddr_in m_serverSocketAddr;
    std::vector<struct sockaddr_in> m_clientSocketAddrVector;

    int m_port;
    bool initListen;

    tcpipServer *simu;

    tcpipServerThread(tcpipServer *tcpipserverClasse)
        : m_serverSocket(INVALID_SOCKET)
        , m_port(4013)
        , initListen(false)
  {
      this->simu = tcpipserverClasse;
      initThread();
  }

    void initThread(){

        // Creation du socket m_serverSocket
        m_serverSocket = socket(AF_INET, SOCK_STREAM,0);
        if (m_serverSocket == INVALID_SOCKET) {
            std::cerr << "ERROR: server socket unsuccessful" << std::endl;
            close(m_serverSocket);
            return;
        }

        memset(&m_serverSocketAddr, 0, sizeof(m_serverSocketAddr));
        m_serverSocketAddr.sin_family      = AF_INET;
        m_serverSocketAddr.sin_port        = htons(m_port);
        m_serverSocketAddr.sin_addr.s_addr = htonl(INADDR_ANY);


        if (bind(m_serverSocket, (sockaddr *)&m_serverSocketAddr, sizeof(sockaddr)) == SOCKET_ERROR){
            std::cerr << "Error: bind unsuccessful" << std::endl;
            close(m_serverSocket);
            return;
        }
        std::cout << "Bind Created" << std::endl;

        // Thread time: 0.1 s
        struct timeval tv;
        tv.tv_sec  = 0;
        tv.tv_usec = 100000;
        if (int err = setsockopt(m_serverSocket, SOL_SOCKET, SO_RCVTIMEO, (char *)&tv, sizeof(tv))) {
            std::cerr << "ERROR: setsockopt unsuccessful " << err << std::endl;
            close(m_serverSocket);
            return;
        }

        simu->m_runThread = true;
    }


    void threadListenFunction(){

        if (!initListen) {
            int l = listen(m_serverSocket, simu->d_numberOfMaxConnections.getValue());
            if (l == SOCKET_ERROR)
                std::cerr << "Error: listen unsuccessful" << std::endl;
            else
                initListen = true;
        }

        if(simu->m_numberOfConnectedClient != 0){
            for (unsigned int i=0; i<simu->m_numberOfConnectedClient; i++){
                if (simu->m_clientSocketVector[i] == SOCKET_ERROR) {
                    auto elemToRemove = simu->m_clientSocketVector.begin() + i;
                    simu->m_clientSocketVector.erase(elemToRemove);
                    simu->m_numberOfConnectedClient -= 1;
                }
            }
        }
        socklen_t crecsize = sizeof(sockaddr);
        int connection = accept(m_serverSocket, (sockaddr *)&m_clientSocketAddrVector[simu->m_numberOfConnectedClient], &crecsize);
        if (connection != INVALID_SOCKET) {
            simu->m_numberOfConnectedClient += 1;
            simu->m_clientSocketVector.resize(simu->m_numberOfConnectedClient);
            simu->m_clientSocketVector[simu->m_numberOfConnectedClient - 1] = connection;
        }

    }

    void operator()(){
        while(simu->m_runThread)
        {
            threadListenFunction();
        }

        if (m_serverSocket != INVALID_SOCKET)
            close(m_serverSocket);
   }

};

}


