-- Custom Party System Database Schema
-- Replaces Sony server-side storage for SceShellCore functionality
-- Date: 2026-12-09

-- ============================================================================
-- GROUP INFO TABLE (Party Groups)
-- ============================================================================
CREATE TABLE IF NOT EXISTS GroupInfo (
    group_id TEXT PRIMARY KEY NOT NULL,
    thread_id TEXT NOT NULL DEFAULT '',
    modified_timestamp INTEGER NOT NULL,
    group_type INTEGER,                          -- 0=private, 1=open?
    member_online_id_list TEXT NOT NULL,         -- Comma-separated list of online IDs
    member_account_id_list TEXT NOT NULL,        -- Account IDs
    flags INTEGER DEFAULT 0,
    group_name_status INTEGER,                   -- Name visibility state (0=hidden, 1=visible)
    group_name TEXT,                             -- Group name
    group_name_modifier_account_id TEXT,         -- Who last modified name
    group_name_modified_timestamp INTEGER,
    group_icon_status INTEGER,
    group_icon_resource_path TEXT,               -- Icon asset path
    group_icon_modifier_account_id TEXT,
    group_icon_modified_timestamp INTEGER,
    joined_timestamp INTEGER DEFAULT 0,          -- When user joined (Unix timestamp)
    message_modified_timestamp INTEGER DEFAULT 0,
    latest_message_uid TEXT DEFAULT '',
    latest_message_type INTEGER DEFAULT 1,       -- Text=1, Voice=?, Shared=?
    latest_created_timestamp INTEGER DEFAULT 0,
    latest_sender_online_id TEXT DEFAULT '',
    latest_sender_account_id TEXT DEFAULT '',
    latest_message TEXT                          -- Latest message content
);

-- Index for efficient queries by timestamp (latest messages)
CREATE INDEX IF NOT EXISTS idx_group_modified ON GroupInfo(modified_timestamp DESC);
CREATE INDEX IF NOT EXISTS idx_group_latest_msg ON GroupInfo(latest_created_timestamp DESC);

-- ============================================================================
-- MESSAGE INFO TABLE (Messages)
-- ============================================================================
CREATE TABLE IF NOT EXISTS MessageInfo (
    group_id TEXT NOT NULL,
    thread_id TEXT NOT NULL DEFAULT '',
    message_uid TEXT UNIQUE NOT NULL,            -- Unique message ID format: msg@[timestamp]
    online_id TEXT NOT NULL,                     -- Sender's online ID
    account_id TEXT DEFAULT '',
    message_type INTEGER DEFAULT 1,              -- Text=1, Voice=?, Shared URL=?
    created_timestamp INTEGER NOT NULL,          -- Unix timestamp
    states INTEGER DEFAULT 0,                    -- Delivery state flags (bitmask)
    message TEXT,                                -- Message content (text)
    extracted_urls TEXT,                         -- Embedded URLs from message
    message_detail TEXT,                         -- Additional metadata
    PRIMARY KEY(group_id, thread_id, message_uid)
);

-- Indexes for efficient message queries
CREATE INDEX IF NOT EXISTS idx_message_group ON MessageInfo(group_id);
CREATE INDEX IF NOT EXISTS idx_message_created ON MessageInfo(created_timestamp DESC);
CREATE INDEX IF NOT EXISTS idx_message_states ON MessageInfo(states);

-- ============================================================================
-- MEDIA CACHE TABLE (Pagination Support)
-- ============================================================================
CREATE TABLE IF NOT EXISTS MediaCacheBlockInfo (
    group_id TEXT NOT NULL,
    thread_id TEXT NOT NULL DEFAULT '',
    message_type_filter TEXT NOT NULL,           -- Text/Voice/Image/etc.
    block_id INTEGER NOT NULL,                   -- Cache block ID for pagination
    oldest_flag INTEGER,                         -- Oldest in cache?
    latest_flag INTEGER,                         -- Newest in cache?
    previous_message_uid TEXT DEFAULT '',        -- Previous UID for pagination
    next_message_uid TEXT DEFAULT '',            -- Next UID for pagination
    oldest_postdate INTEGER NOT NULL,            -- Cache expiry timestamp (oldest)
    latest_postdate INTEGER NOT NULL,            -- Cache expiry timestamp (newest)
    PRIMARY KEY(group_id, thread_id, message_type_filter, block_id)
);

-- Indexes for cache management
CREATE INDEX IF NOT EXISTS idx_cache_timestamp ON MediaCacheBlockInfo(latest_postdate DESC);
CREATE INDEX IF NOT EXISTS idx_cache_group ON MediaCacheBlockInfo(group_id);

-- ============================================================================
-- ATTACHMENT TABLE (File Attachments)
-- ============================================================================
CREATE TABLE IF NOT EXISTS Attachment (
    group_id TEXT NOT NULL,
    thread_id TEXT NOT NULL,
    message_uid TEXT NOT NULL,
    status INTEGER DEFAULT 0,                    -- Downloaded=1, Processing=2, Failed=3
    size INTEGER DEFAULT 0,                      -- File size in bytes
    last_access INTEGER DEFAULT 0,               -- Last access timestamp
    data BLOB,                                   -- Actual file content (encrypted?)
    PRIMARY KEY(group_id, thread_id, message_uid)
);

-- Index for attachment queries
CREATE INDEX IF NOT EXISTS idx_attachment_group ON Attachment(group_id, thread_id);

