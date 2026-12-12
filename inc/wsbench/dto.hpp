/*
 * Copyright © 2017 Vincent Lachenal
 * This work is free. You can redistribute it and/or modify it under the
 * terms of the Do What The Fuck You Want To Public License, Version 2,
 * as published by Sam Hocevar. See the COPYING file for more details.
 */
#pragma once

#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "date/date.hpp"
#include "mapping.hpp"

/*!
 * Data transfer objects shared by every protocol.
 *
 * Their \c anch::Mapping description is used by the RESTful API (JSON) and by the DAO (SQL rows and parameters):
 * JSON keys and SQL columns have the same names.
 */
namespace wsbench {

  /*!
   * \brief Phone type
   */
  enum class PhoneType: int16_t {
    /*! Landline phone */
    LANDLINE = 1,
    /*! Mobile phone */
    MOBILE = 2
  };

  /*!
   * \brief Customer's phone
   */
  struct Phone {
    /*! Phone identifier (UUID) */
    std::optional<std::string> id;
    /*! Phone type */
    PhoneType type = PhoneType::LANDLINE;
    /*! Phone number */
    std::string number;
  };

  /*!
   * \brief Customer's address
   */
  struct Address {
    /*! Address lines (at most 6) */
    std::vector<std::string> lines;
    /*! ZIP code */
    std::string zipCode;
    /*! City */
    std::string city;
    /*! Country */
    std::string country;
  };

  /*!
   * \brief Customer
   */
  struct Customer {
    /*! Customer identifier (UUID) */
    std::optional<std::string> id;
    /*! First name */
    std::string firstName;
    /*! Last name */
    std::string lastName;
    /*! Birth date */
    std::optional<anch::date::Date> birthDate;
    /*! Email address */
    std::optional<std::string> email;
    /*! Address */
    std::optional<wsbench::Address> address;
    /*! Phones */
    std::vector<wsbench::Phone> phones;
  };

  /*!
   * \brief Customers search request: every criterion is optional
   */
  struct SearchRequest {
    /*! First name (SQL \c LIKE pattern) */
    std::optional<std::string> firstName;
    /*! Last name (SQL \c LIKE pattern) */
    std::optional<std::string> lastName;
    /*! Email */
    std::optional<std::string> email;
    /*! Birth date */
    std::optional<anch::date::Date> birthDate;
    /*! Maximum birth date */
    std::optional<anch::date::Date> bornBefore;
    /*! Minimum birth date */
    std::optional<anch::date::Date> bornAfter;
    /*! Customers identifiers (no filter when empty) */
    std::vector<std::string> ids;
  };

  /*!
   * \brief Call statistics (client and server timestamps)
   */
  struct Call {
    /*! Request sequence */
    int32_t seq = -1;
    /*! Protocol */
    std::string protocol;
    /*! Method */
    std::string method;
    /*! Client start timestamp */
    int64_t clientStart = -1;
    /*! Server start timestamp (nanoseconds) */
    int64_t serverStart = -1;
    /*! Server end timestamp (nanoseconds) */
    int64_t serverEnd = -1;
    /*! Client end timestamp */
    int64_t clientEnd = -1;
    /*! Call status */
    bool ok = false;
    /*! Error message */
    std::optional<std::string> errMsg;

    /*!
     * Call key in statistics cache
     *
     * \return \c <protocol>-<method>-<seq>
     */
    std::string key() const;
  };

  /*!
   * \brief Test suite: client and server environments and calls
   */
  struct TestSuite {
    /*! Test suite identifier (UUID) */
    std::string id;
    /*! Client CPU */
    std::string clientCpu;
    /*! Client memory */
    std::string clientMemory;
    /*! Client JVM version */
    std::string clientJvmVersion;
    /*! Client JVM vendor */
    std::string clientJvmVendor;
    /*! Client OS name */
    std::string clientOsName;
    /*! Client OS version */
    std::string clientOsVersion;
    /*! Server CPU */
    std::string serverCpu;
    /*! Server memory */
    std::string serverMemory;
    /*! Server runtime version (JVM version in Java implementation) */
    std::string serverJvmVersion;
    /*! Server runtime vendor (JVM vendor in Java implementation) */
    std::string serverJvmVendor;
    /*! Server OS name */
    std::string serverOsName;
    /*! Server OS version */
    std::string serverOsVersion;
    /*! Protocol */
    std::string protocol;
    /*! Compression */
    std::optional<std::string> compression;
    /*! Number of client threads */
    int32_t nbThreads = 0;
    /*! Comment */
    std::optional<std::string> comment;
    /*! Mapper used on client side ( \c manual , \c dozer , \c mapstruct ) */
    std::string mapper = "manual";
    /*! Calls */
    std::vector<wsbench::Call> calls;
  };

  inline std::string
  Call::key() const {
    return protocol + '-' + method + '-' + std::to_string(seq);
  }

}

// Descriptions (JSON keys and SQL columns) +
template<>
struct anch::ScalarMapping<wsbench::PhoneType> {
  static constexpr std::array values{
    anch::ScalarValue<wsbench::PhoneType>{wsbench::PhoneType::LANDLINE, "LANDLINE"},
    anch::ScalarValue<wsbench::PhoneType>{wsbench::PhoneType::MOBILE, "MOBILE"}
  };
};

template<>
struct anch::Mapping<wsbench::Phone> {
  static void
  registerObject(anch::ObjectMapper<wsbench::Phone> auto& mapper) {
    mapper
      .registerField("id", &wsbench::Phone::id)
      .registerField("type", &wsbench::Phone::type)
      .registerField("number", &wsbench::Phone::number);
  }
};

template<>
struct anch::Mapping<wsbench::Address> {
  static void
  registerObject(anch::ObjectMapper<wsbench::Address> auto& mapper) {
    mapper
      .registerField("lines", &wsbench::Address::lines)
      .registerField("zip_code", &wsbench::Address::zipCode)
      .registerField("city", &wsbench::Address::city)
      .registerField("country", &wsbench::Address::country);
  }
};

template<>
struct anch::Mapping<wsbench::Customer> {
  static void
  registerObject(anch::ObjectMapper<wsbench::Customer> auto& mapper) {
    mapper
      .registerField("id", &wsbench::Customer::id)
      .registerField("first_name", &wsbench::Customer::firstName)
      .registerField("last_name", &wsbench::Customer::lastName)
      .registerField("birth_date", &wsbench::Customer::birthDate)
      .registerField("email", &wsbench::Customer::email)
      .registerField("address", &wsbench::Customer::address)
      .registerField("phones", &wsbench::Customer::phones);
  }
};
// Descriptions -
