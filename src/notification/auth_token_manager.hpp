/**
 * @file auth_token_manager.hpp
 * @brief Authentication token generation and validation system header
 */

#ifndef NOTIFICATION_AUTH_TOKEN_MANAGER_HPP
#define NOTIFICATION_AUTH_TOKEN_MANAGER_HPP

#include <string>
#include <vector>
#include <map>
#include <chrono>

namespace custom_party {

// ============================================================================
// Error Codes for Authentication
// ============================================================================

enum AuthErrorCode : int32_t {
    SUCCESS = 0,
    ERROR_TOKEN_INVALID = -1,      // Token format is invalid or signature doesn't match
    ERROR_TOKEN_EXPIRED = -2,      // Token has passed its expiry time
    ERROR_TOKEN_REVOKED = -3,      // Token was explicitly revoked
    ERROR_AUTHENTICATION_FAILED = -4  // Authentication failed (e.g., wrong credentials)
};

// ============================================================================
// TokenType Enumeration
// ============================================================================

enum class TokenType {
    ACCESS_TOKEN,   // Short-lived token for API access
    REFRESH_TOKEN,  // Long-lived token for obtaining new access tokens
    SESSION_TOKEN   // Token representing a voice chat session
};

// ============================================================================
// AuthTokenManager Class
// ============================================================================

/**
 * @brief Manages generation and validation of authentication tokens
 */
class AuthTokenManager {
public:
    /**
     * @brief Construct an AuthTokenManager instance
     */
    AuthTokenManager();
    
    /**
     * @brief Generate a new access token for a user
     * 
     * @param user_id The user's identifier (online ID or account ID)
     * @param scope Token scope/permissions (e.g., "voice:read", "message:write")
     * @return Generated access token string
     */
    std::string GenerateAccessToken(const std::string& user_id, 
                                   const std::string& scope);
    
    /**
     * @brief Generate a refresh token for obtaining new access tokens
     * 
     * @param user_id The user's identifier
     * @param client_id Client application identifier
     * @return Generated refresh token string
     */
    std::string GenerateRefreshToken(const std::string& user_id, 
                                   const std::string& client_id);
    
    /**
     * @brief Validate an access token and extract claims
     * 
     * @param token Token to validate
     * @param expected_user_id Expected user ID (for authorization check)
     * @return true if token is valid, false otherwise
     */
    bool ValidateAccessToken(const std::string& token, 
                           const std::string& expected_user_id);
    
    /**
     * @brief Validate a refresh token format
     * 
     * @param token Token to validate
     * @return true if token format is valid
     */
    bool ValidateRefreshToken(const std::string& token);
    
    /**
     * @brief Generate a new secret key for HMAC signing (for production use)
     * 
     * @return New secret key string
     */
    static std::string GenerateSecretKey();
    
    /**
     * @brief Set the default token expiry time in seconds
     * 
     * @param seconds Expiry duration in seconds
     */
    void SetTokenExpirySeconds(int seconds);
    
    /**
     * @brief Get current token expiry setting
     * 
     * @return Token expiry in seconds
     */
    int GetTokenExpirySeconds() const;

private:
    std::string secret_key_;  // For HMAC signing (not exposed)
    int token_expiry_seconds_;
    
    /**
     * @brief Generate a random secret key for this instance
     * 
     * @return Random secret key string
     */
    std::string GenerateRandomSecretKey();
};

// ============================================================================
// TokenValidator Class
// ============================================================================

/**
 * @brief Additional token validation utilities
 */
class TokenValidator {
public:
    /**
     * @brief Set the secret key for signature verification
     * 
     * @param Key HMAC signing key
     */
    void SetSecretKey(const std::string& key);
    
    /**
     * @brief Verify a token's cryptographic signature
     * 
     * @param token Token to verify
     * @param signature Expected signature (HMAC)
     * @return true if signature is valid
     */
    bool VerifyTokenSignature(const std::string& token, 
                            const std::string& signature);
    
    /**
     * @brief Extract claims from a validated token
     * 
     * @param token Validated token string
     * @return Vector of claim strings (e.g., "user_id:xxx", "scope:yyy")
     */
    static std::vector<std::string> ExtractClaims(const std::string& token);

private:
    std::string secret_key_;  // For signature verification
};

// ============================================================================
// TokenRegistry Class
// ============================================================================

/**
 * @brief Registry for tracking issued tokens and their state
 */
class TokenRegistry {
public:
    /**
     * @brief Register a newly issued token
     * 
     * @param token The token string
     * @param user_id User ID associated with the token
     * @param type Type of token (access, refresh, session)
     */
    void RegisterToken(const std::string& token, 
                      const std::string& user_id,
                      TokenType type);
    
    /**
     * @brief Check if a token is currently valid (not expired/revoked)
     * 
     * @param token Token to check
     * @return true if token is still valid
     */
    bool IsTokenValid(const std::string& token) const;
    
    /**
     * @brief Revoke a token immediately
     * 
     * @param token Token to revoke
     */
    void RevokeToken(const std::string& token);
    
    /**
     * @brief Get all registered tokens (for debugging/monitoring)
     * 
     * @return Map of token strings to their metadata
     */
    std::map<std::string, TokenInfo> GetAllTokens() const;

private:
    struct TokenInfo {
        std::string token;
        std::string user_id;
        TokenType type;
        std::chrono::system_clock::time_point created_at;
        std::chrono::system_clock::time_point expires_at;
    };
    
    std::map<std::string, TokenInfo> tokens_;  // token -> metadata
};

// ============================================================================
// AuthError Class (for error handling)
// ============================================================================

class AuthError {
public:
    /**
     * @brief Get human-readable message for an error code
     * 
     * @param code Error code to convert to string
     * @return Human-readable error message
     */
    static const char* GetMessage(int32_t code);
};

// ============================================================================
// AuthResponse Class (for API responses)
// ============================================================================

class AuthResponse {
public:
    /**
     * @brief Construct an empty response
     */
    AuthResponse();
    
    /**
     * @brief Set whether the operation was successful
     * 
     * @param value true for success, false for error
     */
    void SetSuccess(bool value);
    
    /**
     * @brief Set the error code (if unsuccessful)
     * 
     * @param code Error code to set
     */
    void SetErrorCode(int32_t code);
    
    /**
     * @brief Get human-readable error message (if failed)
     * 
     * @return Error message string, empty if successful
     */
    std::string GetErrorMessage() const;
    
    /**
     * @brief Check if response indicates success
     * 
     * @return true for success
     */
    bool IsSuccess() const { return success_; }
    
    /**
     * @brief Get the error code (if failed)
     * 
     * @return Error code, 0 for success
     */
    int32_t GetErrorCode() const { return error_code_; }

private:
    bool success_;
    int32_t error_code_;
    
    /**
     * @brief Get string representation of an error code
     * 
     * @param code Error code to convert
     * @return String description of the error
     */
    static const char* GetErrorString(int32_t code);
};

}  // namespace custom_party

#endif  // NOTIFICATION_AUTH_TOKEN_MANAGER_HPP
