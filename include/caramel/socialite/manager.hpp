#pragma once
// caramel/socialite/manager.hpp — Socialite driver manager.
//
// Usage:
//   Manager mgr;
//   mgr.extend("github", [](auto& creds){ return std::make_unique<GitHubProvider>(creds); });
//   auto& provider = mgr.driver("github");
#include "provider.hpp"
#include "drivers/github.hpp"
#include "drivers/google.hpp"

#include <functional>
#include <map>
#include <memory>
#include <stdexcept>
#include <string>

namespace caramel::socialite {

class Manager {
  public:
    using CredsFn = std::function<OAuth2Provider::Credentials()>;
    using Factory = std::function<std::unique_ptr<ProviderInterface>(OAuth2Provider::Credentials)>;

    // Register credentials resolver for a named driver.
    Manager& with(const std::string& driver, OAuth2Provider::Credentials creds) {
        creds_[driver] = [c = std::move(creds)]() { return c; };
        return *this;
    }

    // Register a custom factory (for user-defined drivers).
    Manager& extend(const std::string& driver, Factory factory) {
        factories_[driver] = std::move(factory);
        return *this;
    }

    // Retrieve (and cache) a driver instance by name.
    ProviderInterface& driver(const std::string& name) {
        auto it = drivers_.find(name);
        if (it != drivers_.end()) return *it->second;

        auto creds = resolve_creds(name);
        drivers_[name] = make_driver(name, std::move(creds));
        return *drivers_[name];
    }

    // Forget a cached driver so it's re-created on next call.
    void forget(const std::string& name) { drivers_.erase(name); }

  private:
    std::map<std::string, CredsFn>                      creds_;
    std::map<std::string, Factory>                      factories_;
    std::map<std::string, std::unique_ptr<ProviderInterface>> drivers_;

    OAuth2Provider::Credentials resolve_creds(const std::string& name) {
        auto it = creds_.find(name);
        if (it != creds_.end()) return it->second();
        return {}; // empty creds — custom factory may not need them
    }

    std::unique_ptr<ProviderInterface> make_driver(
            const std::string& name, OAuth2Provider::Credentials creds) {
        // Check user-registered factories first.
        auto fit = factories_.find(name);
        if (fit != factories_.end()) return fit->second(std::move(creds));

        // Built-in drivers.
        if (name == "github") return std::make_unique<GitHubProvider>(std::move(creds));
        if (name == "google") return std::make_unique<GoogleProvider>(std::move(creds));

        throw std::runtime_error("Socialite: unknown driver '" + name + '\'');
    }
};

} // namespace caramel::socialite
