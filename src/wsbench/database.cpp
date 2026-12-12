/*
 * Copyright © 2017 Vincent Lachenal
 * This work is free. You can redistribute it and/or modify it under the
 * terms of the Do What The Fuck You Want To Public License, Version 2,
 * as published by Sam Hocevar. See the COPYING file for more details.
 */
#include "wsbench/database.hpp"

#include <array>
#include <string_view>

#include "sql/resultSet.hpp"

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

}

// Constructors +
Database::Database(const std::string& name, const std::string& driver):
  _pool(anch::sql::SqlConnectionFactory::getInstance().getPool(name)) {
  if(driver != "SQLite3") {
    return; // schema created with webservices-bench scripts
  }
  auto conn = borrow();
  execute(conn.get(), "PRAGMA journal_mode = WAL"); // persistent: stored in database file
  createSchema(conn.get());
}
// Constructors -

// Methods +
anch::PoolableResource<anch::sql::Connection>
Database::borrow() {
  return _pool.borrowResource();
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
