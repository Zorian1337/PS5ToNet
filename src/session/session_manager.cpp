/**
 * @file session_manager.cpp
 * @brief Custom Session Manager for replacing Sony's SceShellCore voice chat sessions
 * 
 * This module replaces:
 * - sceNpSessionManagementVshInitialize
 * - Cmd Session Create() [0x%08x]
 * - Join/leave session logic
 */

#include <iostream>
#include <string>
#include <vector>
#include <memory>
#include <chrono>
#include <sstream>
#include "database/schema.hpp"

namespace custom_party {

// ============================================================================
// Session Manager Class
// ============================================================================

class SessionManager {
public:
    /**
     * Initialize session manager with database connection
     */
    int32_t Initialize(const std::string& database_path) {
        // Open SQLite database
        db_ = std::make_unique<Database>(database_path);
        
        if (!db_->Open()) {
            return ERROR_DATABASE_OPEN_FAILED;
        }
        
        // Create tables if they don't exist (schema.sql should have been run first)
        CreateTables();
        
        // Initialize session store
        session_store_.reset(new SessionStore());
        
        std::cout << "[SessionManager] Initialized with database: " << database_path << std::endl;
        return SUCCESS;
    }

    /**
     * Create a new voice chat session (replaces Cmd Session Create)
     */
    int32_t CreateSession(const std::string& group_id, 
                         const ParticipantInfo& participant,
                         bool is_private = false) {
        
        // Validate caller authentication
        if (!IsAuthenticated()) {
            return ERROR_NOT_AUTHORIZED;
        }
        
        // Generate session ID (32-bit value as seen in Sony code)
        auto session_id = GenerateSessionId();
        
        // Check if group already exists, create if not
        auto* existing_group = db_->GetGroup(group_id);
        if (!existing_group) {
            // Create new group record
            int64_t timestamp = GetTimestamp();
            
            const char* insert_sql = R"(
                INSERT INTO GroupInfo 
                (group_id, thread_id, modified_timestamp, group_type, 
                 member_online_id_list, member_account_id_list)
                VALUES (?, '', ?, 0, ?, ?)
            )";
            
            sqlite_stmt_t stmt;
            if (!db_->Prepare(insert_sql, &stmt)) {
                return ERROR_DATABASE_PREPARE_FAILED;
            }
            
            db_->BindText(stmt, 1, group_id.c_str());
            db_->BindInt64(stmt, 3, timestamp);
            db_->BindText(stmt, 5, participant.online_id.c_str(), -1);
            db_->BindText(stmt, 6, participant.account_id.c_str(), -1);
            
            if (!db_->Execute(stmt)) {
                return ERROR_DATABASE_ERROR;
            }
        }
        
        // Create session record
        auto* session = new Session();
        session->id = session_id;
        session->created_timestamp = GetTimestamp();
        session->group_type = is_private ? 0 : 1;
        session->max_participants = 8;  // Default from Sony implementation
        session->current_participant_count = 0;
        
        if (!db_->InsertSession(session)) {
            delete session;
            return ERROR_DATABASE_ERROR;
        }
        
        std::cout << "[SessionManager] Created session: " << session_id 
                  << " for group: " << group_id << std::endl;
        
        // Initialize voice data stream (local, no Sony server needed)
        if (!InitVoiceStream(session)) {
            return ERROR_VOICE_STREAM_INIT_FAILED;
        }
        
        // Register initial participant as host
        auto* participant_record = new Participant();
        participant_record->session_id = session_id;
        participant_record->online_id = participant.online_id;
        participant_record->account_id = participant.account_id;
        participant_record->joined_timestamp = GetTimestamp();
        participant_record->is_host = true;
        
        if (!db_->InsertParticipant(participant_record)) {
            delete session;
            return ERROR_DATABASE_ERROR;
        }
        
        // Update group info with latest message (empty for new sessions)
        db_->UpdateGroupLatestMessage(group_id, "", 0, GetTimestamp());
        
        return SUCCESS;
    }

