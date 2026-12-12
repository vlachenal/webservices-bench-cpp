/*
 * Copyright © 2017 Vincent Lachenal
 * This work is free. You can redistribute it and/or modify it under the
 * terms of the Do What The Fuck You Want To Public License, Version 2,
 * as published by Sam Hocevar. See the COPYING file for more details.
 */
#include "wsbench/application.hpp"

#include "codec/json.hpp"
#include "rest/httpException.hpp"
#include "rest/request.hpp"
#include "rest/response.hpp"
#include "wsbench/errors.hpp"

using wsbench::Application;
using wsbench::Settings;

// Settings +
Settings
Settings::read(const anch::conf::Configuration& conf) {
  Settings settings;
  settings.database = conf.value("wsbench.database").value_or(settings.database);
  if(std::optional<std::string> timeout = conf.value("wsbench.busy-timeout")) {
    settings.busyTimeout = std::stoi(*timeout);
  }
  settings.vacuum = conf.value("wsbench.vacuum").value_or("");
  settings.hardware.cpu = conf.value("wsbench.cpu").value_or("unknown");
  settings.hardware.memory = conf.value("wsbench.memory").value_or("unknown");
  if(std::optional<std::string> compact = conf.value("wsbench.thrift-compact")) {
    settings.thriftCompact = (*compact == "true" || *compact == "1");
  }
  return settings;
}
// Settings -

// Constructors +
Application::Application(Settings settings):
  _settings(std::move(settings)),
  _db(_settings.database, _settings.busyTimeout),
  _customerDAO(_db, _settings.vacuum),
  _statisticsDAO(_db),
  _cache(),
  _customers(_customerDAO),
  _statistics(_statisticsDAO, _cache, _settings.hardware) {
  // JSON as Jackson in Java implementation: unknown fields are ignored, absent values are not written
  anch::json::MappingOptions& options = anch::codec::Json::options(anch::codec::Side::SERVER);
  options.deserialize_ignore_unknown_field = true;
  options.serialize_empty_col = false;
}
// Constructors -

// Methods +
anch::rest::Api
Application::makeApi() {
  anch::rest::Api api;
  // Business errors +
  api.filter([](anch::rest::Request& request, const anch::rest::Next& next) {
    try {
      return next(request);
    } catch(const wsbench::InvalidParametersException& error) {
      throw anch::rest::HttpException(anch::rest::Status::BAD_REQUEST, error.what());
    } catch(const wsbench::NotFoundException& error) {
      throw anch::rest::HttpException(anch::rest::Status::NOT_FOUND, error.what());
    }
  });
  // Business errors -
  wsbench::installRest(api, *this);
  wsbench::installProtobuf(api, *this);
  wsbench::installThrift(api, *this, _settings.thriftCompact);
  api.validate();
  return api;
}
// Methods -
