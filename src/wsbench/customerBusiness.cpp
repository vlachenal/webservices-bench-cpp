/*
 * Copyright © 2017 Vincent Lachenal
 * This work is free. You can redistribute it and/or modify it under the
 * terms of the Do What The Fuck You Want To Public License, Version 2,
 * as published by Sam Hocevar. See the COPYING file for more details.
 */
#include "wsbench/customerBusiness.hpp"

#include <exception>

#include "uuid.hpp"
#include "wsbench/errors.hpp"

using wsbench::CustomerBusiness;
using wsbench::Customer;
using wsbench::InvalidParametersException;
using wsbench::NotFoundException;

// Constructors +
CustomerBusiness::CustomerBusiness(wsbench::CustomerDAO& dao): _dao(dao) {
  // Nothing to do
}
// Constructors -

// Methods +
void
CustomerBusiness::checkUUID(const std::string& id) {
  try {
    anch::UUID::parseUUID(id);
  } catch(const std::exception&) {
    throw InvalidParametersException(id + " is not an UUID");
  }
}

std::vector<Customer>
CustomerBusiness::search(const wsbench::SearchRequest& request) {
  for(const std::string& id : request.ids) {
    checkUUID(id);
  }
  return _dao.search(request);
}

Customer
CustomerBusiness::getDetails(const std::string& id) {
  checkUUID(id);
  std::optional<Customer> customer = _dao.getDetails(id);
  if(!customer) {
    throw NotFoundException("Customer " + id + " does not exist");
  }
  return std::move(*customer);
}

std::string
CustomerBusiness::create(const Customer& customer) {
  // Customer structure checks +
  if(customer.firstName.empty() || customer.lastName.empty() || !customer.birthDate) {
    throw InvalidParametersException("Customer first_name, last_name and brith_date has to be set");
  }
  // Customer structure checks -
  // Address structure checks +
  if(customer.address) {
    const wsbench::Address& addr = *customer.address;
    if(addr.lines.empty() || addr.zipCode.empty() || addr.city.empty() || addr.country.empty()) {
      throw InvalidParametersException("Address lines, zip_code, city and country has to be set");
    }
    if(addr.lines.size() > 6) {
      throw InvalidParametersException("Address can not have more than 6 lines");
    }
  }
  // Address structure checks -
  return _dao.createCustomer(customer);
}

void
CustomerBusiness::deleteAll() {
  _dao.deleteAll();
}
// Methods -
