/**
 * @file np_interceptor.hpp
 * @brief Interceptor layer to replace Sony NP manager calls header
 */

#ifndef NETMAN_NP_INTERCEPTOR_HPP
#define NETMAN_NP_INTERCEPTOR_HPP

#include <string>
#include <vector>
#include <memory>
#include "../databaseschema/schema.hpp"
#include "../notification/notification_service.hpp"

namespace custom_party {

// ============================================================================
// SessionManager Forward Declaration
// ============================================================================

class SessionManager;

// ============================================================================
// MessagingSystem Forward Declaration  
// ============================================================================

class MessagingSystem;

// ============================================================================
// NpInterceptor Class
// ============================================================================

/**
 * @brief Interceptor layer to replace Sony NP manager calls
 */
class NpInterceptor {
public:
    /**
     * @brief Construct an NpInterceptor instance
     */
    NpInterceptor();
    
    /**
     * @brief Initialize the interceptor with server address
     * 
     * @param host Server hostname or IP
     * @param port Server port number
     */
    void Initialize(const std::string& host, int port);
    
    /**
     * @brief Enable or disable interception
     * 
     * @param enabled true to enable interception, false to pass through
     */
    void SetEnabled(bool enabled);
    
    /**
     * @brief Check if interception is currently enabled
     * 
     * @return true if interception is active
     */
    bool IsEnabled() const;
    
    /**
     * @brief Intercept session creation call
     * 
     * @param group_id Group identifier for the party
     * @param participant Information about creating participant
     * @return ErrorCode Result of operation (SUCCESS or error code)
     */
    int32_t InterceptSessionCreate(const std::string& group_id, 
                                  const ParticipantInfo& participant);
    
    /**
     * @brief Intercept session join call
     * 
     * @param session_id Session ID to join
     * @param participant Information about joining participant
     * @return ErrorCode Result of operation
     */
    int32_t InterceptSessionJoin(const std::string& session_id, 
                               const ParticipantInfo& participant);
    
    /**
     * @brief Intercept session leave call
     * 
     * @param session_id Session ID to leave
     * @param online_id Online ID of user leaving
     * @return ErrorCode Result of operation
     */
    int32_t InterceptSessionLeave(const std::string& session_id, 
                                const std::string& online_id);
    
    /**
     * @brief Intercept message send call
     * 
     * @param group_id Group identifier
     * @param thread_id Thread identifier within group
     * @param content Message content to send
     * @return ErrorCode Result of operation
     */
    int32_t InterceptSendMessage(const std::string& group_id, 
                               const std::string& thread_id,
                               const std::string& content);
    
    /**
     * @brief Intercept session participant query call
     * 
     * @param session_id Session ID to query participants for
     * @return Number of participants found (or error code)
     */
    int32_t InterceptGetSessionParticipants(const std::string& session_id);
    
    /**
     * @brief Intercept device pairing call
     * 
     * @param device_id Device identifier being paired
     * @param console_id Console/system identifier
     * @return ErrorCode Result of operation
     */
    int32_t InterceptDevicePair(const std::string& device_id, 
                               const std::string& console_id);
    
    /**
     * @brief Intercept push notification call
     * 
     * @param session_id Session ID for the notification
     * @param notif Notification to send
     * @return ErrorCode Result of operation
     */
    int32_t InterceptPushNotification(const std::string& session_id, 
                                    const Notification& notif);

private:
    bool enabled_;  // Whether interception is active
    std::string redirect_host_;  // Host for redirects (if needed)
    
    SessionManager* session_manager_ = nullptr;  // Custom session manager
    MessagingSystem* messaging_system_ = nullptr;  // Custom messaging system
    NotificationService* notification_service_ = nullptr;  // Custom notification service
};

// ============================================================================
// NpManagerReplacement Class (Full NP Manager Replacement)
// ============================================================================

/**
 * @brief Complete replacement for Sony's NP manager functionality
 */
class NpManagerReplacement {
public:
    /**
     * @brief Construct an NpManagerReplacement instance
     */
    NpManagerReplacement();
    
    /**
     * @brief Initialize the NP manager replacement
     * 
     * @param host Server hostname or IP
     * @param port Server port number
     */
    void Initialize(const std::string& host, int port);
    
    /**
     * @brief Create a new voice chat session (replaces Cmd Session Create)
     * 
     * @param group_id Group identifier for the party
     * @param participant Information about creating participant
     * @return ErrorCode Result of operation
     */
    int32_t CreateSession(const std::string& group_id, 
                         const ParticipantInfo& participant);
    
