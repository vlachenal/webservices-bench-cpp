/*
 * Copyright © 2017 Vincent Lachenal
 * This work is free. You can redistribute it and/or modify it under the
 * terms of the Do What The Fuck You Want To Public License, Version 2,
 * as published by Sam Hocevar. See the COPYING file for more details.
 */
#include <cstdint>
#include <filesystem>
#include <memory>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

#include <thrift/protocol/TCompactProtocol.h>
#include <thrift/transport/TBufferTransports.h>

#include "CustomerService.h"
#include "customer.pb.h"
#include "conf/configuration.hpp"
#include "json/json.hpp"
#include "rest/api.hpp"
#include "rest/request.hpp"
#include "rest/response.hpp"
#include "sql/sqlConnectionFactory.hpp"
#include "ut/assert.hpp"
#include "ut/unit.hpp"
#include "wsbench/application.hpp"

using anch::rest::Method;
using anch::rest::Request;
using anch::rest::Response;

namespace {

  std::unique_ptr<wsbench::Application> app;

  std::unique_ptr<anch::rest::Api> api;

  // Customer used by tests +
  const std::string CUSTOMER = R"({"first_name":"Chuck","last_name":"Norris","birth_date":"1940-03-10",)"
    R"("email":"chuck.norris@yopmail.com","address":{"lines":["1 rue des Nuages","Bâtiment A"],"zip_code":"33500",)"
    R"("city":"Libourne","country":"France"},"phones":[{"type":"LANDLINE","number":"+33555555555"},)"
    R"({"type":"MOBILE","number":"+33666666666"}]})";
  // Customer used by tests -

  // Helpers +
  Response
  call(Method method, const std::string& target, const std::string& contentType = "", const std::string& body = "",
       std::optional<int> seq = std::nullopt) {
    Request request(method, target);
    if(!contentType.empty()) {
      request.getHeaders().set("Content-Type", contentType);
      request.setBody(body);
    }
    if(seq) {
      request.getHeaders().set("request_seq", std::to_string(*seq));
    }
    return api->handle(request);
  }

  uint16_t
  status(const Response& response) {
    return anch::rest::code(response.getStatus());
  }

  std::string
  createRest(const std::string& json) {
    Response response = call(Method::POST, "/rest/customer", "application/json", json);
    anch::ut::assertThat(status(response) == 201, "Unexpected create status {}: {}", status(response), response.content());
    return response.content();
  }

  int64_t
  count(const std::string& table) {
    auto conn = anch::sql::SqlConnectionFactory::getInstance().getPool("wsbench").borrowResource();
    return conn.get().queryOne<int64_t>("SELECT COUNT(*) FROM " + table).value_or(-1);
  }
  // Helpers -

  // Lifecycle +
  void
  startup() {
    std::filesystem::remove("wsbench-test.db");
    std::filesystem::remove("wsbench-test.db-wal");
    std::filesystem::remove("wsbench-test.db-shm");
    const anch::conf::Configuration& conf = anch::conf::Configuration::loader().name("wsbench-test").folders({"."}).load();
    app = std::make_unique<wsbench::Application>(wsbench::Settings::read(conf));
    api = std::make_unique<anch::rest::Api>(app->makeApi());
  }

  void
  teardown() {
    api.reset();
    app.reset();
  }

  void
  beforeTest() {
    anch::ut::assertTrue(status(call(Method::DELETE, "/rest/customer")) == 200, "Unable to delete customers");
    app->statistics().purge();
  }
  // Lifecycle -

