/*
 * Copyright © 2017 Vincent Lachenal
 * This work is free. You can redistribute it and/or modify it under the
 * terms of the Do What The Fuck You Want To Public License, Version 2,
 * as published by Sam Hocevar. See the COPYING file for more details.
 */
#include "wsbench/customerDAO.hpp"

#include <cstddef>
#include <optional>
#include <sstream>

#include "uuid.hpp"
#include "sql/builder/selectBuilder.hpp"
#include "sql/builder/clauses.hpp"
#include "sql/resultSet.hpp"

using wsbench::CustomerDAO;
using wsbench::Customer;
using wsbench::Address;
using wsbench::Phone;
using wsbench::PhoneType;

namespace {

  // SQL requests +
  const std::string REQ_GET_CUST = "SELECT first_name,last_name,birth_date,email FROM Customer WHERE id = :id";

  const std::string REQ_GET_ADDRESS = "SELECT line1,line2,line3,line4,line5,line6,zip_code,city,country FROM Address WHERE customer_id = :id";

  const std::string REQ_GET_PHONES = "SELECT id,phone_type,number FROM Phone WHERE customer_id = :id";

  const std::string REQ_ADD_CUSTOMER = "INSERT INTO Customer (id,first_name,last_name,birth_date,email)"
    " VALUES (:id,:first_name,:last_name,:birth_date,:email)";

  const std::string REQ_ADD_ADDRESS = "INSERT INTO Address (id,customer_id,line1,line2,line3,line4,line5,line6,zip_code,city,country)"
    " VALUES (:id,:customer_id,:line1,:line2,:line3,:line4,:line5,:line6,:zip_code,:city,:country)";

  const std::string REQ_ADD_PHONE = "INSERT INTO Phone (id,customer_id,phone_type,number) VALUES (:id,:customer_id,:phone_type,:number)";

  // Explicit deletions: SQLite foreign keys (ON DELETE CASCADE) are disabled by default
  const std::string REQ_DELETE_PHONES = "DELETE FROM Phone";

  const std::string REQ_DELETE_ADDRESSES = "DELETE FROM Address";

  const std::string REQ_DELETE_CUSTOMERS = "DELETE FROM Customer";
  // SQL requests -

  /*! Number of address lines in database */
  constexpr std::size_t NB_LINES = 6;

  /*!
   * Trim right spaces (\c CHAR columns)
   *
   * \param value the value
   *
   * \return the trimmed value
   */
  std::string
  trimRight(std::string value) {
    value.erase(value.find_last_not_of(' ') + 1);
    return value;
  }

}

// Constructors +
CustomerDAO::CustomerDAO(wsbench::Database& db, const std::string& vacuum): _db(db), _vacuum() {
  std::istringstream input(vacuum);
  std::string query;
  while(std::getline(input, query, ';')) {
    if(query.find_first_not_of(" \t\r\n") != std::string::npos) {
      _vacuum.push_back(query);
    }
  }
}
// Constructors -

// Methods +
std::vector<Customer>
CustomerDAO::search(const wsbench::SearchRequest& request) {
  // Absent criteria (empty std::optional or list) are skipped
  anch::sql::SQLQuery query = anch::sql::select().field("id").field("first_name").field("last_name")
    .from("Customer")
    .where(anch::sql::clauses()
	   .AND("first_name", anch::sql::like, request.firstName)
	   .AND("last_name", anch::sql::like, request.lastName)
	   .AND("email", anch::sql::equals, request.email)
	   .AND("birth_date", anch::sql::equals, request.birthDate)
	   .AND("birth_date", anch::sql::greaterEquals, request.bornAfter)
	   .AND("birth_date", anch::sql::lesserEquals, request.bornBefore)
	   .AND("id", anch::sql::in, request.ids))
    .build();
  std::vector<Customer> customers;
  auto conn = _db.borrow();
  conn.get().queryMapRow(query.getQuery(), [&customers](anch::sql::ResultSet& res) {
    if(customers.empty()) { // number of rows known once the first one is read (PostgreSQL reads the whole result)
      if(const std::optional<std::size_t> rows = res.rowCount()) {
	customers.reserve(*rows);
      }
    }
    Customer customer;
    customer.id = res.get<std::string>(0);
    res.get<std::string>(1, customer.firstName);
    res.get<std::string>(2, customer.lastName);
    customers.push_back(std::move(customer));
  }, query.getParameters());
  return customers;
}

