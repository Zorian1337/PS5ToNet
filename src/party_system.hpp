/**
 * @file party_system.hpp
 * @brief Public API header for Custom Party System Server
 */

#ifndef PARTY_SYSTEM_HPP
#define PARTY_SYSTEM_HPP

#include <string>
#include <vector>

namespace custom_party {

// ============================================================================
// Error Codes (matching Sony's 0x%08x format)
// ============================================================================

enum ErrorCode : int32_t {
    SUCCESS = 0,                    // Operation succeeded
    ERROR_NOT_AUTHORIZED = -1,      // Caller not authenticated
    ERROR_SESSION_NOT_FOUND = -2,   // Session doesn't exist
    ERROR_DATABASE_OPEN_FAILED = -3,// Failed to open database
    ERROR_DATABASE_PREPARE_FAILED = -4,  // SQL prepare failed
    ERROR_DATABASE_ERROR = -5,       // Database operation error
    ERROR_VOICE_STREAM_INIT_FAILED = -6,  // Voice stream init failed
    ERROR_NO_RECIPIENTS = -7,        // No clients to send notification to
    ERROR_NOT_INITIALIZED = -8,      // System not initialized
};

// ============================================================================
// Function Prototypes (Public API)
// ============================================================================

/**
 * @brief Initialize the custom party system server
 * 
 * @param database_path Path to SQLite database file
 * @return ErrorCode Result of initialization
 */
ErrorCode SystemInitialize(const std::string& database_path);

/**
 * @brief Create a new voice chat session (replaces Cmd Session Create)
 * 
 * @param group_id Group identifier for the party
 * @param participant Information about creating participant
 * @param is_private Whether this is a private or open group
 * @return ErrorCode Result of session creation
 */
ErrorCode CreateVoiceSession(const std::string& group_id, 
                             const ParticipantInfo& participant,
                             bool is_private = false);

/**
 * @brief Join an existing voice chat session
 * 
 * @param session_id Session ID to join (32-bit hex format)
 * @param participant Information about joining participant
 * @return ErrorCode Result of join operation
 */
ErrorCode JoinSession(const std::string& session_id, 
                     const ParticipantInfo& participant);

/**
 * @brief Leave a voice chat session
 * 
 * @param session_id Session ID to leave
 * @param online_id Online ID of user leaving
 * @return ErrorCode Result of leave operation
 */
ErrorCode LeaveSession(const std::string& session_id, 
                      const std::string& online_id);

/**
 * @brief Send a message in a group (cloud messaging replacement)
 * 
 * @param group_id Group identifier
 * @param thread_id Thread identifier within group
 * @param content Message content to send
 * @return ErrorCode Result of message sending
 */
ErrorCode SendMessage(const std::string& group_id, 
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
 * @brief Get error string from error code (for debugging)
 * 
 * @param error_code Error code to convert to string
 * @return Human-readable error message
 */
const char* GetErrorString(int32_t error_code);

// ============================================================================
// Type Definitions for External Use
// ============================================================================

/**
 * @brief Participant information structure (for API calls)
 */
struct ParticipantInfo {
    std::string online_id;                   // User's online ID (required)
    std::string account_id;                  // Account ID (optional, defaults to empty)
};

}  // namespace custom_party

// ============================================================================
// Usage Example
// ============================================================================

/*
 * To use this API in your application:
 * 
 * #include "party_system.hpp"
 * using namespace custom_party;
 * 
 * int main() {
 *     // Initialize system with database path
 *     ErrorCode result = SystemInitialize("party_system.db");
 *     
 *     if (result != SUCCESS) {
 *         std::cerr << "Failed to initialize: " << GetErrorString(result) << std::endl;
 *         return -1;
 *     }
 *     
 *     // Create a voice chat session
 *     ParticipantInfo host;
 *     host.online_id = "HOST_USER";
 *     
 *     result = CreateVoiceSession("my_party", host, false);
 *     
 *     if (result == SUCCESS) {
 *         std::cout << "Party created successfully!" << std::endl;
 *         
 *         // Join as another user
 *         ParticipantInfo guest;
 *         guest.online_id = "GUEST_USER";
 *         result = JoinSession("my_party", guest);
 *     }
 *     
 *     return 0;
 * }
 */

#endif  // PARTY_SYSTEM_HPP
