/*
 * Copyright © 2017 Vincent Lachenal
 * This work is free. You can redistribute it and/or modify it under the
 * terms of the Do What The Fuck You Want To Public License, Version 2,
 * as published by Sam Hocevar. See the COPYING file for more details.
 */
#include "wsbench/statisticsDAO.hpp"

#include <functional>
#include <string>

#include "uuid.hpp"

using wsbench::StatisticsDAO;
using wsbench::TestSuite;
using wsbench::Call;

namespace {

  const std::string INS_TEST_SUITE = "INSERT INTO TestSuite "
    "(id, client_cpu, client_memory, client_jvm_version, client_jvm_vendor, client_os_name, "
    "client_os_version, server_cpu, server_memory, server_jvm_version, server_jvm_vendor, "
    "server_os_name, server_os_version, protocol, compression, nb_threads, comment, mapper) "
    "VALUES (:id, :client_cpu, :client_memory, :client_jvm_version, :client_jvm_vendor, :client_os_name, "
    ":client_os_version, :server_cpu, :server_memory, :server_jvm_version, :server_jvm_vendor, "
    ":server_os_name, :server_os_version, :protocol, :compression, :nb_threads, :comment, :mapper)";

  const std::string INS_TEST_CALL = "INSERT INTO TestCall "
    "(request_seq, test_suite_id, method, client_start, server_start, server_end, client_end, ok, error_message) "
    "VALUES (:request_seq, :test_suite_id, :method, :client_start, :server_start, :server_end, :client_end, :ok, :error_message)";

}

// Constructors +
StatisticsDAO::StatisticsDAO(wsbench::Database& db): _db(db) {
  // Nothing to do
}
// Constructors -

// Methods +
void
StatisticsDAO::save(TestSuite& suite) {
  suite.id = anch::UUID::random().toString();
  auto conn = _db.borrow();
  conn.get().begin(); // rolled back when the connection is released without commit
  conn.get().update(INS_TEST_SUITE, {
      {"id", suite.id},
      {"client_cpu", suite.clientCpu},
      {"client_memory", suite.clientMemory},
      {"client_jvm_version", suite.clientJvmVersion},
      {"client_jvm_vendor", suite.clientJvmVendor},
      {"client_os_name", suite.clientOsName},
      {"client_os_version", suite.clientOsVersion},
      {"server_cpu", suite.serverCpu},
      {"server_memory", suite.serverMemory},
      {"server_jvm_version", suite.serverJvmVersion},
      {"server_jvm_vendor", suite.serverJvmVendor},
      {"server_os_name", suite.serverOsName},
      {"server_os_version", suite.serverOsVersion},
      {"protocol", suite.protocol},
      {"compression", suite.compression},
      {"nb_threads", suite.nbThreads},
      {"comment", suite.comment},
      {"mapper", suite.mapper}
    });
  if(!suite.calls.empty()) {
    const std::string& suiteId = suite.id;
    conn.get().batchUpdate(INS_TEST_CALL, std::function<void(anch::sql::Parameters&, const Call&)>([&suiteId](anch::sql::Parameters& params, const Call& call) {
      params
	.add("request_seq", call.seq)
	.add("test_suite_id", suiteId)
	.add("method", call.method)
	.add("client_start", call.clientStart)
	.add("server_start", call.serverStart)
	.add("server_end", call.serverEnd)
	.add("client_end", call.clientEnd)
	.add("ok", call.ok)
	.add("error_message", call.errMsg);
    }), suite.calls);
  }
  conn.get().commit();
}
// Methods -
