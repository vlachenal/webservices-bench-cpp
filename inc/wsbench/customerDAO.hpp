/*
 * Copyright © 2017 Vincent Lachenal
 * This work is free. You can redistribute it and/or modify it under the
 * terms of the Do What The Fuck You Want To Public License, Version 2,
 * as published by Sam Hocevar. See the COPYING file for more details.
 */
#pragma once

#include <optional>
#include <string>
#include <vector>

#include "wsbench/database.hpp"
#include "wsbench/dto.hpp"

namespace wsbench {

  /*!
   * \brief Customers, addresses and phones DAO
   *
   * \author Vincent Lachenal
   */
  class CustomerDAO {

    // Attributes +
  private:
    /*! Database */
    wsbench::Database& _db;

    /*! Statements executed after every customers have been deleted ( \c ; separated, \c VACUUM for example) */
    std::vector<std::string> _vacuum;
    // Attributes -

    // Constructors +
  public:
    /*!
     * \ref CustomerDAO constructor
     *
     * \param db the database
     * \param vacuum the statements executed after every customers have been deleted ( \c ; separated)
     */
    CustomerDAO(wsbench::Database& db, const std::string& vacuum);
    // Constructors -

    // Methods +
  public:
    /*!
     * Search customers (identifier, first and last names)
     *
     * \param request the search criteria
     *
     * \return the customers
     */
    std::vector<wsbench::Customer> search(const wsbench::SearchRequest& request);

    /*!
     * Customer details with address and phones
     *
     * \param id the customer identifier
     *
     * \return the customer, \c std::nullopt when not found
     */
    std::optional<wsbench::Customer> getDetails(const std::string& id);

    /*!
     * Create customer, its address and its phones in one transaction
     *
     * \param customer the customer
     *
     * \return the new customer identifier
     */
    std::string createCustomer(const wsbench::Customer& customer);

    /*!
     * Delete every customer
     */
    void deleteAll();
    // Methods -

  };

}
