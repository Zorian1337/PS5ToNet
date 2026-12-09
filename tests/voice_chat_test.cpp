/**
 * @file voice_chat_test.cpp
 * @brief Integration tests for voice chat functionality
 */

#include <iostream>
#include <cassert>
#include "src/party_system.hpp"

using namespace custom_party;

// ============================================================================
// Test Suite: Voice Chat Session Management
// ============================================================================

void test_session_creation() {
    std::cout << "\n=== Test: Create Voice Session ===\n";
    
    // Initialize system (in-memory database for testing)
    ErrorCode result = SystemInitialize(":memory:");
    assert(result == SUCCESS);
    
    // Create a new session
    ParticipantInfo host;
    host.online_id = "test_host_user";
    host.account_id = "account_test_host";
    
    result = CreateVoiceSession("test_party_001", host, false);
    assert(result == SUCCESS);
    
    std::cout << "[PASS] Session created successfully\n";
}

void test_session_join() {
    std::cout << "\n=== Test: Join Voice Session ===\n";
    
    // Initialize system
    ErrorCode result = SystemInitialize(":memory:");
    assert(result == SUCCESS);
    
    // Create session first
    ParticipantInfo host;
    host.online_id = "test_host_user";
    CreateVoiceSession("test_party_002", host, false);
    
    // Join as another user
    ParticipantInfo guest1;
    guest1.online_id = "guest_user_1";
    result = JoinSession("test_party_002", guest1);
    assert(result == SUCCESS);
    
    std::cout << "[PASS] Guest joined session\n";
}

void test_session_leave() {
    std::cout << "\n=== Test: Leave Voice Session ===\n";
    
    // Initialize system
    ErrorCode result = SystemInitialize(":memory:");
    assert(result == SUCCESS);
    
    // Create and join session
    ParticipantInfo host;
    host.online_id = "test_host_user";
    CreateVoiceSession("test_party_003", host, false);
    
    ParticipantInfo guest1;
    guest1.online_id = "guest_user_1";
    JoinSession("test_party_003", guest1);
    
    // Leave session
    result = LeaveSession("test_party_003", "guest_user_1");
    assert(result == SUCCESS);
    
    std::cout << "[PASS] Guest left session\n";
}

void test_session_not_found() {
    std::cout << "\n=== Test: Join Non-existent Session ===\n";
    
    // Initialize system
    ErrorCode result = SystemInitialize(":memory:");
    assert(result == SUCCESS);
    
    // Try to join non-existent session
    ParticipantInfo guest;
    guest.online_id = "test_guest_user";
    result = JoinSession("non_existent_session", guest);
    
    assert(result == ERROR_SESSION_NOT_FOUND);
    
    std::cout << "[PASS] Correctly returned ERROR_SESSION_NOT_FOUND\n";
}

void test_private_group() {
    std::cout << "\n=== Test: Private Group ===\n";
    
    // Initialize system
    ErrorCode result = SystemInitialize(":memory:");
    assert(result == SUCCESS);
    
    // Create private group
    ParticipantInfo host;
    host.online_id = "private_host_user";
    CreateVoiceSession("private_party_001", host, true);  // is_private = true
    
    std::cout << "[PASS] Private group created\n";
}

void test_error_codes() {
    std::cout << "\n=== Test: Error Code Strings ===\n";
    
    assert(strcmp(GetErrorString(SUCCESS), "Success") == 0);
    assert(strcmp(GetErrorString(ERROR_NOT_AUTHORIZED), "Not authorized") == 0);
    assert(strcmp(GetErrorString(ERROR_SESSION_NOT_FOUND), "Session not found") == 0);
    
    std::cout << "[PASS] All error codes return correct strings\n";
}

// ============================================================================
// Main Test Runner
// ============================================================================

int main() {
    std::cout << "==========================================" << std::endl;
    std::cout << "  Voice Chat Integration Tests" << std::endl;
    std::cout << "==========================================" << std::endl;
    
    try {
        test_session_creation();
        test_session_join();
        test_session_leave();
        test_session_not_found();
        test_private_group();
        test_error_codes();
        
        std::cout << "\n==========================================" << std::endl;
        std::cout << "  All tests PASSED!" << std::endl;
        std::cout << "==========================================" << std::endl;
        
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "\nTest failed with exception: " << e.what() << std::endl;
        return -1;
    }
}
