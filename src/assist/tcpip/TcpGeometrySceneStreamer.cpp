#include <assist/core/ObjectFactory.h>
#include <assist/tcpip/TcpGeometrySceneStreamer.h>

namespace assist::tcpip {
int TcpGeometrySceneStreamerClass = core::ObjectFactory::RegisterObject()
    .add<TcpGeometrySceneStreamer>("Native TCP geometry streamer, explicitly signaled, no load-time socket");
} // namespace assist::tcpip
