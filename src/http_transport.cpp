#include "http_transport.hpp"

#include <httplib.h>
#include <string>
#include <string_view>
#include <utility>

HttplibTransport::HttplibTransport(std::string base_url)
    : base_url_(std::move(base_url))
{
}

HttpResponse HttplibTransport::get(std::string_view path,
                                   const HttpHeaders &headers) const
{
    httplib::Client client(base_url_);
    client.set_connection_timeout(10, 0);
    client.set_read_timeout(30, 0);

    httplib::Headers httplib_headers;
    for (const auto &[key, value] : headers)
    {
        httplib_headers.emplace(key, value);
    }

    const auto result = client.Get(std::string(path), httplib_headers);
    if (!result)
    {
        return HttpResponse{
            .transport_ok = false,
            .status = 0,
            .body = {},
            .error_message = "HTTP request failed: " + httplib::to_string(result.error())};
    }

    return HttpResponse{
        .transport_ok = true,
        .status = result->status,
        .body = result->body,
        .error_message = {}};
}