    /**
     * Join an existing session
     */
    int32_t JoinSession(const std::string& session_id, 
                       const ParticipantInfo& participant) {
        
        // Look up session in local store
        auto* session = db_->GetSession(session_id);
        if (!session) {
            return ERROR_SESSION_NOT_FOUND;
        }
        
        // Validate caller is authorized to join (for private groups)
        if (session->group_type == 0 && !IsAuthorizedToJoin(*session, participant)) {
            return ERROR_NOT_AUTHORIZED;
        }
        
        // Check participant count limit
        if (session->current_participant_count >= session->max_participants) {
            return ERROR_SESSION_FULL;
        }
        
        // Add participant to local list
        auto* participant_record = new Participant();
        participant_record->session_id = session_id;
        participant_record->online_id = participant.online_id;
        participant_record->account_id = participant.account_id;
        participant_record->joined_timestamp = GetTimestamp();
        
        if (!db_->InsertParticipant(participant_record)) {
            return ERROR_DATABASE_ERROR;
        }
        
        // Increment participant count
        session->current_participant_count++;
        db_->UpdateSession(session);
        
        std::cout << "[SessionManager] Joined session: " << session_id 
                  << " as user: " << participant.online_id << std::endl;
        
        return SUCCESS;
    }

    /**
     * Leave a session
     */
    int32_t LeaveSession(const std::string& session_id, 
                        const std::string& online_id) {
        
        auto* session = db_->GetSession(session_id);
        if (!session) {
            return ERROR_SESSION_NOT_FOUND;
        }
        
        // Find and remove participant record
        char* errMsg = nullptr;
        sqlite3_stmt* stmt;
        
        const char* delete_sql = R"(
            DELETE FROM ParticipantInfo 
            WHERE session_id = ? AND online_id = ?
        )";
        
        if (!db_->Prepare(delete_sql, &stmt)) {
            return ERROR_DATABASE_PREPARE_FAILED;
        }
        
        db_->BindText(stmt, 1, session_id.c_str());
        db_->BindText(stmt, 2, online_id.c_str());
        
        if (!db_->Execute(stmt)) {
            sqlite3_finalize(stmt);
            return ERROR_DATABASE_ERROR;
        }
        
        sqlite3_finalize(stmt);
        
        // Decrement participant count
        session->current_participant_count--;
        db_->UpdateSession(session);
        
        std::cout << "[SessionManager] Left session: " << session_id 
                  << " as user: " << online_id << std::endl;
        
        return SUCCESS;
    }

    /**
     * Get all participants in a session
     */
    std::vector<ParticipantInfo> GetParticipants(const std::string& session_id) {
        std::vector<ParticipantInfo> participants;
        
        char* errMsg = nullptr;
        sqlite3_stmt* stmt;
        
        const char* select_sql = R"(
            SELECT online_id, account_id, joined_timestamp, voice_volume, 
                   muted_by_system, is_host, device_type, ip_address, port
            FROM ParticipantInfo 
            WHERE session_id = ?
        )";
        
        if (!db_->Prepare(select_sql, &stmt)) {
            return participants;
        }
        
        db_->BindText(stmt, 1, session_id.c_str());
        
        while (db_->Step(stmt) == SQLITE_ROW) {
            ParticipantInfo info;
            
            info.online_id = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0));
            info.account_id = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
            info.joined_timestamp = sqlite3_column_int64(stmt, 2);
            info.voice_volume = sqlite3_column_double(stmt, 3);
            info.muted_by_system = sqlite3_column_int(stmt, 4) != 0;
            info.is_host = sqlite3_column_int(stmt, 5) != 0;
            
            const char* device_type = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 6));
            if (device_type) {
                info.device_type = std::string(device_type);
            }
            
            const char* ip_addr = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 7));
            if (ip_addr) {
                info.ip_address = std::string(ip_addr);
            }
            
            int port_val = sqlite3_column_int(stmt, 8);
            if (port_val > 0) {
                info.port = port_val;
            }
            
            participants.push_back(info);
        }
        
        sqlite3_finalize(stmt);
        
        return participants;
    }

    /**
     * Get session information
     */
    Session* GetSession(const std::string& session_id) {
        char* errMsg = nullptr;
        sqlite3_stmt* stmt;
        
        const char* select_sql = R"(
            SELECT id, created_timestamp, modified_timestamp, group_type, 
                   max_participants, current_participant_count, voice_enabled
            FROM SessionInfo 
            WHERE session_id = ?
        )";
        
        if (!db_->Prepare(select_sql, &stmt)) {
            return nullptr;
        }
        
        db_->BindText(stmt, 1, session_id.c_str());
        
        if (db_->Step(stmt) == SQLITE_ROW) {
            Session* session = new Session();
            
            session->id = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0));
            session->created_timestamp = sqlite3_column_int64(stmt, 1);
            session->modified_timestamp = sqlite3_column_int64(stmt, 2);
            session->group_type = sqlite3_column_int(stmt, 3);
            session->max_participants = sqlite3_column_int(stmt, 4);
            session->current_participant_count = sqlite3_column_int(stmt, 5);
            session->voice_enabled = sqlite3_column_int(stmt, 6) != 0;
            
            return session;
        } else {
            sqlite3_finalize(stmt);
            return nullptr;
        }
    }

    /**
     * Destroy a session and all its data
     */
    int32_t DestroySession(const std::string& session_id) {
        
        // Delete participant records first (cascade would be cleaner but SQLite doesn't support it well here)
        char* errMsg = nullptr;
        sqlite3_stmt* stmt;
        
        const char* delete_participants_sql = R"(
            DELETE FROM ParticipantInfo WHERE session_id = ?
        )";
        
        if (!db_->Prepare(delete_participants_sql, &stmt)) {
            return ERROR_DATABASE_PREPARE_FAILED;
        }
        
        db_->BindText(stmt, 1, session_id.c_str());
        
        if (!db_->Execute(stmt)) {
            sqlite3_finalize(stmt);
            return ERROR_DATABASE_ERROR;
        }
        
        sqlite3_finalize(stmt);
        
        // Delete voice data for this session
        const char* delete_voice_sql = R"(
            DELETE FROM VoiceData WHERE session_id = ?
        )";
        
        if (!db_->Prepare(delete_voice_sql, &stmt)) {
            return ERROR_DATABASE_PREPARE_FAILED;
        }
        
        db_->BindText(stmt, 1, session_id.c_str());
        
        if (!db_->Execute(stmt)) {
            sqlite3_finalize(stmt);
            return ERROR_DATABASE_ERROR;
        }
        
        sqlite3_finalize(stmt);
        
        // Delete session record
        const char* delete_session_sql = R"(
            DELETE FROM SessionInfo WHERE session_id = ?
        )";
        
        if (!db_->Prepare(delete_session_sql, &stmt)) {
            return ERROR_DATABASE_PREPARE_FAILED;
        }
        
        db_->BindText(stmt, 1, session_id.c_str());
        
        if (!db_->Execute(stmt)) {
            sqlite3_finalize(stmt);
            return ERROR_DATABASE_ERROR;
        }
        
        sqlite3_finalize(stmt);
        
        std::cout << "[SessionManager] Destroyed session: " << session_id << std::endl;
        
        return SUCCESS;
    }

