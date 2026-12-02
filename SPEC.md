# Caramel Socialite

C++ port of Laravel Socialite — OAuth social authentication.

## Overview
Socialite handles OAuth2 login with third-party providers (GitHub, Google, etc.).
Provides a clean driver-based interface for redirect → callback → user retrieval.

## Dependencies
- `caramel::http_client` (OAuth HTTP calls)
- `caramel::session` (state parameter)
- `caramel::config`, `caramel::routing`

## Components
1. **provider_interface** — Abstract provider contract
2. **oauth2_provider** — Base OAuth2 implementation (redirect, token exchange, user)
3. **github_driver** — GitHub OAuth provider
4. **google_driver** — Google OAuth provider
5. **manager** — Socialite manager (driver resolution)
6. **user_model** — SocialiteUser with token, id, name, email, avatar
7. **config** — Provider credentials config
8. **tests** — Unit tests

## File Structure
```
include/caramel/socialite/
  socialite.hpp
  provider.hpp
  oauth2_provider.hpp
  drivers/github.hpp
  drivers/google.hpp
  manager.hpp
  user.hpp
  service_provider.hpp

tests/socialite.cpp → socialite_unit
```

## Test Plan (~20 assertions)
- Redirect URL generation with state
- Token exchange (mocked HTTP)
- User retrieval from provider response
- Manager resolves correct driver
- Stateless mode
