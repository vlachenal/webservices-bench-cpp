/*
 * Copyright © 2017 Vincent Lachenal
 * This work is free. You can redistribute it and/or modify it under the
 * terms of the Do What The Fuck You Want To Public License, Version 2,
 * as published by Sam Hocevar. See the COPYING file for more details.
 */
#include <optional>
#include <string>
#include <vector>

#include "codec/json.hpp"
#include "json/json.hpp"
#include "rest/body.hpp"
#include "rest/response.hpp"
#include "wsbench/application.hpp"
#include "requests.hpp"

namespace {

  /*! Protocol in statistics */
  constexpr const char* PROTOCOL = "rest";

  /*!
   * \brief RESTful client call statistics
   */
  struct RestClientCall {
    int32_t requestSeq = -1;
    std::optional<std::string> protocol;
    std::string method;
    int64_t clientStart = -1;
    int64_t clientEnd = -1;
    bool ok = true;
    std::optional<std::string> errMsg;
  };

  /*!
   * \brief RESTful test suite
   */
  struct RestTestSuite {
    std::optional<std::string> id;
    int32_t nbThread = 0;
    std::optional<std::string> compression;
    std::string cpu;
    std::string memory;
    std::string jvm;
    std::string vendor;
    std::string osFamily;
    std::string osVersion;
    std::optional<std::string> protocol;
    std::optional<std::string> comment;
    std::vector<RestClientCall> calls;
    std::optional<std::string> mapper;
  };

}

template<>
struct anch::Mapping<RestClientCall> {
  static void
  registerObject(anch::ObjectMapper<RestClientCall> auto& mapper) {
    mapper
      .registerField("request_seq", &RestClientCall::requestSeq, anch::val::required)
      .registerField("protocol", &RestClientCall::protocol)
      .registerField("method", &RestClientCall::method, anch::val::required)
      .registerField("client_start", &RestClientCall::clientStart, anch::val::required)
      .registerField("client_end", &RestClientCall::clientEnd, anch::val::required)
      .registerField("ok", &RestClientCall::ok, anch::val::required)
      .registerField("err_msg", &RestClientCall::errMsg);
  }
};

template<>
struct anch::Mapping<RestTestSuite> {
  static void
  registerObject(anch::ObjectMapper<RestTestSuite> auto& mapper) {
    mapper
      .registerField("id", &RestTestSuite::id)
      .registerField("nb_thread", &RestTestSuite::nbThread, anch::val::required)
      .registerField("compression", &RestTestSuite::compression)
      .registerField("cpu", &RestTestSuite::cpu, anch::val::required)
      .registerField("memory", &RestTestSuite::memory, anch::val::required)
      .registerField("jvm", &RestTestSuite::jvm, anch::val::required)
      .registerField("vendor", &RestTestSuite::vendor, anch::val::required)
      .registerField("os_family", &RestTestSuite::osFamily, anch::val::required)
      .registerField("os_version", &RestTestSuite::osVersion, anch::val::required)
      .registerField("protocol", &RestTestSuite::protocol)
      .registerField("comment", &RestTestSuite::comment)
      .registerField("calls", &RestTestSuite::calls, anch::val::required)
      .registerField("mapper", &RestTestSuite::mapper);
  }
};

namespace {

  /*!
   * Convert RESTful test suite
   *
   * \param test the RESTful test suite
   *
   * \return the test suite
   */
  wsbench::TestSuite
  fromRest(RestTestSuite&& test) {
    wsbench::TestSuite suite;
    suite.clientCpu = std::move(test.cpu);
    suite.clientMemory = std::move(test.memory);
    suite.clientJvmVersion = std::move(test.jvm);
    suite.clientJvmVendor = std::move(test.vendor);
    suite.clientOsName = std::move(test.osFamily);
    suite.clientOsVersion = std::move(test.osVersion);
    suite.nbThreads = test.nbThread;
    suite.compression = std::move(test.compression);
    suite.protocol = test.protocol.value_or(PROTOCOL);
    suite.comment = std::move(test.comment);
    suite.mapper = wsbench::detail::mapperName(test.mapper.value_or("manual"));
    suite.calls.reserve(test.calls.size());
    for(RestClientCall& call : test.calls) {
      wsbench::Call& dto = suite.calls.emplace_back();
      dto.seq = call.requestSeq;
      dto.protocol = call.protocol.value_or(PROTOCOL);
      dto.method = std::move(call.method);
      dto.clientStart = call.clientStart;
      dto.clientEnd = call.clientEnd;
      dto.ok = call.ok;
      dto.errMsg = std::move(call.errMsg);
    }
    return suite;
  }

}

void
wsbench::installRest(anch::rest::Api& api, wsbench::Application& app) {
  // Customer +
  api.get("/rest/customer", [&app](const anch::rest::Request& request) {
    wsbench::CallTracker call(app.cache(), wsbench::detail::requestSeq(request), PROTOCOL, "list");
    return app.customers().search(wsbench::detail::searchRequest(request));
  }).produces<anch::codec::Json>();

  api.get("/rest/customer/{id}", [&app](const anch::rest::Request& request, std::string id) {
    wsbench::CallTracker call(app.cache(), wsbench::detail::requestSeq(request), PROTOCOL, "get");
    return app.customers().getDetails(id);
  }).produces<anch::codec::Json>();

  api.post("/rest/customer", [&app](const anch::rest::Request& request, anch::rest::Body<wsbench::Customer> customer) {
    wsbench::CallTracker call(app.cache(), wsbench::detail::requestSeq(request), PROTOCOL, "create");
    return anch::rest::Response(anch::rest::Status::CREATED)
      .contentType("text/plain")
      .body(app.customers().create(*customer));
  }).consumes<anch::codec::Json>();

  api.del("/rest/customer", [&app]() {
    app.customers().deleteAll();
  }).status(anch::rest::Status::OK);
  // Customer -

  // Statistics +
  api.put("/rest/stats", [&app](anch::rest::Body<RestTestSuite> test) {
    app.statistics().consolidate(fromRest(std::move(*test)));
  }).consumes<anch::codec::Json>().status(anch::rest::Status::CREATED);

  api.del("/rest/stats", [&app]() {
    app.statistics().purge();
  });
  // Statistics -
}
