#pragma once
// caramel/socialite/drivers/google.hpp — Google OAuth2 driver.
//
// Auth URL:  https://accounts.google.com/o/oauth2/v2/auth
// Token URL: https://oauth2.googleapis.com/token
// User URL:  https://www.googleapis.com/oauth2/v3/userinfo
#include "../oauth2_provider.hpp"

namespace caramel::socialite {

class GoogleProvider : public OAuth2Provider {
  public:
    using OAuth2Provider::OAuth2Provider;

  protected:
    std::string auth_url() const override {
        return "https://accounts.google.com/o/oauth2/v2/auth";
    }
    std::string token_url() const override {
        return "https://oauth2.googleapis.com/token";
    }
    std::string user_info_url() const override {
        return "https://www.googleapis.com/oauth2/v3/userinfo";
    }
    std::vector<std::string> default_scopes() const override {
        return {"openid", "profile", "email"};
    }

    SocialiteUser map_user(const std::string& json) const override {
        SocialiteUser u;
        u.id      = json_string(json, "sub");
        u.name    = json_string(json, "name");
        u.email   = json_string(json, "email");
        u.avatar  = json_string(json, "picture");
        // Google uses given_name as a nickname equivalent
        u.nickname = json_string(json, "given_name");
        return u;
    }
};

} // namespace caramel::socialite
