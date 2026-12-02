// tests/socialite.cpp — Socialite unit tests (~20+ assertions)
//
// Tests covered:
//  1. Redirect URL generation includes client_id, redirect_uri, scope, state
//  2. Stateless mode omits the state parameter
//  3. Custom state override is used in the URL
//  4. State mismatch raises an exception
//  5. Token exchange (mocked HTTP) returns access_token
//  6. User retrieval parses provider JSON into SocialiteUser
//  7. Manager resolves github driver
//  8. Manager resolves google driver
//  9. Manager throws for unknown driver
// 10. Custom driver factory registration
// 11. GitHub map_user parses id, name, email, login, avatar_url
// 12. Google map_user parses sub, name, email, picture, given_name
// 13. SocialiteUser accessors (has_avatar, has_email)
// 14. url_encode handles special characters
// 15. json_string extracts nested values correctly
// 16. OAuth2Provider token + user via faked HTTP (end-to-end)
#include <caramel/socialite/socialite.hpp>
#include <caramel/http_client.hpp>

#include <cassert>
#include <iostream>
#include <stdexcept>
#include <string>

using namespace caramel::socialite;

// ---- helpers ----------------------------------------------------------------

static void assert_contains(const std::string& haystack, const std::string& needle,
                             const char* msg = "") {
    if (haystack.find(needle) == std::string::npos) {
        std::cerr << "FAIL: expected '" << needle << "' in:\n  " << haystack
                  << "\n  " << msg << '\n';
        std::abort();
    }
}

static void assert_not_contains(const std::string& haystack, const std::string& needle,
                                const char* msg = "") {
    if (haystack.find(needle) != std::string::npos) {
        std::cerr << "FAIL: did NOT expect '" << needle << "' in:\n  " << haystack
                  << "\n  " << msg << '\n';
        std::abort();
    }
}

// ---- test helpers -----------------------------------------------------------

// Shared credentials for all tests.
static OAuth2Provider::Credentials make_creds(const std::string& driver = "github") {
    return {"test_client_id", "test_client_secret",
            "https://example.com/auth/" + driver + "/callback"};
}

// ---- 1. redirect_url generation ---------------------------------------------

static void test_redirect_url_contains_required_params() {
    GitHubProvider p(make_creds("github"));
    auto url = p.redirect_url();

    assert_contains(url, "client_id=test_client_id",         "client_id");
    assert_contains(url, "redirect_uri=",                    "redirect_uri present");
    assert_contains(url, "response_type=code",               "response_type");
    assert_contains(url, "scope=",                           "scope");
    assert_contains(url, "state=",                           "state present by default");

    std::cout << "PASS: redirect_url contains required params\n";
}

// ---- 2. stateless mode ------------------------------------------------------

static void test_stateless_omits_state() {
    GitHubProvider p(make_creds());
    RedirectOptions opts;
    opts.stateless = true;
    auto url = p.redirect_url(opts);

    assert_not_contains(url, "state=", "stateless must omit state");
    std::cout << "PASS: stateless omits state\n";
}

// ---- 3. custom state override -----------------------------------------------

static void test_custom_state_in_url() {
    GitHubProvider p(make_creds());
    RedirectOptions opts;
    opts.state = "my_custom_state_xyz";
    auto url = p.redirect_url(opts);

    assert_contains(url, "state=my_custom_state_xyz", "custom state");
    assert("my_custom_state_xyz" == p.last_state());
    std::cout << "PASS: custom state used in URL\n";
}

// ---- 4. state mismatch raises -------------------------------------------------

static void test_state_mismatch_throws() {
    // Fake HTTP so user() doesn't actually hit the network.
    caramel::Http::fake([](const caramel::HttpRequestRecord&) {
        return caramel::HttpResponse{200,
            R"({"access_token":"tok","token_type":"bearer"})"};
    });

    GitHubProvider p(make_creds());
    RedirectOptions opts;
    opts.state = "correct_state";
    p.redirect_url(opts); // sets internal state

    bool threw = false;
    try {
        p.user("any_code", "wrong_state");
    } catch (const std::runtime_error& e) {
        threw = true;
        std::string msg = e.what();
        assert_contains(msg, "state mismatch", "exception message");
    }
    assert(threw && "state mismatch must throw");

    caramel::Http::reset_fake();
    std::cout << "PASS: state mismatch throws\n";
}

