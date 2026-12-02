#pragma once
// caramel/socialite/user.hpp — OAuth user returned by Socialite providers.
#include <string>

namespace caramel::socialite {

// A user retrieved from an OAuth provider after successful authentication.
struct SocialiteUser {
    std::string id;         // Provider-specific user ID
    std::string name;
    std::string email;
    std::string avatar;     // Profile picture URL
    std::string nickname;   // Username / handle (GitHub login, Google sub, etc.)
    std::string token;      // OAuth2 access token
    std::string refresh_token;
    int         expires_in{0}; // Seconds until token expiry (0 = not provided)

    // Convenience: check if avatar URL is set
    bool has_avatar() const { return !avatar.empty(); }
    bool has_email()  const { return !email.empty(); }
};

} // namespace caramel::socialite
