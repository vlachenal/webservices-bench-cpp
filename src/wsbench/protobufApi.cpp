/*
 * Copyright © 2017 Vincent Lachenal
 * This work is free. You can redistribute it and/or modify it under the
 * terms of the Do What The Fuck You Want To Public License, Version 2,
 * as published by Sam Hocevar. See the COPYING file for more details.
 */
#include <string>

#include "customer.pb.h"
#include "codec/protobuf.hpp"
#include "rest/body.hpp"
#include "rest/response.hpp"
#include "wsbench/application.hpp"
#include "requests.hpp"

namespace wpb = webservicebench;

namespace {

  /*! Protocol in statistics */
  constexpr const char* PROTOCOL = "protobuf";

  // Customer +
  /*!
   * Convert customer to Protocol Buffers
   *
   * \param dto the customer
   * \param customer the Protocol Buffers customer to fill
   */
  void
  toProtobuf(wsbench::Customer&& dto, wpb::Customer& customer) {
    if(dto.id) {
      customer.set_id(std::move(*dto.id));
    }
    customer.set_firstname(std::move(dto.firstName));
    customer.set_lastname(std::move(dto.lastName));
    if(dto.birthDate) {
      customer.set_birthdate(wsbench::detail::toMillis(*dto.birthDate));
    }
    if(dto.email) {
      customer.set_email(std::move(*dto.email));
    }
    if(dto.address) {
      wpb::Customer::Address* address = customer.mutable_address();
      for(std::string& line : dto.address->lines) {
	address->add_lines(std::move(line));
      }
      address->set_zipcode(std::move(dto.address->zipCode));
      address->set_city(std::move(dto.address->city));
      address->set_country(std::move(dto.address->country));
    }
    for(wsbench::Phone& phone : dto.phones) {
      wpb::Customer::Phone* pbPhone = customer.add_phones();
      pbPhone->set_number(std::move(phone.number));
      pbPhone->set_type(phone.type == wsbench::PhoneType::MOBILE ? wpb::Customer::Phone::MOBILE : wpb::Customer::Phone::LANDLINE);
    }
  }

  /*!
   * Convert Protocol Buffers customer (empty values are absent values)
   *
   * \param customer the Protocol Buffers customer
   *
   * \return the customer
   */
  wsbench::Customer
  fromProtobuf(const wpb::Customer& customer) {
    wsbench::Customer dto;
    if(!customer.id().empty()) {
      dto.id = customer.id();
    }
    dto.firstName = customer.firstname();
    dto.lastName = customer.lastname();
    if(customer.birthdate() != 0) {
      dto.birthDate = wsbench::detail::fromMillis(customer.birthdate());
    }
    if(!customer.email().empty()) {
      dto.email = customer.email();
    }
    if(customer.has_address()) {
      wsbench::Address& address = dto.address.emplace();
      address.lines.assign(customer.address().lines().begin(), customer.address().lines().end());
      address.zipCode = customer.address().zipcode();
      address.city = customer.address().city();
      address.country = customer.address().country();
    }
    for(const wpb::Customer::Phone& phone : customer.phones()) {
      wsbench::Phone& dtoPhone = dto.phones.emplace_back();
      dtoPhone.number = phone.number();
      dtoPhone.type = phone.type() == wpb::Customer::Phone::MOBILE ? wsbench::PhoneType::MOBILE : wsbench::PhoneType::LANDLINE;
    }
    return dto;
  }
  // Customer -

  // Statistics +
  /*!
   * Convert Protocol Buffers test suite
   *
   * \param test the Protocol Buffers test suite
   *
   * \return the test suite
   */
  wsbench::TestSuite
  fromProtobuf(const wpb::TestSuite& test) {
    wsbench::TestSuite suite;
    suite.clientCpu = test.cpu();
    suite.clientMemory = test.memory();
    suite.clientJvmVersion = test.jvm();
    suite.clientJvmVendor = test.vendor();
    suite.clientOsName = test.osfamily();
    suite.clientOsVersion = test.osversion();
    suite.nbThreads = test.nbthread();
    if(!test.compression().empty()) {
      suite.compression = test.compression();
    }
    suite.protocol = test.protocol().empty() ? PROTOCOL : test.protocol();
    if(!test.comment().empty()) {
      suite.comment = test.comment();
    }
    switch(test.mapper()) {
    case wpb::DOZER:
      suite.mapper = "dozer";
      break;
    case wpb::MAPSTRUCT:
      suite.mapper = "mapstruct";
      break;
    default:
      suite.mapper = "manual";
    }
    suite.calls.reserve(static_cast<std::size_t>(test.calls_size()));
    for(const wpb::TestSuite::ClientCall& call : test.calls()) {
      wsbench::Call& dto = suite.calls.emplace_back();
      dto.seq = call.requestseq();
      dto.protocol = call.protocol().empty() ? PROTOCOL : call.protocol();
      dto.method = call.method();
      dto.clientStart = call.clientstart();
      dto.clientEnd = call.clientend();
      dto.ok = call.ok();
      if(!call.errmsg().empty()) {
	dto.errMsg = call.errmsg();
      }
    }
    return suite;
  }
  // Statistics -

}

void
wsbench::installProtobuf(anch::rest::Api& api, wsbench::Application& app) {
  // Customer +
  api.get("/protobuf/customer", [&app](const anch::rest::Request& request) {
    wsbench::CallTracker call(app.cache(), wsbench::detail::requestSeq(request), PROTOCOL, "list");
    wpb::ListAllResponse response;
    for(wsbench::Customer& customer : app.customers().search(wsbench::detail::searchRequest(request))) {
      toProtobuf(std::move(customer), *response.add_customers());
    }
    return response;
  }).produces<anch::codec::Protobuf>();

  api.get("/protobuf/customer/{id}", [&app](const anch::rest::Request& request, std::string id) {
    wsbench::CallTracker call(app.cache(), wsbench::detail::requestSeq(request), PROTOCOL, "get");
    wpb::Customer customer;
    toProtobuf(app.customers().getDetails(id), customer);
    return customer;
  }).produces<anch::codec::Protobuf>();

  api.post("/protobuf/customer", [&app](const anch::rest::Request& request, anch::rest::Body<wpb::Customer> customer) {
    wsbench::CallTracker call(app.cache(), wsbench::detail::requestSeq(request), PROTOCOL, "create");
    return anch::rest::Response(anch::rest::Status::CREATED)
      .contentType("text/plain")
      .body(app.customers().create(fromProtobuf(*customer)));
  }).consumes<anch::codec::Protobuf>();

  api.del("/protobuf/customer", [&app]() {
    app.customers().deleteAll();
  }).status(anch::rest::Status::OK);
  // Customer -

  // Statistics +
  api.put("/protobuf/stats", [&app](anch::rest::Body<wpb::TestSuite> test) {
    app.statistics().consolidate(fromProtobuf(*test));
  }).consumes<anch::codec::Protobuf>().status(anch::rest::Status::CREATED);

  api.del("/protobuf/stats", [&app]() {
    app.statistics().purge();
  });
  // Statistics -
}
