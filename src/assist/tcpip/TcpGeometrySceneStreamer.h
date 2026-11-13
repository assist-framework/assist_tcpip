#pragma once
#include <sofa/topology/Element.h>
#include <sofa/geometry/Triangle.h>
#include <sofa/type/vector.h>
#include <array>
#include <sstream>
#include <cstdint>

#include <assist/core/type/Vec.h>
#include <assist/core/type/RigidTypes.h>
#include <assist/core/model/nodes/SimpleTaskNode.h>
#include <assist/core/model/Base.h>

#include <cerrno>
#include <cstdint>
#include <cstring>
#include <cmath>
#include <arpa/inet.h>
#include <poll.h>
#include <string>
#include <utility>
#include <vector>
#include <fcntl.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

namespace assist::tcpip {

// Native implementation of SOFA NetworkPlugin's TCPserver/SceneStreamer for
// the two OptiTrack objects. The legacy protocol uses native-endian int32
// length-prefixed TCP frames, zero-terminated strings and raw double arrays.
// Requests: "info" or "update" followed by name, type and template strings.
// Responses: 'i' followed by the object catalogue, or 'u' and object data.
class TcpGeometrySceneStreamer : public core::SimpleTaskNode,
                               public core::TaskInput_OnAnySignal {
public:
    using Rigid = core::Rigid<3, double>::Coord;
    core::Params<int> d_port;
    core::DataLinkIn<std::vector<Vec3d>> d_positions;
    core::DataLinkIn<std::vector<Rigid>> d_rigids;
    core::DataLinkIn<sofa::type::vector<sofa::topology::Element<sofa::geometry::Triangle>>> d_triangles{
        _init("triangles", "Liver surface triangle indices")};
    core::Params<std::string> p_rigid_pose{
        _init(std::string("1 2 4 0 0 0 1"), "rigid_pose", "Historical rigid transform")};

    TcpGeometrySceneStreamer()
        : core::TaskInput_OnAnySignal("signal", "Service scene-streaming requests")
        , d_port(_init(1234, "port", "Legacy TCP scene-streaming port"))
        , d_positions(_init("positions", "Tracked marker positions"))
        , d_rigids(_init("rigids", "Tracked rigid poses")) {}

    ~TcpGeometrySceneStreamer() override {
        for (const Client& client : m_clients) ::close(client.fd);
        if (m_listener >= 0) ::close(m_listener);
    }

    core::Params<bool> p_network_enabled{_init(false, "enable_network", "Explicit opt-in for listening on the TCP port")};

    void on_any_signal() override {
        if (!p_network_enabled.getValue()) return;
        if (!ensureListening()) return;
        acceptClients();
        ++m_revision;
        for (auto it = m_clients.begin(); it != m_clients.end();) {
            if (readRequests(*it) && flushReplies(*it)) {
                ++it;
            } else {
                ::close(it->fd);
                it = m_clients.erase(it);
            }
        }
    }

private:
    struct Client {
        int fd;
        std::string incoming;
        std::string outgoing;
        explicit Client(int socket) : fd(socket) {}
    };
    static constexpr std::size_t kMaxFrame = 4 * 1024 * 1024;
    static constexpr std::size_t kMaxBuffered = 8 * 1024 * 1024;
    static constexpr const char* kPositionName = "liver";
    static constexpr const char* kRigidName = "rigid";
    static constexpr const char* kPositionType = "NetworkPosition";
    static constexpr const char* kRigidType = "NetworkRigid";

    static void appendInt(std::string& dst, std::int32_t value) {
        dst.append(reinterpret_cast<const char*>(&value), sizeof(value));
    }
    static void appendDouble(std::string& dst, double value) {
        dst.append(reinterpret_cast<const char*>(&value), sizeof(value));
    }
    // The old WriteAccessor::write(std::string) sends bytes and a trailing NUL.
    static void appendString(std::string& dst, const std::string& value) {
        dst.append(value);
        dst.push_back('\0');
    }
    static bool readString(const std::string& src, std::size_t& pos, std::string& value) {
        const auto end = src.find('\0', pos);
        if (end == std::string::npos) return false;
        value.assign(src, pos, end - pos);
        pos = end + 1;
        return true;
    }
    static void appendObjectId(std::string& response, const char* name,
                               const char* type, std::int32_t revision) {
        appendString(response, name);
        appendString(response, type);
        appendString(response, ""); // Non-templated legacy SOFA component.
        appendInt(response, revision);
    }
    // DataSocket::flush() sends an int32 payload size then the bytes.
    static bool queueFrame(Client& client, const std::string& response) {
        if (response.size() > kMaxFrame || client.outgoing.size() + response.size() + 4 > kMaxBuffered)
            return false;
        appendInt(client.outgoing, static_cast<std::int32_t>(response.size()));
        client.outgoing += response;
        return true;
    }
    bool serviceRequest(Client& client, const std::string& request) {
        std::size_t pos = 0;
        std::string command;
        if (!readString(request, pos, command)) return false;
        std::string response;
        if (command == "info" && pos == request.size()) {
            response.push_back('i');
            appendInt(response, 3);
            appendObjectId(response, "liver", "NetworkPosition", m_revision);
            appendObjectId(response, "liver", "NetworkTriangle", m_revision);
            appendObjectId(response, "rigid", "NetworkRigid", m_revision);
            return queueFrame(client, response);
        }
        if (command != "update") return false;
        std::string name, type, templ;
        if (!readString(request, pos, name) || !readString(request, pos, type) ||
            !readString(request, pos, templ) || pos != request.size()) return false;
        if (!templ.empty()) return true;
        const bool isPosition = name == "liver" && type == "NetworkPosition";
        const bool isTriangle = name == "liver" && type == "NetworkTriangle";
        const bool isRigid = name == "rigid" && type == "NetworkRigid";
        if (!isPosition && !isTriangle && !isRigid) return true;
        response.push_back('u');
        appendObjectId(response, name.c_str(), type.c_str(), m_revision);
        if (isPosition) {
            const auto& points = d_positions.getValue();
            if (points.size() > 1000000) return false;
            appendInt(response, static_cast<std::int32_t>(points.size()));
            for (const auto& point : points)
                for (int k=0;k<3;++k) appendDouble(response,point[k]);
        } else if (isTriangle) {
            const auto& triangles = d_triangles.getValue();
            if (triangles.size() > 1000000) return false;
            appendInt(response, static_cast<std::int32_t>(triangles.size()));
            for (const auto& triangle : triangles)
                for (int k=0;k<3;++k)
                    appendInt(response,static_cast<std::int32_t>(triangle[k]));
        } else if (d_rigids.isConnected()) {
            const auto& rigids = d_rigids.getValue();
            if (rigids.size() > 1000000) return false;
            appendInt(response,static_cast<std::int32_t>(rigids.size()));
            for (const auto& rigid : rigids) {
                const auto& center=rigid.getCenter();
                const auto& rotation=rigid.getOrientation();
                for(int k=0;k<3;++k) appendDouble(response,center[k]);
                for(int k=0;k<4;++k) appendDouble(response,rotation[k]);
            }
        } else {
            std::istringstream input(p_rigid_pose.getValue());
            std::array<double,7> pose{};
            for (auto& value : pose)
                if (!(input >> value)) return false;
            std::string extra;
            if (input >> extra) return false;
            appendInt(response,1);
            for(double value : pose) appendDouble(response,value);
        }
        return queueFrame(client,response);
    }
    bool readRequests(Client& client) {
        char buffer[8192];
        for (;;) {
            const ssize_t count = ::recv(client.fd, buffer, sizeof(buffer), MSG_DONTWAIT);
            if (count == 0) return false;
            if (count < 0) {
                if (errno == EINTR) continue;
                if (errno == EAGAIN || errno == EWOULDBLOCK) break;
                return false;
            }
            if (client.incoming.size() + static_cast<std::size_t>(count) > kMaxBuffered)
                return false;
            client.incoming.append(buffer, static_cast<std::size_t>(count));
        }
        for (;;) {
            if (client.incoming.size() < sizeof(std::int32_t)) break;
            std::int32_t size = 0;
            std::memcpy(&size, client.incoming.data(), sizeof(size));
            if (size < 1 || static_cast<std::size_t>(size) > kMaxFrame) return false;
            const std::size_t frameSize = sizeof(size) + static_cast<std::size_t>(size);
            if (client.incoming.size() < frameSize) break;
            std::string request = client.incoming.substr(sizeof(size), static_cast<std::size_t>(size));
            client.incoming.erase(0, frameSize);
            if (!serviceRequest(client, request)) return false;
        }
        return true;
    }
    bool flushReplies(Client& client) {
        while (!client.outgoing.empty()) {
            const ssize_t count = ::send(client.fd, client.outgoing.data(),
                                         client.outgoing.size(), MSG_DONTWAIT | MSG_NOSIGNAL);
            if (count < 0) {
                if (errno == EINTR) continue;
                return errno == EAGAIN || errno == EWOULDBLOCK;
            }
            if (count == 0) return false;
            client.outgoing.erase(0, static_cast<std::size_t>(count));
        }
        return true;
    }
    bool ensureListening() {
        if (m_listener >= 0) return true;
        const int port = d_port.getValue();
        if (port <= 0 || port > 65535) return false;
        int socket = ::socket(AF_INET, SOCK_STREAM, 0);
        if (socket < 0) return false;
        int reuse = 1;
        ::setsockopt(socket, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse));
        sockaddr_in addr{};
        addr.sin_family = AF_INET;
        addr.sin_addr.s_addr = htonl(INADDR_ANY);
        addr.sin_port = htons(static_cast<std::uint16_t>(port));
        if (::bind(socket, reinterpret_cast<const sockaddr*>(&addr), sizeof(addr)) != 0 ||
            ::listen(socket, 8) != 0) { ::close(socket); return false; }
        const int flags = ::fcntl(socket, F_GETFL, 0);
        if (flags >= 0) ::fcntl(socket, F_SETFL, flags | O_NONBLOCK);
        m_listener = socket;
        return true;
    }
    void acceptClients() {
        for (;;) {
            int client = ::accept(m_listener, nullptr, nullptr);
            if (client < 0) {
                if (errno == EINTR) continue;
                break;
            }
            const int flags = ::fcntl(client, F_GETFL, 0);
            if (flags >= 0) ::fcntl(client, F_SETFL, flags | O_NONBLOCK);
            m_clients.emplace_back(client);
        }
    }
    int m_listener = -1;
    std::int32_t m_revision = -1;
    std::vector<Client> m_clients;
};


} // namespace assist::tcpip