    /**
     * @brief Join an existing voice chat session
     * 
     * @param session_id Session ID to join
     * @param participant Information about joining participant
     * @return ErrorCode Result of operation
     */
    int32_t JoinSession(const std::string& session_id, 
                       const ParticipantInfo& participant);
    
    /**
     * @brief Leave a voice chat session
     * 
     * @param session_id Session ID to leave
     * @param online_id Online ID of user leaving
     * @return ErrorCode Result of operation
     */
    int32_t LeaveSession(const std::string& session_id, 
                        const std::string& online_id);
    
    /**
     * @brief Send a message in a group (cloud messaging replacement)
     * 
     * @param group_id Group identifier
     * @param thread_id Thread identifier within group
     * @param content Message content to send
     * @return ErrorCode Result of operation
     */
    int32_t SendMessage(const std::string& group_id, 
                       const std::string& thread_id,
                       const std::string& content);
    
    /**
     * @brief Get list of participants in a session
     * 
     * @param session_id Session ID to query
     * @return Vector of participant information
     */
    std::vector<ParticipantInfo> GetSessionParticipants(const std::string& session_id);
    
    /**
     * @brief Pair a device with the system (device authentication)
     * 
     * @param device_id Device identifier being paired
     * @param console_id Console/system identifier
     * @return ErrorCode Result of operation
     */
    int32_t PairDevice(const std::string& device_id, 
                      const std::string& console_id);
    
    /**
     * @brief Send a push notification to session participants
     * 
     * @param session_id Session ID for the notification
     * @param notif Notification to send
     * @return ErrorCode Result of operation
     */
    int32_t SendPushNotification(const std::string& session_id, 
                                const Notification& notif);

private:
    std::unique_ptr<NpInterceptor> interceptor_;  // Interceptor layer
    AuthTokenManager* auth_manager_ = nullptr;  // Token management
    
    /**
     * @brief Set the authentication manager for token operations
     * 
     * @param manager Authentication manager instance
     */
    void SetAuthManager(AuthTokenManager* manager);
};

// ============================================================================
// Legacy API Functions (for compatibility with existing code)
// ============================================================================

/**
 * @brief Create a new voice chat session (legacy API)
 * 
 * @param group_id Group identifier for the party
 * @param participant Information about creating participant
 * @param is_private Whether this is a private or open group
 * @return ErrorCode Result of operation
 */
int32_t CreateSession(const std::string& group_id, 
                     const ParticipantInfo& participant,
                     bool is_private = false);

/**
 * @brief Join an existing voice chat session (legacy API)
 * 
 * @param session_id Session ID to join
 * @param participant Information about joining participant
 * @return ErrorCode Result of operation
 */
int32_t JoinSession(const std::string& session_id, 
                   const ParticipantInfo& participant);

/**
 * @brief Leave a voice chat session (legacy API)
 * 
 * @param session_id Session ID to leave
 * @param online_id Online ID of user leaving
 * @return ErrorCode Result of operation
 */
int32_t LeaveSession(const std::string& session_id, 
                    const std::string& online_id);

/**
 * @brief Send a message in a group (legacy API)
 * 
 * @param group_id Group identifier
 * @param thread_id Thread identifier within group
 * @param content Message content to send
 * @return ErrorCode Result of operation
 */
int32_t SendMessage(const std::string& group_id, 
                   const std::string& thread_id,
                   const std::string& content);

/**
 * @brief Get list of participants in a session (legacy API)
 * 
 * @param session_id Session ID to query
 * @return Vector of participant information
 */
std::vector<ParticipantInfo> GetSessionParticipants(const std::string& session_id);

/**
 * @brief Pair a device with the system (legacy API)
 * 
 * @param device_id Device identifier being paired
 * @param console_id Console/system identifier
 * @return ErrorCode Result of operation
 */
int32_t PairDevice(const std::string& device_id, 
                  const std::string& console_id);

/**
 * @brief Send a push notification (legacy API)
 * 
 * @param session_id Session ID for the notification
 * @param notif Notification to send
 * @return ErrorCode Result of operation
 */
int32_t SendPushNotification(const std::string& session_id, 
                            const Notification& notif);

// ============================================================================
// Global Variables (for legacy API access)
// ============================================================================

extern std::unique_ptr<SessionManager> g_session_manager;
extern std::unique_ptr<NpManagerReplacement> g_np_manager_replacement;

}  // namespace custom_party

#endif  // NETMAN_NP_INTERCEPTOR_HPP
