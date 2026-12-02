#pragma once
// caramel/socialite/drivers/github.hpp — GitHub OAuth2 driver.
//
// Scopes: "user:email" is needed to retrieve the primary email.
// Token URL: POST https://github.com/login/oauth/access_token
// Auth URL:  https://github.com/login/oauth/authorize
// User URL:  https://api.github.com/user
#include "../oauth2_provider.hpp"

namespace caramel::socialite {

class GitHubProvider : public OAuth2Provider {
  public:
    using OAuth2Provider::OAuth2Provider;

  protected:
    std::string auth_url() const override {
        return "https://github.com/login/oauth/authorize";
    }
    std::string token_url() const override {
        return "https://github.com/login/oauth/access_token";
    }
    std::string user_info_url() const override {
        return "https://api.github.com/user";
    }
    std::vector<std::string> default_scopes() const override {
        return {"user:email"};
    }

    SocialiteUser map_user(const std::string& json) const override {
        SocialiteUser u;
        u.id       = json_string(json, "id");
        u.name     = json_string(json, "name");
        u.email    = json_string(json, "email");
        u.nickname = json_string(json, "login");
        u.avatar   = json_string(json, "avatar_url");
        return u;
    }
};

} // namespace caramel::socialite
