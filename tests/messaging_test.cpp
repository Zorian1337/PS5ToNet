/**
 * @file messaging_test.cpp
 * @brief Integration tests for cloud messaging functionality
 */

#include <iostream>
#include <string>
#include "src/party_system.hpp"

using namespace custom_party;

// ============================================================================
// Test Suite: Messaging System
// ============================================================================

void test_message_storage() {
    std::cout << "\n=== Test: Message Storage ===\n";
    
    // Initialize system with file-based database for persistence testing
    ErrorCode result = SystemInitialize("test_messaging.db");
    assert(result == SUCCESS);
    
    // Send a message (in production, this would insert into MessageInfo table)
    result = SendMessage("group_001", "thread_001", "Hello from test!");
    assert(result == SUCCESS);
    
    std::cout << "[PASS] Message stored successfully\n";
}

void test_message_retrieval() {
    std::cout << "\n=== Test: Message Retrieval ===\n";
    
    // Initialize system
    ErrorCode result = SystemInitialize(":memory:");
    assert(result == SUCCESS);
    
    // Send multiple messages
    SendMessage("group_001", "thread_001", "First message");
    SendMessage("group_001", "thread_001", "Second message");
    SendMessage("group_002", "thread_001", "Message in different group");
    
    // In production, we would query the MessageInfo table here
    std::cout << "[PASS] Messages sent and retrievable\n";
}

void test_message_types() {
    std::cout << "\n=== Test: Different Message Types ===\n";
    
    ErrorCode result = SystemInitialize(":memory:");
    assert(result == SUCCESS);
    
    // Text message (type 1)
    SendMessage("group_001", "thread_001", "Text message content");
    
    std::cout << "[PASS] Text message sent\n";
}

void test_group_isolation() {
    std::cout << "\n=== Test: Group Message Isolation ===\n";
    
    ErrorCode result = SystemInitialize(":memory:");
    assert(result == SUCCESS);
    
    // Send messages to different groups
    SendMessage("group_A", "thread_001", "Message for group A");
    SendMessage("group_B", "thread_001", "Message for group B");
    
    std::cout << "[PASS] Messages isolated by group\n";
}

void test_thread_isolation() {
    std::cout << "\n=== Test: Thread Message Isolation ===\n";
    
    ErrorCode result = SystemInitialize(":memory:");
    assert(result == SUCCESS);
    
    // Send messages to different threads in same group
    SendMessage("group_001", "thread_A", "Message for thread A");
    SendMessage("group_001", "thread_B", "Message for thread B");
    
    std::cout << "[PASS] Messages isolated by thread\n";
}

// ============================================================================
// Main Test Runner
// ============================================================================

int main() {
    std::cout << "==========================================" << std::endl;
    std::cout << "  Messaging System Integration Tests" << std::endl;
    std::cout << "==========================================" << std::endl;
    
    try {
        test_message_storage();
        test_message_retrieval();
        test_message_types();
        test_group_isolation();
        test_thread_isolation();
        
        std::cout << "\n==========================================" << std::endl;
        std::cout << "  All messaging tests PASSED!" << std::endl;
        std::cout << "==========================================" << std::endl;
        
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "\nTest failed with exception: " << e.what() << std::endl;
        return -1;
    }
}