-- ============================================================================
-- THUMBNAIL TABLE (Message Attachments Thumbnails)
-- ============================================================================
CREATE TABLE IF NOT EXISTS Thumbnail (
    group_id TEXT NOT NULL,
    thread_id TEXT NOT NULL,
    message_uid TEXT NOT NULL,
    ext TEXT NOT NULL,                           -- File extension (.png, .jpg)
    status INTEGER DEFAULT 0,                    -- Processing state
    size INTEGER DEFAULT 0,                      -- Thumbnail size
    last_access INTEGER DEFAULT 0,
    data BLOB,                                   -- Thumbnail image data
    PRIMARY KEY(group_id, thread_id, message_uid, ext)
);

-- Index for thumbnail queries
CREATE INDEX IF NOT EXISTS idx_thumbnail_group ON Thumbnail(group_id, thread_id);

-- ============================================================================
-- NOTIFICATION QUEUE TABLE (Push Notifications)
-- ============================================================================
CREATE TABLE IF NOT EXISTS NotificationQueue (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    session_id TEXT NOT NULL,
    group_id TEXT NOT NULL,
    type TEXT NOT NULL,                          -- notification_type from Sony protocol
    payload TEXT NOT NULL,                       -- JSON payload with message data
    status TEXT DEFAULT 'pending',               -- pending/sent/failed
    created_timestamp INTEGER NOT NULL,          -- When queued (Unix timestamp)
    sent_timestamp INTEGER                        -- When actually sent (if successful)
);

-- Index for notification queries
CREATE INDEX IF NOT EXISTS idx_notification_session ON NotificationQueue(session_id);
CREATE INDEX IF NOT EXISTS idx_notification_status ON NotificationQueue(status);

-- ============================================================================
-- SESSION TABLE (Voice Chat Sessions)
-- ============================================================================
CREATE TABLE IF NOT EXISTS SessionInfo (
    session_id TEXT PRIMARY KEY NOT NULL,        -- 32-bit session ID in hex format
    created_timestamp INTEGER NOT NULL,          -- When session was created
    modified_timestamp INTEGER DEFAULT 0,        -- Last modification timestamp
    group_type INTEGER DEFAULT 1,                -- 0=private, 1=open
    max_participants INTEGER DEFAULT 8,          -- Maximum participants allowed
    current_participant_count INTEGER DEFAULT 0, -- Current number of participants
    voice_enabled INTEGER DEFAULT 1,              -- Voice chat enabled/disabled
    muted_by TEXT,                               -- Comma-separated list of muted user IDs
    recording_enabled INTEGER DEFAULT 0,         -- Recording active/inactive
    PRIMARY KEY(session_id)
);

-- ============================================================================
-- PARTICIPANT TABLE (Session Participants)
-- ============================================================================
CREATE TABLE IF NOT EXISTS ParticipantInfo (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    session_id TEXT NOT NULL,
    online_id TEXT NOT NULL,                     -- User's online ID
    account_id TEXT DEFAULT '',                  -- Account ID
    joined_timestamp INTEGER NOT NULL,           -- When user joined
    left_timestamp INTEGER,                      -- When user left (NULL if still active)
    voice_volume REAL DEFAULT 1.0,               -- Voice volume gain (-1.0 to 1.0)
    muted_by_system INTEGER DEFAULT 0,            -- Muted by system admin
    is_host INTEGER DEFAULT 0,                    -- Is this participant the host?
    device_type TEXT DEFAULT 'unknown',          -- Device type (console/mobile/etc.)
    ip_address TEXT,                             -- IP address for NAT traversal
    port INTEGER,                                -- Port for direct connection
    PRIMARY KEY(session_id, online_id)
);

-- Indexes for participant queries
CREATE INDEX IF NOT EXISTS idx_participant_session ON ParticipantInfo(session_id);
CREATE INDEX IF NOT EXISTS idx_participant_online_id ON ParticipantInfo(online_id);

-- ============================================================================
-- VOICE DATA TABLE (Voice Chat Data Storage)
-- ============================================================================
CREATE TABLE IF NOT EXISTS VoiceData (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    session_id TEXT NOT NULL,
    sender_online_id TEXT NOT NULL,
    timestamp INTEGER NOT NULL,                  -- When voice packet was received
    sequence_number INTEGER DEFAULT 0,           -- Sequence number for ordering
    data BLOB,                                   -- Encrypted voice data
    is_key_frame INTEGER DEFAULT 1,              -- Is this a key frame?
    PRIMARY KEY(session_id, id)
);

-- Index for voice data queries
CREATE INDEX IF NOT EXISTS idx_voice_session ON VoiceData(session_id);
CREATE INDEX IF NOT EXISTS idx_voice_timestamp ON VoiceData(timestamp DESC);

-- ============================================================================
-- CONFIGURATION TABLE (System Settings)
-- ============================================================================
CREATE TABLE IF NOT EXISTS Config (
    key TEXT PRIMARY KEY NOT NULL,
    value TEXT NOT NULL,
    description TEXT,
    updated_timestamp INTEGER DEFAULT 0
);

-- Insert default configuration values
INSERT OR REPLACE INTO Config (key, value, description, updated_timestamp) VALUES
('max_session_duration', '3600', 'Maximum session duration in seconds', GetTimestamp()),
('message_retention_days', '7', 'Days to retain messages before cleanup', GetTimestamp()),
('voice_sample_rate', '48000', 'Voice sample rate in Hz', GetTimestamp()),
('voice_channels', '2', 'Number of audio channels (mono/stereo)', GetTimestamp()),
('encryption_enabled', '1', 'Enable voice data encryption', GetTimestamp());

-- ============================================================================
-- VACUUM DATABASE (Optimize after initial setup)
-- ============================================================================
-- Note: Run this once after all tables are created to optimize storage
-- VACUUM;
