#pragma once

#include <assist/tcpip/TPCIPClient.h>

namespace assist::tcpipclient {

tcpipclient::tcpipclient()
    : d_scheduler(initLink(&d_scheduler, "scheduler", "Scheduler"))
    , d_addr(initParams(&d_addr, std::string("192.168.122.65"), "multicastAddress", "MulticastAddress"))
    , d_port(initParams(&d_port, 4013, "dataPort", "DataPort"))
    , d_image(initLink(&d_image, "image", "Image"))
    , d_scale(initParams(&d_scale, 1.0, "scale", "scale markers"))
    , m_readyThread(0)
    , m_init(false)
    , m_imageSizeWidth(0)
    , m_imageSizeHeight(0)
    , m_newData(false)
    , m_bufferSize(0)
{
    m_thread     = NULL;
    m_runThread = false;

    installTask({&d_scheduler}, std::bind(&tcpipclient::execute,this))
            .addPolicy<core::TaskPolicy_Required>(std::list<core::BaseLink*>{&d_image});
}

tcpipclient::~tcpipclient() {
    if (m_thread) {
        std::cout << "Waiting to destroy them_thread";
        m_runThread = false;
        m_thread->interrupt();
        delete m_thread;
    }
}

void tcpipclient::init()
{
    getData();
    m_init = true;
}

void tcpipclient::getData() {
    if (d_port.getValue() == 0) return;

    if (!m_runThread) {
        if (m_thread != NULL) delete m_thread;
        m_thread = new boost::thread(tcpipClientThread(this, d_addr.getValue(), d_port.getValue()));
    }

    if (m_newData){
        m_displayBufferPtr = new unsigned char[m_bufferSize + 1] {0};
        swapBuffer();
        //std::cout << "m_bufferSize is equal to: " << m_bufferSize << std::endl;
        {
            const std::lock_guard<std::mutex> lock(m_mutexDisplay);
            m_image.copyFrom(m_imageSizeWidth,m_imageSizeHeight,1,1,m_displayBufferPtr);
        }
        d_image->setValue(m_image);
        m_newData = false;
    }
}

void tcpipclient::swapBuffer(){
    const std::lock_guard<std::mutex> lock(m_mutexDisplay);
    unsigned char* temp = m_displayBufferPtr;
    m_displayBufferPtr = m_readBufferPtr;
    m_readBufferPtr = temp;
}

//// Thread functions

tcpipClientThread::tcpipClientThread(tcpipclient *tcpipclientClasse, const std::string & addr, int port)
    : m_dataSocket(INVALID_SOCKET),
      m_numberBitesRead(0),
      m_numberBitesToRead(0)
{
    this->simu = tcpipclientClasse;
    init(addr.c_str(),port);
}

void tcpipClientThread::init(const char *addr, int port) {

    // Creation du socket m_DataSocket
    m_dataSocket = socket(AF_INET, SOCK_STREAM,0);
    if (m_dataSocket == INVALID_SOCKET) {
        std::cerr << "ERROR: socket unsuccessful" << std::endl;
        close(m_dataSocket);
        return;
    }

    memset(&m_mySocketAddr, 0, sizeof(m_mySocketAddr));
    m_mySocketAddr.sin_family      = AF_INET;
    m_mySocketAddr.sin_port        = htons(port);
    m_mySocketAddr.sin_addr.s_addr = inet_addr(addr)  ;

    printf("Trying to connect to %s on the port %d\n", inet_ntoa(m_mySocketAddr.sin_addr), htons(m_mySocketAddr.sin_port));

    if (connect(m_dataSocket, (sockaddr *)&m_mySocketAddr, sizeof(sockaddr)) == SOCKET_ERROR) {
        std::cerr << "ERROR: Connection Failed" << std::endl;
        close(m_dataSocket);
        return;
    }
    else
        printf("Connexion à %s sur le port %d\n", inet_ntoa(m_mySocketAddr.sin_addr), htons(m_mySocketAddr.sin_port));

    // Thread time: 0.1 s
    struct timeval tv;
    tv.tv_sec  = 0;
    tv.tv_usec = 100000;
    if (int err = setsockopt(m_dataSocket, SOL_SOCKET, SO_RCVTIMEO, (char *)&tv, sizeof(tv))) {
        std::cerr << "ERROR: setsockopt unsuccessful " << err << std::endl;
        close(m_dataSocket);
        return;
    }

    simu->m_runThread = true;
}

void tcpipClientThread::threadReceiveFunction() {

    auto ReadyToRead = [this]() {
        int width_1 = 0;
        if(m_numberBitesRead == 0
                    && recv(m_dataSocket, &width_1, 1, 0) != SOCKET_ERROR) {
                int width_2 = 0;
                int height_1 =0;
                int height_2 =0;
                recv(m_dataSocket, &width_2, 1, 0);
                recv(m_dataSocket, &height_1, 1, 0);
                recv(m_dataSocket, &height_2, 1, 0);
                const unsigned int widthImage = width_1 + width_2;
                const unsigned int heightImage = height_1 + height_2;
                simu->m_imageSizeWidth = widthImage;
                simu->m_imageSizeHeight = heightImage;
                //std::cout << "Image Size Width: " << widthImage << std::endl;
                //std::cout << "Image Size Height: " << heightImage << std::endl;

                m_numberBitesToRead = widthImage * heightImage;
                simu->m_bufferSize = m_numberBitesToRead;
                //std::cout << "numberBitesToRead is equal to: " << m_numberBitesToRead << std::endl;
                simu->m_readBufferPtr = new unsigned char[m_numberBitesToRead + 1] {0};
                return true;
        }
        return false;
    };

    if (ReadyToRead()) {
        int numberBitesReadLoop = 0;
        {
            std::mutex m_mutexRead;
            const std::lock_guard<std::mutex> lock(m_mutexRead);
            //std::cout << "m_mutexRead is lock" << std::endl;
            while (m_numberBitesRead < m_numberBitesToRead) {
                numberBitesReadLoop = recv(m_dataSocket, &simu->m_readBufferPtr[m_numberBitesRead], m_numberBitesToRead - m_numberBitesRead, 0);
                //std::cout << "numberBitesReadLoop is equal to: " << numberBitesReadLoop << std::endl;
                //std::cout << "numberBitesRead total is equal to: " << m_numberBitesRead << std::endl;
                if (numberBitesReadLoop == SOCKET_ERROR) {
                    std::cerr << "Error numberBitesReadLoop is equal to: " << SOCKET_ERROR << std::endl;
                    return;
                }
                else
                    m_numberBitesRead+=numberBitesReadLoop;
            }
            //std::cout << "Number of processed bites: " << m_numberBitesRead << std::endl;
            m_numberBitesRead =0;
            m_numberBitesToRead =0;
            simu->m_newData = true;
        }
        //std::cout << "m_mutexRead is unlock" << std::endl;
    }
}

void tcpipClientThread::operator()(){
    while(simu->m_runThread)
    {
        threadReceiveFunction() ;
    }
    if (m_dataSocket != INVALID_SOCKET) close(m_dataSocket);
}

}  // end namespace assist::tcpipclient
