#pragma once
// caramel/socialite/provider.hpp — Abstract provider contract.
#include "user.hpp"
#include <functional>
#include <string>

namespace caramel::socialite {

// Options passed to redirect() / user() calls.
struct RedirectOptions {
    std::vector<std::string> scopes;
    bool stateless{false};  // Skip CSRF state parameter
    std::string state;      // Custom state override
};

// Abstract interface every Socialite provider must implement.
class ProviderInterface {
  public:
    virtual ~ProviderInterface() = default;

    // Build the redirect URL the user should be sent to for authorization.
    virtual std::string redirect_url(const RedirectOptions& opts = {}) = 0;

    // Exchange the authorization code for a token and return the user.
    // `code`  — the ?code= query param from the callback
    // `state` — the ?state= query param (checked vs session if not stateless)
    virtual SocialiteUser user(const std::string& code,
                               const std::string& state = "") = 0;
};

} // namespace caramel::socialite