std::optional<Customer>
CustomerDAO::getDetails(const std::string& id) {
  std::optional<Customer> customer;
  auto conn = _db.borrow();
  const anch::sql::Parameters params = {{"id", id}};
  conn.get().queryMapRow(REQ_GET_CUST, [&customer, &id](anch::sql::ResultSet& res) {
    customer.emplace();
    customer->id = id;
    res.get<std::string>(0, customer->firstName);
    res.get<std::string>(1, customer->lastName);
    customer->birthDate = res.get<anch::date::Date>(2);
    customer->email = res.get<std::string>(3);
  }, params);
  if(!customer) {
    return customer;
  }
  conn.get().queryMapRow(REQ_GET_ADDRESS, [&customer](anch::sql::ResultSet& res) {
    Address& address = customer->address.emplace();
    for(std::size_t i = 0 ; i < NB_LINES ; ++i) {
      std::optional<std::string> line = res.get<std::string>(i);
      if(!line || line->empty()) {
	break;
      }
      address.lines.push_back(std::move(*line));
    }
    address.zipCode = trimRight(res.get<std::string>(6).value_or(""));
    res.get<std::string>(7, address.city);
    res.get<std::string>(8, address.country);
  }, params);
  conn.get().queryMapRow(REQ_GET_PHONES, [&customer](anch::sql::ResultSet& res) {
    Phone& phone = customer->phones.emplace_back();
    phone.id = res.get<std::string>(0);
    phone.type = static_cast<PhoneType>(res.get<int16_t>(1).value_or(static_cast<int16_t>(PhoneType::LANDLINE)));
    phone.number = trimRight(res.get<std::string>(2).value_or(""));
  }, params);
  return customer;
}

std::string
CustomerDAO::createCustomer(const Customer& customer) {
  const std::string customerId = anch::UUID::random().toString();
  auto conn = _db.borrow();
  conn.get().begin(); // rolled back when the connection is released without commit
  conn.get().update(REQ_ADD_CUSTOMER, {
      {"id", customerId},
      {"first_name", customer.firstName},
      {"last_name", customer.lastName},
      {"birth_date", customer.birthDate},
      {"email", customer.email}
    });
  if(customer.address) {
    const Address& address = *customer.address;
    anch::sql::Parameters params = {
      {"id", anch::UUID::random().toString()},
      {"customer_id", customerId},
      {"zip_code", address.zipCode},
      {"city", address.city},
      {"country", address.country}
    };
    for(std::size_t i = 0 ; i < NB_LINES ; ++i) {
      const std::string name = "line" + std::to_string(i + 1);
      if(i < address.lines.size()) {
	params.add(name, address.lines[i]);
      } else {
	params.addNull(name);
      }
    }
    conn.get().update(REQ_ADD_ADDRESS, params);
  }
  if(!customer.phones.empty()) {
    conn.get().batchUpdate(REQ_ADD_PHONE, std::function<void(anch::sql::Parameters&, const Phone&)>([&customerId](anch::sql::Parameters& params, const Phone& phone) {
      params
	.add("id", anch::UUID::random().toString())
	.add("customer_id", customerId)
	.add("phone_type", static_cast<int16_t>(phone.type))
	.add("number", phone.number);
    }), customer.phones);
  }
  conn.get().commit();
  return customerId;
}

void
CustomerDAO::deleteAll() {
  auto conn = _db.borrow();
  conn.get().begin();
  conn.get().update(REQ_DELETE_PHONES);
  conn.get().update(REQ_DELETE_ADDRESSES);
  conn.get().update(REQ_DELETE_CUSTOMERS);
  conn.get().commit();
  // VACUUM can not be executed in a transaction
  for(const std::string& query : _vacuum) {
    conn.get().update(query);
  }
}
// Methods -