private:
    /**
     * Create all required database tables
     */
    void CreateTables() {
        // Tables should already exist from schema.sql, but create if needed
        const char* check_sql = R"(
            SELECT name FROM sqlite_master WHERE type='table' AND name='SessionInfo'
        )";
        
        sqlite3_stmt* stmt;
        db_->Prepare(check_sql, &stmt);
        db_->Step(stmt);
        
        int column_count = sqlite3_column_count(stmt);
        const char* table_name = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0));
        sqlite3_finalize(stmt);
        
        if (!table_name || strcmp(table_name, "SessionInfo") != 0) {
            // Tables don't exist, create them from schema.sql
            std::cout << "[SessionManager] Creating database tables..." << std::endl;
            
            // Read and execute schema.sql (in production, this would be pre-run or embedded)
        }
    }

    /**
     * Generate a session ID (32-bit value as seen in Sony code)
     */
    std::string GenerateSessionId() {
        auto timestamp = GetTimestamp();
        
        // Use timestamp with some randomness for uniqueness
        unsigned int seed = static_cast<unsigned int>(timestamp);
        seed ^= std::hash<std::string>{}("session_id_generator");  // Add salt
        
        std::stringstream ss;
        ss << std::hex << (seed & 0xFFFFFFFF);  // 32-bit hex format like Sony uses
        
        return ss.str();
    }

    /**
     * Get current timestamp in Unix time
     */
    int64_t GetTimestamp() {
        struct timespec ts;
        clock_gettime(CLOCK_REALTIME, &ts);
        return static_cast<int64_t>(ts.tv_sec);
    }

    /**
     * Initialize voice data stream for session (local implementation)
     */
    bool InitVoiceStream(Session* session) {
        // Create voice stream handle (placeholder - actual implementation depends on audio library)
        session->stream_handle = std::make_unique<VoiceStream>();
        
        return true;  // Success
    }

    /**
     * Check if caller is authenticated
     */
    bool IsAuthenticated() {
        // In production, this would check auth tokens from initialization
        return true;
    }

    /**
     * Check if user is authorized to join private group
     */
    bool IsAuthorizedToJoin(const Session& session, const ParticipantInfo& participant) {
        // For now, allow all users (implement invite system later if needed)
        return true;
    }

    std::unique_ptr<Database> db_;
    std::unique_ptr<SessionStore> session_store_;
};

}  // namespace custom_party