  // RESTful +
  void
  restCreateGet() {
    std::string id = createRest(CUSTOMER);
    Response response = call(Method::GET, "/rest/customer/" + id);
    anch::ut::assertThat(status(response) == 200, "Unexpected get status {}", status(response));
    std::istringstream input(response.content());
    wsbench::Customer customer = anch::json::deserialize<wsbench::Customer>(input);
    anch::ut::assertThat(customer.id == id, "Unexpected identifier {}", customer.id.value_or("<none>"));
    anch::ut::assertTrue(customer.firstName == "Chuck" && customer.lastName == "Norris", "Unexpected names");
    anch::ut::assertThat(customer.birthDate == anch::date::Date(1940, 3, 10), "Unexpected birth date {}",
			 customer.birthDate ? customer.birthDate->format() : "<none>");
    anch::ut::assertTrue(customer.email == "chuck.norris@yopmail.com", "Unexpected email");
    anch::ut::assertTrue(customer.address.has_value(), "Address not found");
    anch::ut::assertThat(customer.address->lines.size() == 2 && customer.address->lines[1] == "Bâtiment A", "Unexpected address lines {}",
			 customer.address->lines.size());
    anch::ut::assertThat(customer.address->zipCode == "33500", "Unexpected ZIP code '{}'", customer.address->zipCode);
    anch::ut::assertThat(customer.phones.size() == 2, "Unexpected number of phones {}", customer.phones.size());
    bool mobile = false;
    for(const wsbench::Phone& phone : customer.phones) {
      anch::ut::assertTrue(phone.id.has_value(), "Phone without identifier");
      if(phone.type == wsbench::PhoneType::MOBILE) {
	mobile = true;
	anch::ut::assertThat(phone.number == "+33666666666", "Unexpected mobile phone number '{}'", phone.number);
      }
    }
    anch::ut::assertTrue(mobile, "Mobile phone not found");
  }

  void
  restList() {
    createRest(CUSTOMER);
    createRest(R"({"first_name":"Bruce","last_name":"Lee","birth_date":"1940-11-27"})");
    createRest(R"({"first_name":"Jean-Claude","last_name":"Van Damme","birth_date":"1960-10-18"})");
    auto list = [](const std::string& query) {
      Response response = call(Method::GET, "/rest/customer" + query);
      anch::ut::assertThat(status(response) == 200, "Unexpected list status {} for '{}'", status(response), query);
      std::istringstream input(response.content());
      std::vector<wsbench::Customer> customers;
      anch::json::deserialize(customers, input);
      return customers;
    };
    anch::ut::assertThat(list("").size() == 3, "Unexpected number of customers {}", list("").size());
    std::vector<wsbench::Customer> found = list("?first_name=Bru%25");
    anch::ut::assertTrue(found.size() == 1 && found[0].lastName == "Lee" && found[0].id && !found[0].birthDate, "Bruce Lee not found");
    anch::ut::assertThat(list("?born_before=1950-01-01").size() == 2, "Unexpected number of customers born before 1950");
    anch::ut::assertThat(list("?born_after=1940-03-11&born_before=1950-01-01").size() == 1, "Unexpected number of customers born in 1940");
    anch::ut::assertThat(list("?birth_date=1960-10-18").size() == 1, "Unexpected number of customers born on 1960-10-18");
    anch::ut::assertThat(list("?email=chuck.norris@yopmail.com").size() == 1, "Chuck Norris not found by email");
    anch::ut::assertThat(status(call(Method::GET, "/rest/customer?born_after=1940")) == 400, "Invalid date is accepted");
  }

  void
  restErrors() {
    anch::ut::assertThat(status(call(Method::GET, "/rest/customer/123")) == 400, "Invalid UUID is accepted");
    anch::ut::assertThat(status(call(Method::GET, "/rest/customer/0b8c4a9e-a7f9-4f72-9b4a-2d5ef0b8b9a1")) == 404, "Unknown customer is found");
    anch::ut::assertThat(status(call(Method::POST, "/rest/customer", "application/json", R"({"last_name":"Doe","birth_date":"1970-01-01"})")) == 400,
			 "Customer without first name is accepted");
    anch::ut::assertThat(status(call(Method::POST, "/rest/customer", "application/json",
				     R"({"first_name":"John","last_name":"Doe","birth_date":"1970-01-01","address":{"lines":[],"city":"Paris"}})")) == 400,
			 "Invalid address is accepted");
    anch::ut::assertThat(count("Customer") == 0, "Invalid customers have been created");
  }
  // RESTful -

