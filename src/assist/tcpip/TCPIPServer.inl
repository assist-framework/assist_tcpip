#pragma once

#include <assist/tcpip/TPCIPServer.h>

int NatNetVersion[4] = {2, 9, 0, 0};
int ServerVersion[4] = {2, 9, 0, 0};

namespace assist::tcpipserver {

tcpipserver::tcpipserver()
    : d_scheduler(initLink(&d_scheduler, "scheduler", "Scheduler"))
    , d_addr(initParams(&d_addr, std::string("192.168.122.65"), "multicastAddress", "MulticastAddress"))
    , d_port(initParams(&d_port, 4013, "dataPort", "DataPort"))
    , d_image(initLink(&d_image, "image", "Image"))
    , d_scale(initParams(&d_scale, 1.0, "scale", "scale markers"))
    , m_port(4013)
    , m_init(false)
    , m_sendBufferPtr(nullptr)
{
    m_thread = NULL;
    m_runThread = false;

    installTask({&d_scheduler}, std::bind(&tcpipserver::execute,this))
            .addPolicy<core::TaskPolicy_Required>(std::list<core::BaseLink*>{&d_image});

    init();
}

tcpipserver::~tcpipserver() {
    if (m_thread) {
        std::cout << "Waiting to destroy them_thread";
        m_runThread = false;
        m_thread->interrupt();
        delete m_thread;
    }
}

void tcpipserver::init()
{
    constructImage();
    sendData();
    m_init = true;
}

void tcpipserver::sendData() {
    if (d_port.getValue() == 0) return;

    if (!m_runThread) {
        if (m_thread != NULL)
            delete m_thread;
        m_thread = new boost::thread(tcpipServerThread(this));
    }

//    if(m_init){
//        m_image.copyFrom(140,140,1,1,m_sendBufferPtr);
//        d_image->setValue(m_image);
//    }
}


//// Thread functions

tcpipServerThread::tcpipServerThread(tcpipserver *tcpipclientClasse)
    : m_serverSocket(INVALID_SOCKET),
      m_clientSocket(INVALID_SOCKET),
      m_numberBitesSend(0),
      m_numberBitesToSend(0),
      m_port(4013),
      m_maxNumberOfConnections(5)
{
    this->simu = tcpipclientClasse;
    init();
}

void tcpipServerThread::init() {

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
    if (listen(m_serverSocket, m_maxNumberOfConnections) == SOCKET_ERROR){
        std::cerr << "Error: listen unsuccessful" << std::endl;
        close(m_serverSocket);
        return;
    }
    printf("Connection on the port %d is open, waiting for connection... \n", m_serverSocketAddr.sin_port);
    socklen_t crecsize = sizeof(sockaddr);
    m_clientSocket = accept(m_serverSocket, (sockaddr *)&m_clientSocketAddr, &crecsize);
    if (m_clientSocket != INVALID_SOCKET)
        printf("A client is connected \n");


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

void tcpipServerThread::threadSendFunction() {

    auto ReadyToSend = [this]() {
        if(m_numberBitesSend == 0
                    && send(m_clientSocket, &m_width_1, 1, 0) != SOCKET_ERROR) {
                send(m_clientSocket, &m_width_2, 1, 0);
                send(m_clientSocket, &m_height_1, 1, 0);
                send(m_clientSocket, &m_height_2, 1, 0);
                m_numberBitesToSend = (m_width_1 + m_width_2) * (m_height_1 + m_height_2);
                simu->m_bufferSize = m_numberBitesToSend;
                //std::cout << "m_numberBitesToSend is equal to: " << m_numberBitesToSend << std::endl;
                return true;
        }
        return false;
    };

    if (ReadyToSend()) {
        int numberBitesSendLoop = 0;
        {
            while (numberBitesSendLoop < m_numberBitesToSend) {
                numberBitesSendLoop = send(m_clientSocket, &simu->m_sendBufferPtr[m_numberBitesSend], m_numberBitesToSend - m_numberBitesSend, 0);
                //std::cout << "numberBitesSendLoop is equal to: " << numberBitesSendLoop << std::endl;
                if (numberBitesSendLoop == SOCKET_ERROR) {
                    std::cerr << "Error numberBitesSendLoop is equal to: " << SOCKET_ERROR << std::endl;
                    return;
                }
                else
                    m_numberBitesSend += numberBitesSendLoop;
            }
            //std::cout << "Number of processed bites: " << m_numberBitesSend << std::endl;
            m_numberBitesSend = 0;
            m_numberBitesToSend = 0;
        }
    }
}

void tcpipServerThread::operator()(){
    while(simu->m_runThread)
    {
        threadSendFunction() ;
    }

    if (m_serverSocket != INVALID_SOCKET)
        close(m_serverSocket);
}


} // end namespace tcpipserver
