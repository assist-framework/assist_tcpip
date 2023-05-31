#include "TCPIPClient.inl"
#include <assist/core/ObjectFactory.h>

namespace assist::tcpipclient {

int TCPIPClientClass = core::RegisterObject("TCPIPClient")
.add_task<tcpipclient>();
}

