#include "TCPIPServer.inl"
#include <assist/core/ObjectFactory.h>

namespace assist::tcpipserver {

int TCPIPServerClass = core::RegisterObject("TCPIPServer")
.add<tcpipserver>();
}