  // Protocol Buffers +
  void
  protobuf() {
    webservicebench::Customer customer;
    customer.set_firstname("Chuck");
    customer.set_lastname("Norris");
    customer.set_birthdate(-940809600000); // 1940-03-10 (TZ=UTC in tests)
    customer.mutable_address()->add_lines("1 rue des Nuages");
    customer.mutable_address()->set_zipcode("33500");
    customer.mutable_address()->set_city("Libourne");
    customer.mutable_address()->set_country("France");
    webservicebench::Customer::Phone* phone = customer.add_phones();
    phone->set_type(webservicebench::Customer::Phone::MOBILE);
    phone->set_number("+33666666666");
    Response created = call(Method::POST, "/protobuf/customer", "application/x-protobuf;charset=UTF-8", customer.SerializeAsString(), 1);
    anch::ut::assertThat(status(created) == 201, "Unexpected create status {}: {}", status(created), created.content());
    std::string id = created.content();

    Request get(Method::GET, "/protobuf/customer/" + id);
    get.getHeaders().set("Accept", "application/x-protobuf, application/x-protobuf;charset=UTF-8");
    get.getHeaders().set("request_seq", "2");
    Response response = api->handle(get);
    anch::ut::assertThat(status(response) == 200, "Unexpected get status {}", status(response));
    webservicebench::Customer details;
    anch::ut::assertTrue(details.ParseFromString(response.content()), "Invalid Protocol Buffers customer");
    anch::ut::assertThat(details.id() == id && details.firstname() == "Chuck", "Unexpected customer {}", details.id());
    anch::ut::assertThat(details.birthdate() == customer.birthdate(), "Unexpected birth date {}", details.birthdate());
    anch::ut::assertTrue(details.phones_size() == 1 && details.phones(0).type() == webservicebench::Customer::Phone::MOBILE, "Unexpected phones");
    anch::ut::assertTrue(details.address().lines_size() == 1 && details.address().city() == "Libourne", "Unexpected address");

    Response listed = call(Method::GET, "/protobuf/customer?last_name=Norris");
    webservicebench::ListAllResponse list;
    anch::ut::assertTrue(status(listed) == 200 && list.ParseFromString(listed.content()) && list.customers_size() == 1, "Customer not listed");
    anch::ut::assertThat(app->cache().size() == 2, "Unexpected number of server calls {}", app->cache().size());
  }
  // Protocol Buffers -

  // Thrift +
  /*!
   * Call Thrift service as Java THttpClient with compact protocol
   */
  template<typename Send, typename Receive>
  void
  thriftCall(Send send, Receive receive) {
    auto output = std::make_shared<apache::thrift::transport::TMemoryBuffer>();
    auto input = std::make_shared<apache::thrift::transport::TMemoryBuffer>();
    wsbench::thrift::CustomerServiceClient client(std::make_shared<apache::thrift::protocol::TCompactProtocol>(input),
						  std::make_shared<apache::thrift::protocol::TCompactProtocol>(output));
    send(client);
    Response response = call(Method::POST, "/thrift/customer", "application/x-thrift", output->getBufferAsString());
    anch::ut::assertThat(status(response) == 200, "Unexpected Thrift status {}: {}", status(response), response.content());
    std::string content = response.content();
    input->resetBuffer(reinterpret_cast<uint8_t*>(content.data()), static_cast<uint32_t>(content.size()));
    receive(client);
  }

  void
  thrift() {
    std::string id;
    thriftCall([](wsbench::thrift::CustomerServiceClient& client) {
      wsbench::thrift::CreateRequest request;
      wsbench::thrift::Header header;
      header.__set_requestSeq(1);
      request.__set_header(header);
      wsbench::thrift::Customer customer;
      customer.__set_firstName("Chuck");
      customer.__set_lastName("Norris");
      customer.__set_birthDate(-940809600000);
      wsbench::thrift::Phone phone;
      phone.__set_type(wsbench::thrift::PhoneType::LANDLINE);
      phone.__set_number("+33555555555");
      customer.__set_phones({phone});
      request.__set_customer(customer);
      client.send_create(request);
    }, [&id](wsbench::thrift::CustomerServiceClient& client) {
      client.recv_create(id);
    });
    {
      wsbench::Customer customer = app->customers().getDetails(id);
      anch::ut::assertTrue(customer.firstName == "Chuck" && customer.phones.size() == 1, "Unexpected Thrift customer");
    }

    wsbench::thrift::Customer details;
    thriftCall([&id](wsbench::thrift::CustomerServiceClient& client) {
      wsbench::thrift::GetRequest request;
      request.__set_id(id);
      client.send_get(request);
    }, [&details](wsbench::thrift::CustomerServiceClient& client) {
      client.recv_get(details);
    });
    anch::ut::assertThat(details.id == id && details.birthDate == -940809600000, "Unexpected Thrift customer {} {}", details.id, details.birthDate);

    bool notFound = false;
    thriftCall([](wsbench::thrift::CustomerServiceClient& client) {
      wsbench::thrift::GetRequest request;
      request.__set_id("0b8c4a9e-a7f9-4f72-9b4a-2d5ef0b8b9a1");
      client.send_get(request);
    }, [&notFound](wsbench::thrift::CustomerServiceClient& client) {
      wsbench::thrift::Customer customer;
      try {
	client.recv_get(customer);
      } catch(const wsbench::thrift::CustomerException& error) {
	notFound = (error.code == wsbench::thrift::ErrorCode::NOT_FOUND);
      }
    });
    anch::ut::assertTrue(notFound, "Unknown customer is found");

    std::vector<wsbench::thrift::Customer> customers;
    thriftCall([](wsbench::thrift::CustomerServiceClient& client) {
      wsbench::thrift::ListAllRequest request;
      request.__set_lastName("Nor%");
      client.send_listCustomers(request);
    }, [&customers](wsbench::thrift::CustomerServiceClient& client) {
      client.recv_listCustomers(customers);
    });
    anch::ut::assertThat(customers.size() == 1, "Unexpected number of Thrift customers {}", customers.size());
  }
  // Thrift -

