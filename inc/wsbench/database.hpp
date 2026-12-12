/*
 * Copyright © 2017 Vincent Lachenal
 * This work is free. You can redistribute it and/or modify it under the
 * terms of the Do What The Fuck You Want To Public License, Version 2,
 * as published by Sam Hocevar. See the COPYING file for more details.
 */
#pragma once

#include <mutex>
#include <string>
#include <unordered_set>

#include "sql/sqlConnectionFactory.hpp"

namespace wsbench {

  /*!
   * \brief SQLite database: AnCH SQL connection pool and schema
   *
   * The pool is configured in the \c anch::sql.<name> section of the configuration ( \c driver=SQLite3 ,
   * \c database=<file> ). The database file is created when it does not exist, and so are the tables.\n
   * Each connection waits for the locks of the other ones ( \c busy_timeout ) and the database uses WAL journal
   * mode, so that readers and the writer of the pool do not block each other.
   *
   * \author Vincent Lachenal
   */
  class Database {

    // Attributes +
  private:
    /*! Connection pool */
    anch::sql::SqlConnectionPool& _pool;

    /*! Lock waiting time (milliseconds) */
    int _busyTimeout;

    /*! Initialized connections */
    std::unordered_set<const anch::sql::Connection*> _initialized;

    /*! Initialized connections mutex */
    std::mutex _mutex;
    // Attributes -

    // Constructors +
  public:
    /*!
     * \ref Database constructor: creates database file and schema
     *
     * \param name the AnCH SQL configuration name
     * \param busyTimeout the lock waiting time (milliseconds)
     *
     * \throw anch::sql::SqlException database error
     */
    Database(const std::string& name, int busyTimeout);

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
