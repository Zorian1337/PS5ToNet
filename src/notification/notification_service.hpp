/**
 * @file notification_service.hpp
 * @brief Push notification service for replacing Sony's envelope service
 */

#ifndef NOTIFICATION_SERVICE_HPP
#define NOTIFICATION_SERVICE_HPP

#include <string>
#include <vector>
#include <map>
#include <memory>
#include <functional>

namespace custom_party {

/**
 * @brief Notification type enumeration (matches Sony protocol)
 */
enum class NotificationType {
    SESSION_CREATE,      // New session created
    PARTICIPANT_JOINED,  // User joined session
    PARTICIPANT_LEFT,    // User left session
    MESSAGE_RECEIVED,    // Message received in group
    VOICE_DATA,          // Voice chat data packet
    SYSTEM_MESSAGE       // System-wide notification
};

/**
 * @brief Notification payload structure
 */
struct Notification {
    std::string type;              // NotificationType as string
    std::string session_id;        // Session ID this notification is for
    std::string group_id;          // Group ID (if applicable)
    std::string online_id;         // User's online ID
    std::string message;           // Message content or data payload
    int64_t timestamp;             // Unix timestamp when created
};

/**
 * @brief Client registration info
 */
struct ClientInfo {
    std::string client_id;         // Unique client identifier
    std::string session_id;        // Session this client is in (if any)
    std::string group_id;          // Group ID (if applicable)
    int32_t api_id;                // API ID from Sony protocol
};

/**
 * @brief Push Notification Service Class
 */
class NotificationService {
public:
    /**
     * Initialize notification service with WebSocket server
     */
    void Initialize(const std::string& host = "ena.yourdomain.net", 
                   int port = 8080);

    /**
     * Register a client for notifications
     */
    void RegisterClient(const ClientInfo& client);

    /**
     * Unregister a client from notification service
     */
    void UnregisterClient(const std::string& client_id);

    /**
     * Send notification to specific session/group
     */
    int32_t SendNotification(const Notification& notif);

    /**
     * Broadcast notification to all clients in a group
     */
    int32_t BroadcastToGroup(const std::string& group_id, 
                            const Notification& notif);

    /**
     * Get list of registered clients for a session/group
     */
    std::vector<ClientInfo> GetRecipients(const std::string& target_id);

    /**
     * Check if client is currently connected
     */
    bool IsClientConnected(const std::string& client_id) const;

private:
    /**
     * Parse notification payload to extract metadata
     */
    NotificationInfo ParseNotificationPayload(
        const std::string& type, 
        const std::string& payload);

    /**
     * Generate unique session ID for this connection
     */
    std::string GenerateSessionId();

    // WebSocket server (placeholder - actual implementation depends on framework)
    class WebSocketServer {
    public:
        void Initialize() {}
        void Start() {}
        void Broadcast(const std::string& session_id, 
                      const std::string& event_type,
                      const std::string& payload);
        
        // Add more methods as needed
    };

    std::unique_ptr<WebSocketServer> websocket_server_;
    std::map<std::string, ClientInfo> client_registry_;  // client_id -> info
    std::map<std::string, std::vector<ClientInfo>> group_clients_;  // group_id -> clients
};

}  // namespace custom_party

#endif  // NOTIFICATION_SERVICE_HPP
