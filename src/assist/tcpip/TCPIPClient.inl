#pragma once

#include <assist/tcpip/TPCIPClient.h>

namespace assist::tcpipclient {

tcpipclient::tcpipclient()
    : d_scheduler(initLink(&d_scheduler, "scheduler", "Scheduler"))
    , d_addr(initParams(&d_addr, std::string("10.0.10.45"), "multicastAddress", "MulticastAddress"))
    , d_port(initParams(&d_port, 4013, "dataPort", "DataPort"))
    , d_image(initLink(&d_image, "image", "Image"))
    , d_scale(initParams(&d_scale, 1.0, "scale", "scale markers"))
    , m_readyThread(0)
    , m_init(false)
    , m_imageSizeWidth(0)
    , m_imageSizeHeight(0)
    , m_imageSizeChannel(0)
    , m_newData(false)
    , m_bufferSize(0)
    , m_readBuffer(0)
{
    m_thread     = NULL;
    m_runThread = false;

    installTask(std::bind(&tcpipclient::execute,this))
            .addRequirements<core::TaskRequirement_Connected>({&d_image,&d_scheduler})
            .addInputs<core::TaskInput_OnEvent<core::TaskEvent_Modification> >({&d_scheduler})
            .addInputs<core::TaskInput_OnTaskValidation >();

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

    if (m_newData && (!m_readBuffer.empty())){
        {
            const std::lock_guard<std::mutex> lock(m_mutex);
            m_image.copyFrom(m_imageSizeWidth,m_imageSizeHeight,m_imageSizeChannel,1,&m_readBuffer[0]);
//            double max = m_readBuffer[0];
//            for (int i=0; i<100000; i++) {
//                if (m_readBuffer[i] > max)
//                    max = m_readBuffer[i];
//            }
//            std::cout << "max: " << max << std::endl;
        }
        d_image.setValue(m_image);
        m_newData = false;
    }
}


//// Thread functions

tcpipClientThread::tcpipClientThread(tcpipclient *tcpipclientClasse, const std::string & addr, int port)
    : m_dataSocket(INVALID_SOCKET),
      m_numberBitesRead(0),
      m_numberBitesToRead(0),
      m_writeBuffer(0)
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

void tcpipClientThread::switchBuffer(){
    const std::lock_guard<std::mutex> lock(simu->m_mutex);
    std::vector<unsigned char>* temp = &simu->m_readBuffer;
    simu->m_readBuffer = m_writeBuffer;
    m_writeBuffer = *temp;
}

void tcpipClientThread::threadReceiveFunction() {

    auto ReadyToRead = [this]() {
        switchBuffer();
        unsigned int width = 0;
        unsigned int height = 0;
        unsigned int channel = 0;
        if(m_numberBitesRead == 0
                    && recv(m_dataSocket, &width, 4, 0) != SOCKET_ERROR) {
                recv(m_dataSocket, &height, 4, 0);
                recv(m_dataSocket, &channel, 4, 0);

                simu->m_imageSizeWidth = width;
                simu->m_imageSizeHeight = height;
                simu->m_imageSizeChannel = channel;

                m_numberBitesToRead = width * height * channel;
                simu->m_bufferSize = m_numberBitesToRead;

                //std::cout << "numberBitesToRead is equal to: " << m_numberBitesToRead << std::endl;
                m_writeBuffer.resize(m_numberBitesToRead);
                return true;
        }
        return false;
    };

    if (ReadyToRead()) {
        int numberBitesReadLoop = 0;
        {
            while (m_numberBitesRead < m_numberBitesToRead) {

                numberBitesReadLoop = recv(m_dataSocket, &m_writeBuffer[m_numberBitesRead], m_numberBitesToRead - m_numberBitesRead, 0);

                if (numberBitesReadLoop == SOCKET_ERROR) {
                    std::cerr << "Error numberBitesReadLoop is equal to: " << SOCKET_ERROR << std::endl;
                    return;
                }
                else
                    m_numberBitesRead+=numberBitesReadLoop;
            }

            m_numberBitesRead =0;
            m_numberBitesToRead =0;
            simu->m_newData = true;
        }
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
