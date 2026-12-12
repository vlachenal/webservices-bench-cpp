/*
 * Copyright © 2017 Vincent Lachenal
 * This work is free. You can redistribute it and/or modify it under the
 * terms of the Do What The Fuck You Want To Public License, Version 2,
 * as published by Sam Hocevar. See the COPYING file for more details.
 */
#pragma once

#include <string>

#include "conf/configuration.hpp"
#include "rest/api.hpp"
#include "wsbench/customerBusiness.hpp"
#include "wsbench/customerDAO.hpp"
#include "wsbench/database.hpp"
#include "wsbench/statisticsBusiness.hpp"
#include "wsbench/statisticsCache.hpp"
#include "wsbench/statisticsDAO.hpp"

/*!
 * webservices-bench C++ implementation: customers and statistics services over RESTful (JSON), Protocol Buffers
 * (REST) and Thrift (HTTP) protocols, with AnCH framework and SQLite.
 */
namespace wsbench {

  /*!
   * \brief Application settings (\c wsbench section of the configuration)
   */
  struct Settings {
    /*! AnCH SQL configuration name ( \c wsbench.database , \c anch::sql.<name> section) */
    std::string database = "wsbench";
    /*! AnCH SQL driver ( \c anch::sql.<name>.driver : \c SQLite3 , \c PostgreSQL or \c MySQL ) */
    std::string driver = "SQLite3";
    /*! Statements executed after every customers have been deleted ( \c wsbench.vacuum , \c ; separated) */
    std::string vacuum;
    /*! Server hardware ( \c wsbench.cpu and \c wsbench.memory ) */
    wsbench::Hardware hardware;
    /*! Content type \c application/x-thrift is Thrift compact protocol ( \c wsbench.thrift-compact ,
     *  as Java implementation), binary protocol otherwise */
    bool thriftCompact = true;

    /*!
     * Read settings from configuration
     *
     * \param conf the configuration
     *
     * \return the settings
     */
    static Settings read(const anch::conf::Configuration& conf);
  };

  /*!
   * \brief Application: database, DAO, business and statistics cache.\n
   * Its API is served by the anch-rest nginx module (see \c src/nginx.cpp ).
   *
   * \author Vincent Lachenal
   */
  class Application {

    // Attributes +
  private:
    /*! Settings */
    wsbench::Settings _settings;

    /*! Database */
    wsbench::Database _db;

    /*! Customer DAO */
    wsbench::CustomerDAO _customerDAO;

    /*! Statistics DAO */
    wsbench::StatisticsDAO _statisticsDAO;

    /*! Statistics cache */
    wsbench::StatisticsCache _cache;

    /*! Customer business */
    wsbench::CustomerBusiness _customers;

    /*! Statistics business */
    wsbench::StatisticsBusiness _statistics;
    // Attributes -

    // Constructors +
  public:
    /*!
     * \ref Application constructor
     *
     * \param settings the settings
     *
     * \throw anch::sql::SqlException database error
     */
    explicit Application(wsbench::Settings settings);

    Application(const Application&) = delete;
    Application(Application&&) = delete;
    // Constructors -

    // Methods +
  public:
    /*!
     * Make API: every protocol endpoints. The API refers to the application which has to outlive it.
     *
     * \return the API
     */
    anch::rest::Api makeApi();

    /*!
     * Customer business getter
     *
     * \return the customer business
     */
    wsbench::CustomerBusiness& customers() noexcept;

    /*!
     * Statistics business getter
     *
     * \return the statistics business
     */
    wsbench::StatisticsBusiness& statistics() noexcept;

    /*!
     * Statistics cache getter
     *
     * \return the statistics cache
     */
    wsbench::StatisticsCache& cache() noexcept;
    // Methods -

  };

  /*!
   * Install RESTful (JSON) endpoints: \c /rest/customer and \c /rest/stats
   *
   * \param api the API
   * \param app the application
   */
  void installRest(anch::rest::Api& api, wsbench::Application& app);

  /*!
   * Install Protocol Buffers (REST) endpoints: \c /protobuf/customer and \c /protobuf/stats
   *
   * \param api the API
   * \param app the application
   */
  void installProtobuf(anch::rest::Api& api, wsbench::Application& app);

  /*!
   * Install Thrift (HTTP) services: \c /thrift/customer and \c /thrift/statistics
   *
   * \param api the API
   * \param app the application
   * \param compact \c application/x-thrift is the compact protocol ( \c true ) or the binary one
   */
  void installThrift(anch::rest::Api& api, wsbench::Application& app, bool compact);

}

// Inline implementations +
inline wsbench::CustomerBusiness&
wsbench::Application::customers() noexcept {
  return _customers;
}

inline wsbench::StatisticsBusiness&
wsbench::Application::statistics() noexcept {
  return _statistics;
}

inline wsbench::StatisticsCache&
wsbench::Application::cache() noexcept {
  return _cache;
}
// Inline implementations -
