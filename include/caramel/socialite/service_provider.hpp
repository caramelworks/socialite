#pragma once
// caramel/socialite/service_provider.hpp — Auto-registered Socialite provider.
//
// Binds the Socialite Manager into the app container and loads config.
#include "manager.hpp"
#include "config.hpp"

#include <caramel/service_provider.hpp>
#include <caramel/container.hpp>

namespace caramel::socialite {

class SocialiteServiceProvider : public caramel::ServiceProvider {
  public:
    void register_services(caramel::Container& container) override {
        container.singleton<Manager>([](caramel::Container& c) {
            auto mgr = std::make_shared<Manager>();

            // Wire credentials from app config if available.
            try {
                auto cfg = c.make<caramel::Config>();

                auto bind_driver = [&](const std::string& name) {
                    std::string prefix = "socialite." + name + '.';
                    OAuth2Provider::Credentials creds{
                        cfg->string(prefix + "client_id"),
                        cfg->string(prefix + "client_secret"),
                        cfg->string(prefix + "redirect"),
                    };
                    mgr->with(name, std::move(creds));
                };

                bind_driver("github");
                bind_driver("google");
            } catch (...) {
                // Config not available — credentials must be set manually.
            }

            return mgr;
        });
    }

    std::vector<std::string> provides() const override {
        return {"caramel::socialite::Manager"};
    }
};

} // namespace caramel::socialite
