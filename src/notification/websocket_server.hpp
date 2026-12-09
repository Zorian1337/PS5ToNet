/**
 * @file websocket_server.hpp
 * @brief WebSocket server header for push notifications
 */

#ifndef NOTIFICATION_WEBSOCKET_SERVER_HPP
#define NOTIFICATION_WEBSOCKET_SERVER_HPP

#include <string>
#include <vector>
#include <map>
#include <functional>

namespace custom_party {

// ============================================================================
// Connection Handler Type Definition
// ============================================================================

using ConnectionHandler = std::function<void(const std::string& session_id, const std::string& message)>;

// ============================================================================
// WebSocketServer Class
// ============================================================================

/**
 * @brief WebSocket server for handling push notification broadcasts
 */
class WebSocketServer {
public:
    /**
     * @brief Initialize the WebSocket server
     */
    void Initialize();
    
    /**
     * @brief Handle new client connection
     * 
     * @param session_id The session ID this client is connecting to
     */
    void OnConnection(const std::string& session_id);
    
    /**
     * @brief Handle client disconnection
     * 
     * @param session_id The session the client was connected to
     * @param client_id The disconnected client's identifier
     */
    void OnDisconnect(const std::string& session_id, const std::string& client_id);
    
    /**
     * @brief Broadcast a message to all clients in a session
     * 
     * @param session_id Target session ID
     * @param event_type Type of notification event (e.g., "PARTICIPANT_JOINED")
     * @param payload Message content to broadcast
     */
    void Broadcast(const std::string& session_id, 
                  const std::string& event_type,
                  const std::string& payload);
    
    /**
     * @brief Handle incoming WebSocket message from client
     * 
     * @param session_id Session ID where message was received
     * @message Raw message content
     */
    void HandleMessage(const std::string& session_id, const std::string& message);
    
    /**
     * @brief Set connection handler callback
     * 
     * @param handler Callback function for incoming connections
     */
    void SetConnectionHandler(ConnectionHandler handler);
    
    /**
     * @brief Get list of currently connected sessions
     * 
     * @return Vector of session IDs with active connections
     */
    std::vector<std::string> GetConnectedSessions() const;

private:
    // Map from session_id to connection data
    struct SessionData {
        std::vector<std::string> connections;  // Client identifiers in this session
    };
    
    std::map<std::string, SessionData> client_sessions_;
    ConnectionHandler connection_handler_;
};

}  // namespace custom_party

#endif  // NOTIFICATION_WEBSOCKET_SERVER_HPP
