#pragma once
// caramel/socialite/config.hpp — Default Socialite configuration.
//
// Published to the user's config/ directory via `caramel install socialite`.
// Edit config/socialite.hpp in your project to set real credentials.
#include <caramel/config.hpp>

namespace caramel::socialite {

inline void register_default_config(caramel::Config& cfg) {
    // GitHub OAuth app credentials
    cfg.set("socialite.github.client_id",     "");
    cfg.set("socialite.github.client_secret", "");
    cfg.set("socialite.github.redirect",      "/auth/github/callback");

    // Google OAuth2 credentials
    cfg.set("socialite.google.client_id",     "");
    cfg.set("socialite.google.client_secret", "");
    cfg.set("socialite.google.redirect",      "/auth/google/callback");
}

} // namespace caramel::socialite
