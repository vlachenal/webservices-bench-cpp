/*
 * Copyright © 2017 Vincent Lachenal
 * This work is free. You can redistribute it and/or modify it under the
 * terms of the Do What The Fuck You Want To Public License, Version 2,
 * as published by Sam Hocevar. See the COPYING file for more details.
 */
#pragma once

#include "wsbench/database.hpp"
#include "wsbench/dto.hpp"

namespace wsbench {

  /*!
   * \brief Test suites and calls DAO
   *
   * \author Vincent Lachenal
   */
  class StatisticsDAO {

    // Attributes +
  private:
    /*! Database */
    wsbench::Database& _db;
    // Attributes -

    // Constructors +
  public:
    /*!
     * \ref StatisticsDAO constructor
     *
     * \param db the database
     */
    explicit StatisticsDAO(wsbench::Database& db);
    // Constructors -

    // Methods +
  public:
    /*!
     * Save test suite and its calls in one transaction
     *
     * \param suite the test suite (its identifier is set)
     */
    void save(wsbench::TestSuite& suite);
    // Methods -

  };

}
