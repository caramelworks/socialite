# Caramel Socialite

OAuth2 social authentication for Caramel — a C++ port of [Laravel Socialite](https://laravel.com/docs/socialite).

## Install

```bash
caramel install socialite
```

This registers `SocialiteServiceProvider`, publishes `config/socialite.hpp`, and links the package into your build.

## Quick Start

### 1. Configure credentials (`config/socialite.hpp`)

```cpp
inline void configure_socialite(caramel::Config& cfg) {
    cfg.set("socialite.github.client_id",     "your-github-client-id");
    cfg.set("socialite.github.client_secret", "your-github-secret");
    cfg.set("socialite.github.redirect",      "/auth/github/callback");

    cfg.set("socialite.google.client_id",     "your-google-client-id");
    cfg.set("socialite.google.client_secret", "your-google-secret");
    cfg.set("socialite.google.redirect",      "/auth/google/callback");
}
```

### 2. Redirect to provider

```cpp
#include <caramel/socialite/socialite.hpp>

// In your controller:
router.get("/auth/github", [](Request& req, Response& res) {
    auto& mgr = app.make<caramel::socialite::Manager>();
    auto url = mgr.driver("github").redirect_url();
    res.redirect(url);
});
```

### 3. Handle the callback

```cpp
router.get("/auth/github/callback", [](Request& req, Response& res) {
    auto& mgr = app.make<caramel::socialite::Manager>();

    auto user = mgr.driver("github").user(
        req.query("code"),
        req.query("state")
    );

    // user.id, user.name, user.email, user.avatar, user.token
    res.json({
        {"id",    user.id},
        {"name",  user.name},
        {"email", user.email},
    });
});
```

## Supported Providers

| Driver    | Auth URL                                   |
|-----------|--------------------------------------------|
| `github`  | `https://github.com/login/oauth/authorize` |
| `google`  | `https://accounts.google.com/o/oauth2/v2/auth` |

## Stateless Mode

Skip the CSRF state parameter (useful for APIs / SPAs):

```cpp
caramel::socialite::RedirectOptions opts;
opts.stateless = true;
auto url = mgr.driver("github").redirect_url(opts);
```

## Custom Scopes

```cpp
caramel::socialite::RedirectOptions opts;
opts.scopes = {"read:user", "user:email", "repo"};
auto url = mgr.driver("github").redirect_url(opts);
```

## Custom Drivers

```cpp
auto& mgr = app.make<caramel::socialite::Manager>();
mgr.extend("facebook", [](caramel::socialite::OAuth2Provider::Credentials creds) {
    return std::make_unique<FacebookProvider>(std::move(creds));
});
```

## SocialiteUser Fields

| Field           | Description                              |
|-----------------|------------------------------------------|
| `id`            | Provider-specific user ID                |
| `name`          | Full name                                |
| `email`         | Primary email address                    |
| `nickname`      | Username / handle                        |
| `avatar`        | Profile picture URL                      |
| `token`         | OAuth2 access token                      |
| `refresh_token` | Refresh token (if provided)              |
| `expires_in`    | Token lifetime in seconds (0 = unknown)  |
