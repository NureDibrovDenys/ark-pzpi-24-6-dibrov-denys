#include "api_client.h"
#include "network_manager.h"

#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>

ApiClient::ApiClient(const String& baseUrl)
    : baseUrl(baseUrl) {
}

// Кодування параметрів HTML-форми
static String urlEncode(const String& value) {
    String result;
    const char* hex = "0123456789ABCDEF";

    for (size_t i = 0; i < value.length(); i++) {
        unsigned char c = value[i];

        if ((c >= 'A' && c <= 'Z') ||
            (c >= 'a' && c <= 'z') ||
            (c >= '0' && c <= '9') ||
            c == '-' || c == '_' ||
            c == '.' || c == '~') {
            result += static_cast<char>(c);
        } else {
            result += '%';
            result += hex[c >> 4];
            result += hex[c & 15];
        }
    }

    return result;
}

ApiResponse ApiClient::request(
    const char* method,
    const String& path,
    const String& body,
    const char* contentType,
    bool authenticated
) {
    if (!isWiFiConnected()) {
        Serial.println("Wi-Fi is not connected");
        return {-1, ""};
    }

    if (authenticated && !isAuthenticated()) {
        Serial.println("Authentication required");
        return {-1, ""};
    }

    WiFiClient client;
    HTTPClient http;

    if (!http.begin(client, baseUrl + path)) {
        return {-1, ""};
    }

    http.setConnectTimeout(5000);
    http.setTimeout(5000);

    if (contentType != nullptr) {
        http.addHeader("Content-Type", contentType);
    }

    if (authenticated) {
        http.addHeader(
            "Authorization",
            String("Bearer ") + accessToken
        );
    }

    int status = http.sendRequest(method, body);

    String response;

    if (status > 0) {
        response = http.getString();
    } else {
        Serial.println(http.errorToString(status));
    }

    http.end();

    if (status == 401) {
        accessToken = "";
    }

    return {status, response};
}

bool ApiClient::login(
    const String& email,
    const String& password
) {
    accessToken = "";

    String body = "username=";
    body += urlEncode(email);
    body += "&password=";
    body += urlEncode(password);

    ApiResponse response = request(
        "POST",
        "/auth/login",
        body,
        "application/x-www-form-urlencoded",
        false
    );

    Serial.printf("Login HTTP status: %d\n", response.status);

    if (response.status != 200) {
        return false;
    }

    JsonDocument document;

    if (deserializeJson(document, response.body)) {
        Serial.println("Invalid authentication response");
        return false;
    }

    accessToken = document["access_token"] | "";

    return isAuthenticated();
}

bool ApiClient::isAuthenticated() const {
    return accessToken.length() > 0;
}

ApiResponse ApiClient::get(const String& path) {
    return request(
        "GET",
        path,
        "",
        nullptr,
        true
    );
}

ApiResponse ApiClient::postJson(
    const String& path,
    const String& body
) {
    return request(
        "POST",
        path,
        body,
        "application/json",
        true
    );
}