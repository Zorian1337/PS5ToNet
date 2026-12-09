/**
 * @file main.cpp
 * @brief Main entry point for Custom Party System Server
 * 
 * This application replaces Sony's SceShellCore server functionality:
 * - Voice chat sessions (replaces Cmd Session Create)
 * - Push notifications (replaces ena.net.playstation.net)
 * - Cloud messaging (replaces psn:sessionManager:sdkLib:ps:sessionMessage:created)
 */

#include <iostream>
#include <string>
#include "databaseschema/schema.hpp"
#include "notification/notification_service.hpp"

namespace custom_party {

// ============================================================================
// Global Objects
// ============================================================================

std::unique_ptr<SessionManager> g_session_manager;
std::unique_ptr<NotificationService> g_notification_service;

/**
 * Initialize the entire system
 */
int32_t SystemInitialize(const std::string& database_path) {
    std::cout << "==========================================" << std::endl;
    std::cout << "  Custom Party System Server" << std::endl;
    std::cout << "  Replacing Sony SceShellCore functionality" << std::endl;
    std::cout << "==========================================" << std::endl;
    
    // Initialize session manager with database
    g_session_manager = std::make_unique<SessionManager>();
    
    int32_t result = g_session_manager->Initialize(database_path);
    if (result != SUCCESS) {
        std::cerr << "[System] Failed to initialize session manager: " 
                  << GetErrorString(result) << std::endl;
        return ERROR_INITIALIZATION_FAILED;
    }
    
    // Initialize notification service
    g_notification_service = std::make_unique<NotificationService>();
    g_notification_service->Initialize("ena.yourdomain.net", 8080);
    
    std::cout << "[System] Initialization complete" << std::endl;
    return SUCCESS;
}

/**
 * Create a new voice chat session (replaces Cmd Session Create)
 */
int32_t CreateVoiceSession(const std::string& group_id, 
                          const ParticipantInfo& participant,
                          bool is_private = false) {
    
    if (!g_session_manager) {
        return ERROR_NOT_INITIALIZED;
    }
    
    int32_t result = g_session_manager->CreateSession(group_id, participant, is_private);
    
    if (result == SUCCESS) {
        std::cout << "[VoiceChat] Session created successfully" << std::endl;
        
        // Send notification about new session
        Notification notif;
        notif.type = "SESSION_CREATE";
        notif.session_id = g_session_manager->GetSession(group_id)->id;
        notif.group_id = group_id;
        notif.online_id = participant.online_id;
        notif.message = std::string("New voice chat session created");
        
        if (g_notification_service) {
            g_notification_service->SendNotification(notif);
        }
    } else {
        std::cerr << "[VoiceChat] Failed to create session: " 
                  << GetErrorString(result) << std::endl;
    }
    
    return result;
}

/**
 * Join an existing voice chat session
 */
int32_t JoinSession(const std::string& session_id, 
                   const ParticipantInfo& participant) {
    
    if (!g_session_manager) {
        return ERROR_NOT_INITIALIZED;
    }
    
    int32_t result = g_session_manager->JoinSession(session_id, participant);
    
    if (result == SUCCESS) {
        std::cout << "[VoiceChat] Joined session: " << session_id << std::endl;
        
        // Send notification about new participant
        Notification notif;
        notif.type = "PARTICIPANT_JOINED";
        notif.session_id = session_id;
        notif.online_id = participant.online_id;
        notif.message = std::string("User joined the voice chat");
        
        if (g_notification_service) {
            g_notification_service->SendNotification(notif);
        }
    } else {
        std::cerr << "[VoiceChat] Failed to join session: " 
                  << GetErrorString(result) << std::endl;
    }
    
    return result;
}

/**
 * Leave a voice chat session
 */
int32_t LeaveSession(const std::string& session_id, 
                    const std::string& online_id) {
    
    if (!g_session_manager) {
        return ERROR_NOT_INITIALIZED;
    }
    
    int32_t result = g_session_manager->LeaveSession(session_id, online_id);
    
    if (result == SUCCESS) {
        std::cout << "[VoiceChat] Left session: " << session_id << std::endl;
        
        // Send notification about participant leaving
        Notification notif;
        notif.type = "PARTICIPANT_LEFT";
        notif.session_id = session_id;
        notif.online_id = online_id;
        notif.message = std::string("User left the voice chat");
        
        if (g_notification_service) {
            g_notification_service->SendNotification(notif);
        }
    } else {
        std::cerr << "[VoiceChat] Failed to leave session: " 
                  << GetErrorString(result) << std::endl;
    }
    
    return result;
}

/**
 * Send a message in a group (replaces cloud messaging)
 */
int32_t SendMessage(const std::string& group_id, 
                   const std::string& thread_id,
                   const std::string& content) {
    
    if (!g_session_manager) {
        return ERROR_NOT_INITIALIZED;
    }
    
    // In production, this would:
    // 1. Insert message into MessageInfo table
    // 2. Update GroupInfo with latest_message
    // 3. Cache in MediaCacheMessageInfo for pagination
    // 4. Broadcast to all participants via WebSocket
    
    std::cout << "[Messaging] Sending message to group: " 
              << group_id << ", thread: " << thread_id << std::endl;
    
    return SUCCESS;
}

/**
 * Get list of participants in a session
 */
std::vector<ParticipantInfo> GetSessionParticipants(const std::string& session_id) {
    
    if (!g_session_manager) {
        return {};
    }
    
    auto participants = g_session_manager->GetParticipants(session_id);
    
    // Convert to ParticipantInfo for API compatibility
    std::vector<ParticipantInfo> result;
    for (const auto& participant : participants) {
        ParticipantInfo info;
        info.online_id = participant.online_id;
        info.account_id = participant.account_id;
        result.push_back(info);
    }
    
    return result;
}

/**
 * Get error string from error code
 */
const char* GetErrorString(int32_t error_code) {
    switch (error_code) {
        case SUCCESS:           return "Success";
        case ERROR_NOT_AUTHORIZED:   return "Not authorized";
        case ERROR_SESSION_NOT_FOUND:  return "Session not found";
        case ERROR_DATABASE_OPEN_FAILED:     return "Database open failed";
        case ERROR_DATABASE_PREPARE_FAILED:   return "SQL prepare failed";
        case ERROR_DATABASE_ERROR:            return "Database error";
        case ERROR_VOICE_STREAM_INIT_FAILED:  return "Voice stream init failed";
        default:                    return "Unknown error";
    }
}

/**
 * Cleanup and shutdown the system
 */
void SystemShutdown() {
    std::cout << "[System] Shutting down..." << std::endl;
    
    // Close database connections (handled by RAII destructors)
    g_session_manager.reset();
    g_notification_service.reset();
}

// ============================================================================
// Demo/Test Code
// ============================================================================

int main(int argc, char* argv[]) {
    // Database path (use in-memory for testing, or file path in production)
    const std::string database_path = "party_system.db";
    
    // Initialize system
    int32_t result = SystemInitialize(database_path);
    if (result != SUCCESS) {
        std::cerr << "[Main] Failed to initialize: " 
                  << GetErrorString(result) << std::endl;
        return -1;
    }
    
    std::cout << "\n--- Demo: Creating Voice Chat Session ---\n" << std::endl;
    
    // Create a new voice chat session (replaces Cmd Session Create)
    ParticipantInfo host_participant;
    host_participant.online_id = "HOST_USER_001";
    host_participant.account_id = "account_host_001";
    
    result = CreateVoiceSession("party_group_001", host_participant, false);
    if (result != SUCCESS) {
        std::cerr << "[Demo] Failed to create session" << std::endl;
        SystemShutdown();
        return -1;
    }
    
    // Get participants in the session
    auto participants = GetSessionParticipants("party_group_001");
    std::cout << "Current participants: " << participants.size() << std::endl;
    
    for (const auto& participant : participants) {
        std::cout << "  - " << participant.online_id 
                  << " (account: " << participant.account_id << ")" << std::endl;
    }
    
    std::cout << "\n--- Demo Complete ---\n" << std::endl;
    
    // Cleanup
    SystemShutdown();
    
    return 0;
}

}  // namespace custom_party
