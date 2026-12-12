/*
 * Copyright © 2017 Vincent Lachenal
 * This work is free. You can redistribute it and/or modify it under the
 * terms of the Do What The Fuck You Want To Public License, Version 2,
 * as published by Sam Hocevar. See the COPYING file for more details.
 */
#pragma once

#include <charconv>
#include <chrono>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

#include "date/date.hpp"
#include "date/dateTime.hpp"
#include "rest/request.hpp"
#include "wsbench/dto.hpp"
#include "wsbench/errors.hpp"

/*!
 * Request helpers shared by the protocols (internal header)
 */
namespace wsbench::detail {

  /*!
   * Request sequence from \c request_seq header
   *
   * \param request the request
   *
   * \return the request sequence, \c -1 when absent
   *
   * \throw InvalidParametersException invalid header
   */
  inline int32_t
  requestSeq(const anch::rest::Request& request) {
    std::optional<std::string_view> header = request.getHeaders().get("request_seq");
    if(!header) {
      return -1;
    }
    int32_t seq = -1;
    auto [end, error] = std::from_chars(header->data(), header->data() + header->size(), seq);
    if(error != std::errc() || end != header->data() + header->size()) {
      throw wsbench::InvalidParametersException("Invalid request_seq header: " + std::string(*header));
    }
    return seq;
  }

  /*!
   * Optional string query parameter
   *
   * \param request the request
   * \param name the parameter name
   *
   * \return the parameter value
   */
  inline std::optional<std::string>
  stringParam(const anch::rest::Request& request, std::string_view name) {
    std::optional<std::string_view> value = request.getQueryParameter(name);
    if(!value) {
      return std::nullopt;
    }
    return std::string(*value);
  }

  /*!
   * Optional date query parameter ( \c yyyy-MM-dd )
   *
   * \param request the request
   * \param name the parameter name
   *
   * \return the parameter value
   *
   * \throw InvalidParametersException invalid date
   */
  inline std::optional<anch::date::Date>
  dateParam(const anch::rest::Request& request, std::string_view name) {
    std::optional<std::string_view> value = request.getQueryParameter(name);
    if(!value) {
      return std::nullopt;
    }
    try {
      return anch::date::Date::parse(*value);
    } catch(const std::exception&) {
      throw wsbench::InvalidParametersException("Invalid " + std::string(name) + " date: " + std::string(*value));
    }
  }

  /*!
   * Search request from query parameters: \c first_name , \c last_name , \c email , \c birth_date ,
   * \c born_before and \c born_after
   *
   * \param request the request
   *
   * \return the search request
   *
   * \throw InvalidParametersException invalid date
   */
  inline wsbench::SearchRequest
  searchRequest(const anch::rest::Request& request) {
    wsbench::SearchRequest search;
    search.firstName = stringParam(request, "first_name");
    search.lastName = stringParam(request, "last_name");
    search.email = stringParam(request, "email");
    search.birthDate = dateParam(request, "birth_date");
    search.bornBefore = dateParam(request, "born_before");
    search.bornAfter = dateParam(request, "born_after");
    return search;
  }

  /*!
   * Date from Java timestamp (milliseconds since epoch at local midnight, as \c java.util.Date )
   *
   * \param millis the timestamp
   *
   * \return the local date
   */
  inline anch::date::Date
  fromMillis(int64_t millis) {
    return anch::date::DateTime(std::chrono::system_clock::time_point(std::chrono::milliseconds(millis))).date(anch::date::Zone::LOCAL);
  }

  /*!
   * Java timestamp of a date (milliseconds since epoch at local midnight, as \c java.util.Date )
   *
   * \param date the date
   *
   * \return the timestamp
   */
  inline int64_t
  toMillis(const anch::date::Date& date) {
    auto time = static_cast<std::chrono::system_clock::time_point>(date.startOfDay(anch::date::Zone::LOCAL));
    return std::chrono::duration_cast<std::chrono::milliseconds>(time.time_since_epoch()).count();
  }

  /*!
   * Mapper text stored in test suites (Java implementation mappers)
   *
   * \param mapper the mapper name, in any case
   *
   * \return \c manual , \c dozer or \c mapstruct
   */
  inline std::string
  mapperName(std::string_view mapper) {
    std::string name;
    for(char c : mapper) {
      name.push_back(static_cast<char>(c >= 'A' && c <= 'Z' ? c - 'A' + 'a' : c));
    }
    return (name == "dozer" || name == "mapstruct") ? name : std::string("manual");
  }

}
