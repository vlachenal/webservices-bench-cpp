/*
 * Copyright © 2017 Vincent Lachenal
 * This work is free. You can redistribute it and/or modify it under the
 * terms of the Do What The Fuck You Want To Public License, Version 2,
 * as published by Sam Hocevar. See the COPYING file for more details.
 */
#include "wsbench/database.hpp"

#include <array>
#include <filesystem>
#include <fstream>
#include <optional>
#include <string_view>

#include "conf/configuration.hpp"
#include "sql/resultSet.hpp"
#include "sql/sqlException.hpp"

using wsbench::Database;

namespace {

  /*! Tables (SQLite version of webservices-bench sql/customer.sql: UUID and dates are texts) */
  constexpr std::array<std::string_view, 8> SCHEMA = {
    "CREATE TABLE IF NOT EXISTS Customer ("
    " id TEXT PRIMARY KEY,"
    " first_name VARCHAR(256) NOT NULL,"
    " last_name VARCHAR(256) NOT NULL,"
    " birth_date TEXT NOT NULL,"
    " email VARCHAR(512))",

    "CREATE TABLE IF NOT EXISTS Address ("
    " id TEXT PRIMARY KEY,"
    " customer_id TEXT NOT NULL REFERENCES Customer(id) ON DELETE CASCADE,"
    " line1 VARCHAR(256) NOT NULL,"
    " line2 VARCHAR(256),"
    " line3 VARCHAR(256),"
    " line4 VARCHAR(256),"
    " line5 VARCHAR(256),"
    " line6 VARCHAR(256),"
    " zip_code CHAR(10) NOT NULL,"
    " city VARCHAR(128) NOT NULL,"
    " country VARCHAR(64) NOT NULL)",

    "CREATE INDEX IF NOT EXISTS Address_customer_id_idx ON Address(customer_id)",

    "CREATE TABLE IF NOT EXISTS Phone ("
    " id TEXT PRIMARY KEY,"
    " customer_id TEXT NOT NULL REFERENCES Customer(id) ON DELETE CASCADE,"
    " phone_type SMALLINT,"
    " number CHAR(32))",

    "CREATE INDEX IF NOT EXISTS Phone_customer_id_idx ON Phone(customer_id)",

    "CREATE TABLE IF NOT EXISTS TestSuite ("
    " id TEXT PRIMARY KEY,"
    " client_cpu VARCHAR(64) NOT NULL,"
    " client_memory VARCHAR(64) NOT NULL,"
    " client_jvm_version VARCHAR(128) NOT NULL,"
    " client_jvm_vendor VARCHAR(128) NOT NULL,"
    " client_os_name VARCHAR(128) NOT NULL,"
    " client_os_version VARCHAR(128) NOT NULL,"
    " server_cpu VARCHAR(64) NOT NULL,"
    " server_memory VARCHAR(64) NOT NULL,"
    " server_jvm_version VARCHAR(128) NOT NULL,"
    " server_jvm_vendor VARCHAR(128) NOT NULL,"
    " server_os_name VARCHAR(128) NOT NULL,"
    " server_os_version VARCHAR(128) NOT NULL,"
    " protocol VARCHAR(64) NOT NULL,"
    " compression CHAR(8),"
    " nb_threads INTEGER NOT NULL,"
    " comment VARCHAR(1024),"
    " mapper CHAR(16) NOT NULL DEFAULT 'manual')",

    "CREATE TABLE IF NOT EXISTS TestCall ("
    " request_seq INTEGER NOT NULL,"
    " test_suite_id TEXT NOT NULL REFERENCES TestSuite(id) ON DELETE CASCADE,"
    " method VARCHAR(32) NOT NULL,"
    " client_start BIGINT NOT NULL,"
    " server_start BIGINT NOT NULL,"
    " server_end BIGINT NOT NULL,"
    " client_end BIGINT NOT NULL,"
    " ok BOOLEAN NOT NULL,"
    " error_message VARCHAR(512),"
    " PRIMARY KEY (request_seq, test_suite_id, method))",

    "CREATE INDEX IF NOT EXISTS TestCall_test_suite_id_method_idx ON TestCall(test_suite_id,method)"
  };

  /*!
   * Execute a statement which can return rows ( \c PRAGMA )
   *
   * \param conn the connection
   * \param query the statement
   */
  void
  execute(anch::sql::Connection& conn, const std::string& query) {
    conn.queryExtract(query, [](anch::sql::ResultSet& res) { while(res.next()) {} }); // rows have to be read to execute the statement
  }

  /*!
   * Create SQLite database file when it does not exist: AnCH SQLite3 driver does not create it,
   * and an empty file is an empty SQLite database
   *
   * \param name the AnCH SQL configuration name
   */
  void
  createDatabaseFile(const std::string& name) {
    std::optional<std::string> database = anch::conf::Configuration::inst().value("anch::sql." + name + ".database");
    if(!database) {
      throw anch::sql::SqlException("anch::sql." + name + ".database is not set");
    }
    std::string path = database->substr(0, database->find('?')); // URI parameters
    if(path.empty() || path.starts_with(':')) { // :memory:
      return;
    }
    if(!std::filesystem::exists(path)) {
      std::ofstream file(path, std::ios::app);
      if(!file) {
	throw anch::sql::SqlException("Unable to create SQLite database " + path);
      }
    }
  }

}

// Constructors +
Database::Database(const std::string& name, int busyTimeout):
  _pool((createDatabaseFile(name), anch::sql::SqlConnectionFactory::getInstance().getPool(name))),
  _busyTimeout(busyTimeout),
  _initialized(),
  _mutex() {
  auto conn = borrow();
  execute(conn.get(), "PRAGMA journal_mode = WAL"); // persistent: stored in database file
  createSchema(conn.get());
}
// Constructors -

// Methods +
anch::PoolableResource<anch::sql::Connection>
Database::borrow() {
  anch::PoolableResource<anch::sql::Connection> conn = _pool.borrowResource();
  std::lock_guard<std::mutex> lock(_mutex);
  if(_initialized.insert(&conn.get()).second) { // per connection settings
    try {
      execute(conn.get(), "PRAGMA busy_timeout = " + std::to_string(_busyTimeout));
    } catch(...) {
      _initialized.erase(&conn.get());
      throw;
    }
  }
  return conn;
}

void
Database::createSchema(anch::sql::Connection& conn) {
  conn.begin();
  for(std::string_view query : SCHEMA) {
    conn.update(std::string(query));
  }
  conn.commit();
}
// Methods -
