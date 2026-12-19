#pragma once

#include <Arduino.h>

struct ApiResponse {
    int status;
    String body;
};

class ApiClient {
private:
    String baseUrl;
    String accessToken;

    ApiResponse request(
        const char* method,
        const String& path,
        const String& body,
        const char* contentType,
        bool authenticated
    );

public:
    explicit ApiClient(const String& baseUrl);

    bool login(const String& email, const String& password);

    bool isAuthenticated() const;

    ApiResponse get(const String& path);

    ApiResponse postJson(
        const String& path,
        const String& body
    );
};