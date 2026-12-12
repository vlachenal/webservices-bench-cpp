/*
 * Copyright © 2017 Vincent Lachenal
 * This work is free. You can redistribute it and/or modify it under the
 * terms of the Do What The Fuck You Want To Public License, Version 2,
 * as published by Sam Hocevar. See the COPYING file for more details.
 */
#pragma once

#include <string>

#include "sql/sqlConnectionFactory.hpp"

namespace wsbench {

  /*!
   * \brief SQLite database: AnCH SQL connection pool and schema
   *
   * The pool is configured in the \c anch::sql.<name> section of the configuration.\n
   * SQLite3 ( \c database=<file> , \c busy-timeout=<milliseconds> ): the driver creates the database file when
   * it does not exist, and the tables are created at startup. The database uses WAL journal mode, so that readers
   * and the writer of the pool do not block each other.\n
   * PostgreSQL and MySQL/MariaDB: the tables are created with webservices-bench scripts ( \c sql/customer.sql and
   * \c sql/customer-mysql.sql ), as for Java implementation.
   *
   * \author Vincent Lachenal
   */
  class Database {

    // Attributes +
  private:
    /*! Connection pool */
    anch::sql::SqlConnectionPool& _pool;
    // Attributes -

    // Constructors +
  public:
    /*!
     * \ref Database constructor: creates SQLite3 schema
     *
     * \param name the AnCH SQL configuration name
     * \param driver the AnCH SQL driver name
     *
     * \throw anch::sql::SqlException database error
     */
    Database(const std::string& name, const std::string& driver);

    Database(const Database&) = delete;
    Database(Database&&) = delete;
    // Constructors -

    // Methods +
  public:
    /*!
     * Borrow a connection from the pool (until the returned resource is destroyed)
     *
     * \return the connection
     */
    anch::PoolableResource<anch::sql::Connection> borrow();

  private:
    /*!
     * Create tables when they do not exist
     *
     * \param conn the connection
     */
    static void createSchema(anch::sql::Connection& conn);
    // Methods -

  };

}
