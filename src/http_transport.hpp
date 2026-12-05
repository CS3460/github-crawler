#pragma once

#include <string>
#include <string_view>
#include <utility>
#include <vector>

// Represents the result of an HTTP GET request.
struct HttpResponse
{
    bool transport_ok{false};
    int status{0};
    std::string body;
    std::string error_message;
};

// Represents HTTP request headers as key-value pairs.
using HttpHeaders = std::vector<std::pair<std::string, std::string>>;

// Abstract HTTP GET transport boundary for testability and decoupling.
class IHttpTransport
{
public:
    virtual ~IHttpTransport() = default;
    virtual HttpResponse get(std::string_view path,
                             const HttpHeaders &headers) const = 0;
};

// Concrete HTTP transport implemented using cpp-httplib.
class HttplibTransport : public IHttpTransport
{
public:
    explicit HttplibTransport(std::string base_url = "https://api.github.com");

    HttpResponse get(std::string_view path,
                     const HttpHeaders &headers) const override;

private:
    std::string base_url_;
};
