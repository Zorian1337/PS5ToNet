/**
 * @file np_interceptor.cpp
 * @brief Interceptor layer to replace Sony NP manager calls
 */

#include "netman/np_interceptor.hpp"
#include <iostream>
#include <sstream>
#include <iomanip>

namespace custom_party {

// ============================================================================
// NpInterceptor Implementation
// ============================================================================

NpInterceptor::NpInterceptor() : 
    enabled_(true),
    redirect_host_("http://localhost:8080"),  // Default local server
    auth_manager_(nullptr)
{
}

void NpInterceptor::Initialize(const std::string& host, int port) {
    redirect_host_ = "http://" + host + ":" + std::to_string(port);
    
    std::cout << "[NpInterceptor] Initialized with redirect host: " 
              << redirect_host_ << std::endl;
}

void NpInterceptor::SetEnabled(bool enabled) {
    enabled_ = enabled;
}

bool NpInterceptor::IsEnabled() const {
    return enabled_;
}

int32_t NpInterceptor::InterceptSessionCreate(const std::string& group_id, 
                                              const ParticipantInfo& participant) {
    
    if (!enabled_) {
        return SUCCESS;  // Pass through when disabled
    }
    
    // In production: Intercept the actual Sony NP session create call
    // and redirect to our custom implementation
    
    std::cout << "[NpInterceptor] Intercepted session create for group: " 
              << group_id << ", participant: " << participant.online_id << std::endl;
    
    // Create session using our custom manager (if available)
    if (session_manager_) {
        return session_manager_->CreateSession(group_id, participant);
    }
    
    return SUCCESS;  // Would create actual session in production
}

int32_t NpInterceptor::InterceptSessionJoin(const std::string& session_id, 
                                            const ParticipantInfo& participant) {
    
    if (!enabled_) {
        return SUCCESS;
    }
    
    std::cout << "[NpInterceptor] Intercepted session join: " 
              << session_id << ", participant: " << participant.online_id << std::endl;
    
    // Join using our custom manager
    if (session_manager_) {
        return session_manager_->JoinSession(session_id, participant);
    }
    
    return SUCCESS;
}

int32_t NpInterceptor::InterceptSessionLeave(const std::string& session_id, 
                                             const std::string& online_id) {
    
    if (!enabled_) {
        return SUCCESS;
    }
    
    std::cout << "[NpInterceptor] Intercepted session leave: " 
              << session_id << ", user: " << online_id << std::endl;
    
    // Leave using our custom manager
    if (session_manager_) {
        return session_manager_->LeaveSession(session_id, online_id);
    }
    
    return SUCCESS;
}

int32_t NpInterceptor::InterceptSendMessage(const std::string& group_id, 
                                            const std::string& thread_id,
                                            const std::string& content) {
    
    if (!enabled_) {
        return SUCCESS;
    }
    
    std::cout << "[NpInterceptor] Intercepted message send: " 
              << group_id << "/" << thread_id << ", length: " << content.size() << std::endl;
    
    // Send using our custom messaging system
    if (messaging_system_) {
        return messaging_system_->SendMessage(group_id, thread_id, content);
    }
    
    return SUCCESS;
}

int32_t NpInterceptor::InterceptGetSessionParticipants(const std::string& session_id) {
    
    if (!enabled_) {
        // Pass through to Sony's actual API
        return SUCCESS;  // Would call original NP manager in production
    }
    
    std::cout << "[NpInterceptor] Intercepted participant query: " 
              << session_id << std::endl;
    
    // Get participants from our custom manager
    if (session_manager_) {
        auto participants = session_manager_->GetParticipants(session_id);
        
        // Convert to ParticipantInfo for API compatibility
        std::vector<ParticipantInfo> result;
        for (const auto& participant : participants) {
            ParticipantInfo info;
            info.online_id = participant.online_id;
            info.account_id = participant.account_id;
            result.push_back(info);
        }
        
        return static_cast<int32_t>(result.size());  // Return count as int for compatibility
    }
    
    return 0;
}

int32_t NpInterceptor::InterceptDevicePair(const std::string& device_id, 
                                           const std::string& console_id) {
    
    if (!enabled_) {
        return SUCCESS;  // Pass through to Sony's pairing API
    }
    
    std::cout << "[NpInterceptor] Intercepted device pair: " 
              << device_id << ", console: " << console_id << std::endl;
    
    // In production: Handle local authentication and device registration
    
    return SUCCESS;  // Would handle actual pairing in production
}

int32_t NpInterceptor::InterceptPushNotification(const std::string& session_id, 
                                                 const Notification& notif) {
    
    if (!enabled_) {
        return SUCCESS;  // Pass through to Sony's push notification service
    }
    
    std::cout << "[NpInterceptor] Intercepted push notification: " 
              << notif.type << ", session: " << session_id << std::endl;
    
    // Send using our custom notification service
    if (notification_service_) {
        return notification_service_->SendNotification(notif);
    }
    
    return SUCCESS;
}

void NpInterceptor::SetSessionManager(SessionManager* manager) {
    session_manager_ = manager;
}

void NpInterceptor::SetMessagingSystem(MessagingSystem* system) {
    messaging_system_ = system;
}

void NpInterceptor::SetNotificationService(NotificationService* service) {
    notification_service_ = service;
}

// ============================================================================
// NpManagerReplacement Implementation (full NP manager replacement)
// ============================================================================

NpManagerReplacement::NpManagerReplacement() : 
    interceptor_(nullptr),
    auth_manager_(nullptr)
{
}

void NpManagerReplacement::Initialize(const std::string& host, int port) {
    // Create our custom session manager if not already created
    g_session_manager = std::make_unique<SessionManager>();
    
    // Initialize interceptor with the new manager
    interceptor_ = std::make_unique<NpInterceptor>();
    interceptor_->Initialize(host, port);
    interceptor_->SetSessionManager(g_session_manager.get());
    
    auth_manager_ = std::make_unique<AuthTokenManager>();
    
    std::cout << "[NpManagerReplacement] Initialized NP manager replacement" 
              << " on " << host << ":" << port << std::endl;
}

int32_t NpManagerReplacement::CreateSession(const std::string& group_id, 
                                            const ParticipantInfo& participant) {
    
    if (!interceptor_) {
        return ERROR_NOT_INITIALIZED;
    }
    
    // Intercept and handle session creation
    int32_t result = interceptor_->InterceptSessionCreate(group_id, participant);
    
    if (result == SUCCESS) {
        std::cout << "[NpManagerReplacement] Session created: " 
                  << group_id << std::endl;
        
        // Send notification about new session
        Notification notif;
        notif.type = "SESSION_CREATE";
        notif.session_id = g_session_manager->GetSession(group_id)->id;
        notif.group_id = group_id;
        notif.online_id = participant.online_id;
        notif.message = std::string("New voice chat session created");
        
        if (notification_service_) {
            notification_service_->SendNotification(notif);
        }
    }
    
    return result;
}

int32_t NpManagerReplacement::JoinSession(const std::string& session_id, 
                                          const ParticipantInfo& participant) {
    
    if (!interceptor_) {
        return ERROR_NOT_INITIALIZED;
    }
    
    int32_t result = interceptor_->InterceptSessionJoin(session_id, participant);
    
    if (result == SUCCESS) {
        std::cout << "[NpManagerReplacement] Joined session: " 
                  << session_id << std::endl;
        
        // Send notification about new participant
        Notification notif;
        notif.type = "PARTICIPANT_JOINED";
        notif.session_id = session_id;
        notif.online_id = participant.online_id;
        notif.message = std::string("User joined the voice chat");
        
        if (notification_service_) {
            notification_service_->SendNotification(notif);
        }
    }
    
    return result;
}

int32_t NpManagerReplacement::LeaveSession(const std::string& session_id, 
                                           const std::string& online_id) {
    
    if (!interceptor_) {
        return ERROR_NOT_INITIALIZED;
    }
    
    int32_t result = interceptor_->InterceptSessionLeave(session_id, online_id);
    
    if (result == SUCCESS) {
        std::cout << "[NpManagerReplacement] Left session: " 
                  << session_id << std::endl;
        
        // Send notification about participant leaving
        Notification notif;
        notif.type = "PARTICIPANT_LEFT";
        notif.session_id = session_id;
        notif.online_id = online_id;
        notif.message = std::string("User left the voice chat");
        
        if (notification_service_) {
            notification_service_->SendNotification(notif);
        }
    }
    
    return result;
}

int32_t NpManagerReplacement::SendMessage(const std::string& group_id, 
                                          const std::string& thread_id,
                                          const std::string& content) {
    
    if (!interceptor_) {
        return ERROR_NOT_INITIALIZED;
    }
    
    int32_t result = interceptor_->InterceptSendMessage(group_id, thread_id, content);
    
    if (result == SUCCESS) {
        std::cout << "[NpManagerReplacement] Message sent: " 
                  << group_id << "/" << thread_id << std::endl;
    }
    
    return result;
}

std::vector<ParticipantInfo> NpManagerReplacement::GetSessionParticipants(
    const std::string& session_id) {
    
    if (!interceptor_) {
        return {};
    }
    
    int32_t count = interceptor_->InterceptGetSessionParticipants(session_id);
    
    // In production, this would query the database and convert to ParticipantInfo
    // For now, return empty vector (would be populated in actual implementation)
    std::vector<ParticipantInfo> result;
    
    if (count > 0 && g_session_manager) {
        auto participants = g_session_manager->GetParticipants(session_id);
        
        for (const auto& participant : participants) {
            ParticipantInfo info;
            info.online_id = participant.online_id;
            info.account_id = participant.account_id;
            result.push_back(info);
        }
    }
    
    return result;
}

int32_t NpManagerReplacement::PairDevice(const std::string& device_id, 
                                         const std::string& console_id) {
    
    if (!interceptor_) {
        return ERROR_NOT_INITIALIZED;
    }
    
    int32_t result = interceptor_->InterceptDevicePair(device_id, console_id);
    
    if (result == SUCCESS) {
        std::cout << "[NpManagerReplacement] Device paired: " 
                  << device_id << std::endl;
    }
    
    return result;
}

int32_t NpManagerReplacement::SendPushNotification(const std::string& session_id, 
                                                   const Notification& notif) {
    
    if (!interceptor_) {
        return ERROR_NOT_INITIALIZED;
    }
    
    int32_t result = interceptor_->InterceptPushNotification(session_id, notif);
    
    if (result == SUCCESS) {
        std::cout << "[NpManagerReplacement] Push notification sent: " 
                  << notif.type << std::endl;
    }
    
    return result;
}

void NpManagerReplacement::SetAuthManager(AuthTokenManager* manager) {
    auth_manager_ = manager;
}

// ============================================================================
// Global Function for Legacy API Compatibility
// ============================================================================

int32_t CreateSession(const std::string& group_id, 
                     const ParticipantInfo& participant,
                     bool is_private = false) {
    
    // In production: Call the NpManagerReplacement instance
    if (g_np_manager_replacement) {
        return g_np_manager_replacement->CreateSession(group_id, participant);
    }
    
    // Fallback to direct session manager call
    if (g_session_manager) {
        return g_session_manager->CreateSession(group_id, participant, is_private);
    }
    
    return ERROR_NOT_INITIALIZED;
}

int32_t JoinSession(const std::string& session_id, 
                   const ParticipantInfo& participant) {
    
    if (g_np_manager_replacement) {
        return g_np_manager_replacement->JoinSession(session_id, participant);
    }
    
    if (g_session_manager) {
        return g_session_manager->JoinSession(session_id, participant);
    }
    
    return ERROR_NOT_INITIALIZED;
}

int32_t LeaveSession(const std::string& session_id, 
                    const std::string& online_id) {
    
    if (g_np_manager_replacement) {
        return g_np_manager_replacement->LeaveSession(session_id, online_id);
    }
    
    if (g_session_manager) {
        return g_session_manager->LeaveSession(session_id, online_id);
    }
    
    return ERROR_NOT_INITIALIZED;
}

int32_t SendMessage(const std::string& group_id, 
                   const std::string& thread_id,
                   const std::string& content) {
    
    if (g_np_manager_replacement) {
        return g_np_manager_replacement->SendMessage(group_id, thread_id, content);
    }
    
    // Fallback implementation would go here
    
    return SUCCESS;
}

std::vector<ParticipantInfo> GetSessionParticipants(const std::string& session_id) {
    
    if (g_np_manager_replacement) {
        return g_np_manager_replacement->GetSessionParticipants(session_id);
    }
    
    // Fallback implementation would go here
    
    return {};
}

int32_t PairDevice(const std::string& device_id, 
                  const std::string& console_id) {
    
    if (g_np_manager_replacement) {
        return g_np_manager_replacement->PairDevice(device_id, console_id);
    }
    
    // Fallback implementation would go here
    
    return SUCCESS;
}

int32_t SendPushNotification(const std::string& session_id, 
                            const Notification& notif) {
    
    if (g_np_manager_replacement) {
        return g_np_manager_replacement->SendPushNotification(session_id, notif);
    }
    
    // Fallback implementation would go here
    
    return SUCCESS;
}

// ============================================================================
// Global Variables for Legacy API
// ============================================================================

std::unique_ptr<SessionManager> g_session_manager;
std::unique_ptr<NpManagerReplacement> g_np_manager_replacement;
NotificationService* notification_service_ = nullptr;

}  // namespace custom_party
