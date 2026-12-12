/*
 * Copyright © 2017 Vincent Lachenal
 * This work is free. You can redistribute it and/or modify it under the
 * terms of the Do What The Fuck You Want To Public License, Version 2,
 * as published by Sam Hocevar. See the COPYING file for more details.
 */
#include <filesystem>
#include <memory>
#include <string>
#include <string_view>

#include "conf/configuration.hpp"
#include "rest/api.hpp"
#include "rest/nginxApplication.hpp"
#include "wsbench/application.hpp"

namespace {

  /*! Application of the nginx worker process (outlives its API) */
  std::unique_ptr<wsbench::Application> APPLICATION;

}

/*!
 * Create API of an nginx worker: <tt>anch_rest_app <libwsbench-nginx.so> <configuration file>;</tt>
 *
 * \param config the configuration file ( \c wsbench.ini by default, in nginx working directory)
 *
 * \return the API
 */
std::unique_ptr<anch::rest::Api>
createApi(std::string_view config) {
  std::filesystem::path path(config.empty() ? std::string_view("wsbench.ini") : config);
  std::filesystem::path folder = path.has_parent_path() ? path.parent_path() : std::filesystem::path(".");
  const anch::conf::Configuration& conf = anch::conf::Configuration::loader()
    .name(path.stem().string())
    .folders({folder})
    .load();
  if(!APPLICATION) {
    APPLICATION = std::make_unique<wsbench::Application>(wsbench::Settings::read(conf));
  }
  return std::make_unique<anch::rest::Api>(APPLICATION->makeApi());
}
ANCH_REST_APPLICATION(createApi)