  // Statistics +
  void
  statistics() {
    createRest(CUSTOMER);
    anch::ut::assertTrue(status(call(Method::GET, "/rest/customer", "", "", 1)) == 200, "Unable to list customers"); // with statistics
    anch::ut::assertThat(app->cache().size() == 1, "Unexpected number of server calls {}", app->cache().size());
    const std::string suite = R"({"nb_thread":1,"cpu":"Intel","memory":"16GB","jvm":"21","vendor":"Oracle","os_family":"Linux",)"
      R"("os_version":"6.12","protocol":"rest","mapper":"MAPSTRUCT","comment":"unit test","calls":[)"
      R"({"request_seq":1,"method":"list","client_start":10,"client_end":20,"ok":true},)"
      R"({"request_seq":2,"method":"get","client_start":30,"client_end":40,"ok":false,"err_msg":"timeout"}]})";
    int64_t suites = count("TestSuite");
    Response response = call(Method::PUT, "/rest/stats", "application/json", suite);
    anch::ut::assertThat(status(response) == 201, "Unexpected consolidate status {}: {}", status(response), response.content());
    anch::ut::assertThat(count("TestSuite") == suites + 1, "Test suite has not been saved");
    auto conn = anch::sql::SqlConnectionFactory::getInstance().getPool("wsbench").borrowResource();
    std::optional<int64_t> serverStart = conn.get().queryOne<int64_t>(
      "SELECT c.server_start FROM TestCall c JOIN TestSuite s ON s.id = c.test_suite_id WHERE s.comment = 'unit test' AND c.method = 'list'"
      " ORDER BY c.server_start DESC LIMIT 1");
    anch::ut::assertThat(serverStart && *serverStart > 0, "Server call has not been merged: {}", serverStart.value_or(-1));
    std::optional<std::string> mapper = conn.get().queryOne<std::string>("SELECT TRIM(mapper) FROM TestSuite WHERE comment = 'unit test' LIMIT 1");
    anch::ut::assertThat(mapper == "mapstruct", "Unexpected mapper {}", mapper.value_or("<none>"));

    anch::ut::assertThat(status(call(Method::PUT, "/rest/stats", "application/json", R"({"nb_thread":1,"cpu":"Intel","memory":"16GB","jvm":"21",)"
				     R"("vendor":"Oracle","os_family":"Linux","os_version":"6.12","calls":[]})")) == 400, "Test suite without calls is accepted");
    anch::ut::assertThat(status(call(Method::DELETE, "/rest/stats")) == 204, "Unable to purge statistics");
    anch::ut::assertThat(app->cache().size() == 0, "Statistics have not been purged");
  }
  // Statistics -

}

void
anch::ut::setup(anch::ut::UnitTests& tests) {
  tests
    .name("webservices-bench-cpp API")
    .description("Every protocol endpoint, through anch::rest::Api::handle, with a SQLite database")
    .initialize(startup)
    .uninitialize(teardown)
    .beforeTest(beforeTest)
    .add("rest-create-get", restCreateGet)
    .add("rest-list", restList)
    .add("rest-errors", restErrors)
    .add("protobuf", protobuf)
    .add("thrift", thrift)
    .add("statistics", statistics);
}
