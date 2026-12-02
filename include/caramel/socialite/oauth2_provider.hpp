#pragma once
// caramel/socialite/oauth2_provider.hpp — Base OAuth2 provider implementation.
//
// Concrete drivers extend this and implement:
//   - token_url()        : POST endpoint for code-to-token exchange
//   - user_info_url()    : GET endpoint to fetch user profile
//   - default_scopes()   : default OAuth scopes
//   - map_user()         : parse provider JSON → SocialiteUser
#include "provider.hpp"
#include <caramel/http_client.hpp>

#include <algorithm>
#include <map>
#include <random>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace caramel::socialite {

// Simple URL-encode for query parameters (encodes only the value).
inline std::string url_encode(const std::string& s) {
    std::string out;
    out.reserve(s.size() * 3);
    for (unsigned char c : s) {
        if (std::isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~') {
            out += static_cast<char>(c);
        } else {
            char buf[4];
            std::snprintf(buf, sizeof(buf), "%%%02X", c);
            out += buf;
        }
    }
    return out;
}

inline std::string build_query(
        const std::map<std::string, std::string>& params) {
    std::string q;
    for (const auto& [k, v] : params) {
        if (!q.empty()) q += '&';
        q += url_encode(k) + '=' + url_encode(v);
    }
    return q;
}

// Generate a cryptographically-random hex state token (16 bytes → 32 hex chars).
inline std::string generate_state() {
    std::random_device rd;
    std::mt19937_64 gen(rd());
    std::uniform_int_distribution<uint64_t> dist;
    uint64_t a = dist(gen), b = dist(gen);
    char buf[33];
    std::snprintf(buf, sizeof(buf), "%016llx%016llx",
                  static_cast<unsigned long long>(a),
                  static_cast<unsigned long long>(b));
    return std::string(buf);
}

// Very minimal JSON value extractor — avoids adding nlohmann as dep.
// Only handles string fields at the top level of a flat JSON object.
inline std::string json_string(const std::string& json, const std::string& key) {
    // Look for `"key":` then capture string value.
    std::string needle = '"' + key + '"';
    auto pos = json.find(needle);
    if (pos == std::string::npos) return {};
    pos += needle.size();
    // skip whitespace and colon
    while (pos < json.size() && (json[pos] == ' ' || json[pos] == ':')) ++pos;
    if (pos >= json.size()) return {};
    if (json[pos] == '"') {
        ++pos;
        std::string val;
        while (pos < json.size() && json[pos] != '"') {
            if (json[pos] == '\\' && pos + 1 < json.size()) {
                ++pos; // skip escape prefix
                val += json[pos];
            } else {
                val += json[pos];
            }
            ++pos;
        }
        return val;
    }
    // numeric / bool value
    std::string val;
    while (pos < json.size() && json[pos] != ',' && json[pos] != '}' && json[pos] != '\n')
        val += json[pos++];
    // trim trailing whitespace
    while (!val.empty() && std::isspace(static_cast<unsigned char>(val.back())))
        val.pop_back();
    return val;
}

// Extract a numeric field as int from JSON (returns 0 if absent).
inline int json_int(const std::string& json, const std::string& key) {
    auto s = json_string(json, key);
    if (s.empty()) return 0;
    try { return std::stoi(s); } catch (...) { return 0; }
}

// OAuth2Provider — base class. Drivers must implement the pure virtuals.
class OAuth2Provider : public ProviderInterface {
  public:
    struct Credentials {
        std::string client_id;
        std::string client_secret;
        std::string redirect_uri;
    };

    explicit OAuth2Provider(Credentials creds) : creds_(std::move(creds)) {}

    // ---- ProviderInterface ---------------------------------------------------

    std::string redirect_url(const RedirectOptions& opts = {}) override {
        auto scopes = opts.scopes.empty() ? default_scopes() : opts.scopes;
        std::string scope_str;
        for (size_t i = 0; i < scopes.size(); ++i) {
            if (i) scope_str += ' ';
            scope_str += scopes[i];
        }

        state_ = opts.state.empty() ? generate_state() : opts.state;
        stateless_ = opts.stateless;

        std::map<std::string, std::string> params = {
            {"client_id",     creds_.client_id},
            {"redirect_uri",  creds_.redirect_uri},
            {"scope",         scope_str},
            {"response_type", "code"},
        };
        if (!stateless_) params["state"] = state_;

        return auth_url() + '?' + build_query(params);
    }

    SocialiteUser user(const std::string& code,
                       const std::string& state = "") override {
        if (!stateless_ && !state_.empty() && state != state_) {
            throw std::runtime_error("Socialite: state mismatch — possible CSRF attack");
        }
        auto token_resp = exchange_code(code);
        auto access_token = parse_token(token_resp);
        auto user_json = fetch_user_json(access_token.token);
        auto u = map_user(user_json);
        u.token         = access_token.token;
        u.refresh_token = access_token.refresh_token;
        u.expires_in    = access_token.expires_in;
        return u;
    }

    // ---- Accessors ----------------------------------------------------------
    const std::string& last_state() const { return state_; }

  protected:
    // ---- Pure virtuals drivers must implement --------------------------------
    virtual std::string auth_url()      const = 0;
    virtual std::string token_url()     const = 0;
    virtual std::string user_info_url() const = 0;
    virtual std::vector<std::string> default_scopes() const = 0;

    // Parse the provider-specific user JSON into a SocialiteUser.
    virtual SocialiteUser map_user(const std::string& json) const = 0;

    // ---- Helpers drivers may override ---------------------------------------

    // POST to token endpoint, returns raw body.
    virtual std::string exchange_code(const std::string& code) {
        std::map<std::string, std::string> params = {
            {"client_id",     creds_.client_id},
            {"client_secret", creds_.client_secret},
            {"redirect_uri",  creds_.redirect_uri},
            {"code",          code},
            {"grant_type",    "authorization_code"},
        };
        auto res = caramel::Http::with_headers({{"Accept", "application/json"}})
                       .post(token_url(), build_query(params));
        if (res.failed()) {
            throw std::runtime_error("Socialite: token exchange failed (" +
                                     std::to_string(res.status()) + ')');
        }
        return res.body();
    }

    struct TokenData {
        std::string token;
        std::string refresh_token;
        int         expires_in{0};
    };

    virtual TokenData parse_token(const std::string& body) const {
        return {
            json_string(body, "access_token"),
            json_string(body, "refresh_token"),
            json_int(body, "expires_in"),
        };
    }

    // GET user profile using the bearer token.
    virtual std::string fetch_user_json(const std::string& token) {
        auto res = caramel::Http::with_headers({
            {"Authorization", "Bearer " + token},
            {"Accept",        "application/json"},
        }).get(user_info_url());
        if (res.failed()) {
            throw std::runtime_error("Socialite: user fetch failed (" +
                                     std::to_string(res.status()) + ')');
        }
        return res.body();
    }

    Credentials creds_;

  private:
    std::string state_;
    bool        stateless_{false};
};

} // namespace caramel::socialite
