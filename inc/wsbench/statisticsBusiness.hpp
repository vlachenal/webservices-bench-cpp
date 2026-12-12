/*
 * Copyright © 2017 Vincent Lachenal
 * This work is free. You can redistribute it and/or modify it under the
 * terms of the Do What The Fuck You Want To Public License, Version 2,
 * as published by Sam Hocevar. See the COPYING file for more details.
 */
#pragma once

#include <string>

#include "wsbench/dto.hpp"
#include "wsbench/statisticsCache.hpp"
#include "wsbench/statisticsDAO.hpp"

namespace wsbench {

  /*!
   * \brief Server hardware (configuration: \c wsbench.cpu and \c wsbench.memory )
   */
  struct Hardware {
    /*! CPU model */
    std::string cpu;
    /*! Memory */
    std::string memory;
  };

  /*!
   * \brief Statistics business: consolidates client calls with server calls and environment
   *
   * \author Vincent Lachenal
   */
  class StatisticsBusiness {

    // Attributes +
  private:
    /*! Statistics DAO */
    wsbench::StatisticsDAO& _dao;

    /*! Statistics cache */
    wsbench::StatisticsCache& _cache;

    /*! Server hardware */
    wsbench::Hardware _hardware;
    // Attributes -

    // Constructors +
  public:
    /*!
     * \ref StatisticsBusiness constructor
     *
     * \param dao the statistics DAO
     * \param cache the statistics cache
     * \param hardware the server hardware
     */
    StatisticsBusiness(wsbench::StatisticsDAO& dao, wsbench::StatisticsCache& cache, wsbench::Hardware hardware);
    // Constructors -

    // Methods +
  public:
    /*!
     * Consolidate and save test suite
     *
     * \param suite the client test suite
     *
     * \throw InvalidParametersException missing field or calls
     */
    void consolidate(wsbench::TestSuite suite);

    /*!
     * Purge server statistics
     */
    void purge();
    // Methods -

  };

}