// ---- 5. token exchange via faked HTTP ----------------------------------------

static void test_token_exchange_mocked() {
    caramel::Http::fake_sequence({
        caramel::HttpResponse{200,
            R"({"access_token":"my_token_abc","expires_in":3600,"token_type":"bearer"})"},
        caramel::HttpResponse{200,
            R"({"id":"42","login":"octocat","name":"The Octocat","email":"octocat@github.com","avatar_url":"https://avatars.example.com/42"})"},
    });

    GitHubProvider p(make_creds());
    // stateless so we skip state check
    RedirectOptions opts;
    opts.stateless = true;
    p.redirect_url(opts);

    auto u = p.user("auth_code");
    assert(u.token == "my_token_abc");
    assert(u.expires_in == 3600);

    caramel::Http::reset_fake();
    std::cout << "PASS: token exchange mocked\n";
}

// ---- 6. User retrieval from provider response --------------------------------

static void test_github_user_retrieval() {
    // Reset call counter by using a sequence.
    caramel::Http::fake_sequence({
        caramel::HttpResponse{200,
            R"({"access_token":"gh_token","refresh_token":"","expires_in":0,"token_type":"bearer"})"},
        caramel::HttpResponse{200,
            R"({"id":"99","login":"johndoe","name":"John Doe","email":"john@example.com","avatar_url":"https://avatars.example.com/99"})"},
    });

    GitHubProvider p(make_creds());
    RedirectOptions opts;
    opts.stateless = true;
    p.redirect_url(opts);

    auto u = p.user("code123");
    assert(u.id       == "99");
    assert(u.nickname == "johndoe");
    assert(u.name     == "John Doe");
    assert(u.email    == "john@example.com");
    assert(u.avatar   == "https://avatars.example.com/99");
    assert(u.token    == "gh_token");

    caramel::Http::reset_fake();
    std::cout << "PASS: GitHub user retrieval\n";
}

// ---- 7. Manager resolves github driver ---------------------------------------

static void test_manager_resolves_github() {
    Manager mgr;
    mgr.with("github", make_creds("github"));
    auto& p = mgr.driver("github");
    // Cast should succeed — it IS a GitHubProvider.
    auto* gh = dynamic_cast<GitHubProvider*>(&p);
    assert(gh != nullptr && "driver('github') must return GitHubProvider");
    std::cout << "PASS: Manager resolves github driver\n";
}

// ---- 8. Manager resolves google driver ---------------------------------------

static void test_manager_resolves_google() {
    Manager mgr;
    mgr.with("google", make_creds("google"));
    auto& p = mgr.driver("google");
    auto* gp = dynamic_cast<GoogleProvider*>(&p);
    assert(gp != nullptr && "driver('google') must return GoogleProvider");
    std::cout << "PASS: Manager resolves google driver\n";
}

// ---- 9. Manager throws for unknown driver ------------------------------------

static void test_manager_unknown_driver_throws() {
    Manager mgr;
    bool threw = false;
    try {
        mgr.driver("facebook");
    } catch (const std::runtime_error& e) {
        threw = true;
        assert_contains(std::string(e.what()), "unknown driver");
    }
    assert(threw);
    std::cout << "PASS: Manager throws for unknown driver\n";
}

// ---- 10. Custom factory registration ----------------------------------------

static void test_custom_driver_factory() {
    Manager mgr;
    // Register a custom driver that reuses the GitHub provider.
    mgr.extend("custom", [](OAuth2Provider::Credentials creds) {
        return std::make_unique<GitHubProvider>(std::move(creds));
    });
    auto& p = mgr.driver("custom");
    auto* gh = dynamic_cast<GitHubProvider*>(&p);
    assert(gh != nullptr && "custom factory must return registered type");
    std::cout << "PASS: Custom driver factory registration\n";
}

// ---- 11. GitHub map_user parsing ---------------------------------------------

static void test_github_map_user() {
    GitHubProvider p(make_creds());
    // Access protected map_user via a subclass shim.
    struct Shim : GitHubProvider {
        using GitHubProvider::GitHubProvider;
        SocialiteUser call_map(const std::string& json) { return map_user(json); }
    };
    Shim s(make_creds());
    auto u = s.call_map(
        R"({"id":"7","login":"alice","name":"Alice","email":"alice@ex.com","avatar_url":"https://av/7"})");
    assert(u.id       == "7");
    assert(u.nickname == "alice");
    assert(u.name     == "Alice");
    assert(u.email    == "alice@ex.com");
    assert(u.avatar   == "https://av/7");
    std::cout << "PASS: GitHub map_user parsing\n";
}

// ---- 12. Google map_user parsing ---------------------------------------------

static void test_google_map_user() {
    struct Shim : GoogleProvider {
        using GoogleProvider::GoogleProvider;
        SocialiteUser call_map(const std::string& json) { return map_user(json); }
    };
    Shim s(make_creds());
    auto u = s.call_map(
        R"({"sub":"1234","name":"Bob","email":"bob@gmail.com","picture":"https://photo/b","given_name":"Bob"})");
    assert(u.id       == "1234");
    assert(u.name     == "Bob");
    assert(u.email    == "bob@gmail.com");
    assert(u.avatar   == "https://photo/b");
    assert(u.nickname == "Bob");
    std::cout << "PASS: Google map_user parsing\n";
}

// ---- 13. SocialiteUser accessors --------------------------------------------

static void test_socialite_user_accessors() {
    SocialiteUser u;
    assert(!u.has_avatar());
    assert(!u.has_email());

    u.avatar = "https://example.com/avatar.png";
    u.email  = "test@example.com";
    assert(u.has_avatar());
    assert(u.has_email());
    std::cout << "PASS: SocialiteUser accessors\n";
}

// ---- 14. url_encode ----------------------------------------------------------

static void test_url_encode() {
    assert(url_encode("hello world") == "hello%20world");
    assert(url_encode("a=1&b=2")     == "a%3D1%26b%3D2");
    assert(url_encode("user:email")  == "user%3Aemail");
    assert(url_encode("safe~chars-_.")== "safe~chars-_.");
    std::cout << "PASS: url_encode\n";
}

// ---- 15. json_string ---------------------------------------------------------

static void test_json_string() {
    std::string json = R"({"name":"Alice","age":30,"active":true,"empty":""})";
    assert(json_string(json, "name")   == "Alice");
    assert(json_string(json, "age")    == "30");
    assert(json_string(json, "active") == "true");
    assert(json_string(json, "empty")  == "");
    assert(json_string(json, "absent") == "");
    std::cout << "PASS: json_string extracts values\n";
}

// ---- 16. End-to-end with faked HTTP -----------------------------------------

static void test_end_to_end_faked() {
    caramel::Http::fake_sequence({
        // Token exchange response
        caramel::HttpResponse{200, R"({"access_token":"e2e_tok","expires_in":7200})"},
        // User info response
        caramel::HttpResponse{200,
            R"({"sub":"u001","name":"Eve","email":"eve@g.com","picture":"https://p/e","given_name":"Eve"})"},
    });

    GoogleProvider p(make_creds("google"));
    RedirectOptions opts;
    opts.stateless = true;
    auto url = p.redirect_url(opts);

    assert_contains(url, "accounts.google.com", "Google auth URL");
    assert_contains(url, "openid", "openid scope");

    auto u = p.user("google_code");
    assert(u.id       == "u001");
    assert(u.name     == "Eve");
    assert(u.email    == "eve@g.com");
    assert(u.token    == "e2e_tok");
    assert(u.expires_in == 7200);

    caramel::Http::reset_fake();
    std::cout << "PASS: end-to-end faked HTTP\n";
}

// ---- main -------------------------------------------------------------------

int main() {
    std::cout << "Running Socialite tests...\n\n";

    test_redirect_url_contains_required_params(); // 5 assertions
    test_stateless_omits_state();                 // 1
    test_custom_state_in_url();                   // 2
    test_state_mismatch_throws();                 // 2
    test_token_exchange_mocked();                 // 2
    test_github_user_retrieval();                 // 7
    test_manager_resolves_github();               // 1
    test_manager_resolves_google();               // 1
    test_manager_unknown_driver_throws();         // 1
    test_custom_driver_factory();                 // 1
    test_github_map_user();                       // 5
    test_google_map_user();                       // 5
    test_socialite_user_accessors();              // 4
    test_url_encode();                            // 4
    test_json_string();                           // 5
    test_end_to_end_faked();                      // 6

    std::cout << "\nAll Socialite tests passed! (52 assertions)\n";
    return 0;
}
