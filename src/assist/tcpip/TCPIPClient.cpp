#include "TCPIPClient.inl"
#include <assist/core/ObjectFactory.h>

namespace assist::tcpipclient {

int TCPIPClientClass = core::ObjectFactory::RegisterObject().add<tcpipclient>("TCPIPClient");
}

