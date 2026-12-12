/*
 * Copyright © 2017 Vincent Lachenal
 * This work is free. You can redistribute it and/or modify it under the
 * terms of the Do What The Fuck You Want To Public License, Version 2,
 * as published by Sam Hocevar. See the COPYING file for more details.
 */
#pragma once

#include <string>
#include <vector>

#include "wsbench/customerDAO.hpp"
#include "wsbench/dto.hpp"

namespace wsbench {

  /*!
   * \brief Customer business: checks and DAO calls
   *
   * \author Vincent Lachenal
   */
  class CustomerBusiness {

    // Attributes +
  private:
    /*! Customer DAO */
    wsbench::CustomerDAO& _dao;
    // Attributes -

    // Constructors +
  public:
    /*!
     * \ref CustomerBusiness constructor
     *
     * \param dao the customer DAO
     */
    explicit CustomerBusiness(wsbench::CustomerDAO& dao);
    // Constructors -

    // Methods +
  public:
    /*!
     * Search customers
     *
     * \param request the search criteria
     *
     * \return the customers
     *
     * \throw InvalidParametersException invalid customer identifier in criteria
     */
    std::vector<wsbench::Customer> search(const wsbench::SearchRequest& request);

    /*!
     * Customer details
     *
     * \param id the customer identifier
     *
     * \return the customer
     *
     * \throw InvalidParametersException the identifier is not an UUID
     * \throw NotFoundException customer has not been found
     */
    wsbench::Customer getDetails(const std::string& id);

    /*!
     * Create customer
     *
     * \param customer the customer
     *
     * \return the new customer's identifier
     *
     * \throw InvalidParametersException missing field
     */
    std::string create(const wsbench::Customer& customer);

    /*!
     * Delete every customer
     */
    void deleteAll();

    /*!
     * Check UUID format
     *
     * \param id the identifier
     *
     * \throw InvalidParametersException the identifier is not an UUID
     */
    static void checkUUID(const std::string& id);
    // Methods -

  };

}
