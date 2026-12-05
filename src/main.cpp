#include "crawler_application.hpp"
#include "github_client.hpp"
#include "http_transport.hpp"

int main(int argc, char *argv[])
{
    HttplibTransport transport;
    GitHubClient github_client(transport);
    CrawlerApplication application(github_client);
    return application.run(argc, argv);
}
