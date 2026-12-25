//
//  http::RequestHandlers.hpp
//  dungeon_mobile_site
//
//  Created by Vladimir Tolmachev on 15.04.2025.
//

#ifndef RequestHandlers_hpp
#define RequestHandlers_hpp

#include "http/Server.h"
#include "http/RequestIncoming.h"
#include <filesystem>

namespace http {

class ServerApp;

class RequestHandler {
  public:
    RequestHandler(ServerApp &app) : _app(app) {}
    virtual ~RequestHandler() = default;
    virtual http::Response handle(const http::RequestIncoming &request) = 0;
    void set_sequire(const Handler &handler) { _sequire_handler = handler; }
    const Handler &get_sequire_handler() { return _sequire_handler; }

  protected:
    ServerApp &_app;
    Handler _sequire_handler;
};

class FileContent : public RequestHandler {
public:
    FileContent(ServerApp &app, Handler auth_handler=nullptr);
    virtual http::Response handle(const http::RequestIncoming &request) override;

    static bool normalize_asset_path(std::string_view input, std::filesystem::path &out_path);
};

class Redirect : public RequestHandler {
  public:
    Redirect(ServerApp &app, const std::string& redirect);
    virtual http::Response handle(const http::RequestIncoming &request) override;

  private:
    std::string _redirect;
};

class Handler404 : public RequestHandler {
  public:
    using RequestHandler::RequestHandler;
    virtual http::Response handle(const http::RequestIncoming &request) override;
};

// Common health endpoint; database verification can be disabled for services without MySQL.
class HealthHandler : public RequestHandler {
  public:
    explicit HealthHandler(ServerApp& app, bool check_mysql = true);
    virtual http::Response handle(const http::RequestIncoming &request) override;

  private:
    bool _check_mysql;
};

} // namespace http

#endif /* http::RequestHandlers_hpp */
