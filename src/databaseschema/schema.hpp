/**
 * @file schema.hpp
 * @brief Database schema declarations for custom party system
 */

#ifndef SCHEMA_HPP
#define SCHEMA_HPP

#include <string>
#include <sqlite3.h>

namespace custom_party {

// ============================================================================
// Forward Declarations
// ============================================================================

class Session;
class Participant;

/**
 * @brief Database wrapper class for SQLite operations
 */
class Database {
public:
    explicit Database(const std::string& path) : db_(nullptr), path_(path) {}
    
    ~Database() {
        if (db_) {
            sqlite3_close(db_);
        }
    }

    /**
     * Open database connection
     */
    bool Open() {
        int rc = sqlite3_open(path_.c_str(), &db_);
        return rc == SQLITE_OK;
    }

    /**
     * Prepare SQL statement
     */
    bool Prepare(const char* sql, sqlite3_stmt** stmt) {
        int rc = sqlite3_prepare_v2(db_, sql, -1, stmt, nullptr);
        return rc == SQLITE_PREPARED;
    }

    /**
     * Bind text parameter to prepared statement
     */
    void BindText(sqlite3_stmt* stmt, int index, const char* value, int len = -1) {
        if (len < 0) {
            sqlite3_bind_text(stmt, index, value, -1, SQLITE_TRANSIENT);
        } else {
            sqlite3_bind_text(stmt, index, value, len, SQLITE_STATIC);
        }
    }

    /**
     * Bind integer parameter to prepared statement
     */
    void BindInt(sqlite3_stmt* stmt, int index, int value) {
        sqlite3_bind_int(stmt, index, value);
    }

    /**
     * Bind 64-bit integer parameter to prepared statement
     */
    void BindInt64(sqlite3_stmt* stmt, int index, int64_t value) {
        sqlite3_bind_int64(stmt, index, value);
    }

    /**
     * Execute prepared statement
     */
    bool Execute(sqlite3_stmt* stmt) {
        int rc = sqlite3_step(stmt);
        
        if (rc == SQLITE_DONE || rc == SQLITE_ROW) {
            return true;
        }
        
        // Get error message for debugging
        char* errMsg = nullptr;
        sqlite3_get_errmsg(db_, &errMsg);
        std::cerr << "[Database] Execute failed: " << errMsg << std::endl;
        sqlite3_free(errMsg);
        
        return false;
    }

    /**
     * Step prepared statement (for SELECT queries)
     */
    int Step(sqlite3_stmt* stmt) {
        return sqlite3_step(stmt);
    }

private:
    sqlite3* db_;
    std::string path_;
};

/**
 * @brief Session data structure
 */
struct Session {
    std::string id;                          // 32-bit session ID in hex format
    int64_t created_timestamp;               // Unix timestamp when created
    int64_t modified_timestamp;              // Last modification timestamp
    int group_type;                          // 0=private, 1=open
    int max_participants;                    // Maximum participants allowed
    int current_participant_count;           // Current number of participants
    bool voice_enabled;                      // Voice chat enabled/disabled
    std::unique_ptr<VoiceStream> stream_handle;  // Voice data stream handle
};

/**
 * @brief Participant data structure
 */
struct Participant {
    std::string session_id;                  // Session ID this participant belongs to
    std::string online_id;                   // User's online ID
    std::string account_id;                  // Account ID (optional)
    int64_t joined_timestamp;                // When user joined (Unix timestamp)
    double voice_volume;                     // Voice volume gain (-1.0 to 1.0)
    bool muted_by_system;                    // Muted by system admin
    bool is_host;                            // Is this participant the host?
    std::string device_type;                 // Device type (console/mobile/etc.)
    std::string ip_address;                  // IP address for NAT traversal
    int port;                                // Port for direct connection
};

/**
 * @brief Participant info structure (for API calls)
 */
struct ParticipantInfo {
    std::string online_id;                   // User's online ID
    std::string account_id;                  // Account ID (optional)
};

// ============================================================================
// Session Store Class
// ============================================================================

class SessionStore {
public:
    /**
     * Register a session in the store
     */
    void Register(const Session& session) {
        sessions_[session.id] = session;
    }

    /**
     * Get session from store by ID
     */
    bool Get(const std::string& id, Session* out_session) {
        auto it = sessions_.find(id);
        if (it != sessions_.end()) {
            *out_session = it->second;
            return true;
        }
        return false;
    }

private:
    std::map<std::string, Session> sessions_;
};

}  // namespace custom_party

#endif  // SCHEMA_HPP
