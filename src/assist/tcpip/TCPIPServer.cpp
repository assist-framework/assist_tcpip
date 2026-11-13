#include <assist/tcpip/TPCIPServer.h>
#include <assist/core/ObjectFactory.h>

namespace assist::tcpipserver {

int TCPIPServerClass = core::ObjectFactory::RegisterObject().add<tcpipServer>("TCPIPServer");

void tcpipServer::sendData(){
    if (d_port.getValue() == 0) return;

    if (!m_runThread) {
        if (m_thread != NULL)
            delete m_thread;
        m_thread = new boost::thread(tcpipServerThread(this));
    }

    if((m_numberOfConnectedClient != 0) && d_imageIn.getValue().width() != 0){

        unsigned int width = d_imageIn.getValue().width();
        unsigned int height = d_imageIn.getValue().height();
        unsigned int channel = d_imageIn.getValue().channels();

        m_numberBitesToSend = width*height*channel + 3*4;
        m_bufferSize = m_numberBitesToSend;

        m_bufferOut.resize(m_numberBitesToSend);

        m_bufferOut[0] = width & 255;
        m_bufferOut[1] = (width>>8) & 255;
        m_bufferOut[2] = (width>>16) & 255;
        m_bufferOut[3] = (width>>24) & 255;

        m_bufferOut[4] = height & 255;
        m_bufferOut[5] = (height>>8) & 255;
        m_bufferOut[6] = (height>>16) & 255;
        m_bufferOut[7] = (height>>24) & 255;

        m_bufferOut[8] = channel & 255;
        m_bufferOut[9] = (channel>>8) & 255;
        m_bufferOut[10] = (channel>>16) & 255;
        m_bufferOut[11] = (channel>>24) & 255;

        memcpy(m_bufferOut.data()+3*4, (const unsigned char*)d_imageIn.getValue().data() , m_numberBitesToSend*sizeof(unsigned char));

        std::vector<int> numberBitesSendLoop;
        numberBitesSendLoop.resize(m_numberOfConnectedClient);
        m_numberBitesSend.resize(m_numberOfConnectedClient);

        for (unsigned int i=0; i<m_numberOfConnectedClient; i++){
            while (m_numberBitesSend[i] < m_numberBitesToSend) {

                numberBitesSendLoop[i] =
                        send(m_clientSocketVector[i], &m_bufferOut[m_numberBitesSend[i]], m_numberBitesToSend - m_numberBitesSend[i], MSG_NOSIGNAL);

                if (numberBitesSendLoop[i] == SOCKET_ERROR){
                    m_clientSocketVector[i] = SOCKET_ERROR;
                    break;
                }

                else
                    m_numberBitesSend[i] += numberBitesSendLoop[i];
                }
                m_numberBitesSend[i] = 0;
            }
        m_numberBitesToSend = 0;
        m_imageIn.copyFrom(width, height, channel, 1, 1, &m_bufferOut[3*4]);

    }
}

}

