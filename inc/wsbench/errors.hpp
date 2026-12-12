/*
 * Copyright © 2017 Vincent Lachenal
 * This work is free. You can redistribute it and/or modify it under the
 * terms of the Do What The Fuck You Want To Public License, Version 2,
 * as published by Sam Hocevar. See the COPYING file for more details.
 */
#pragma once

#include <stdexcept>
#include <string>

namespace wsbench {

  /*!
   * \brief Missing or invalid parameter (RESTful: \c 400 , Thrift: \c PARAMETER )
   */
  class InvalidParametersException: public std::invalid_argument {
  public:
    using std::invalid_argument::invalid_argument;
  };

  /*!
   * \brief Resource not found (RESTful: \c 404 , Thrift: \c NOT_FOUND )
   */
  class NotFoundException: public std::runtime_error {
  public:
    using std::runtime_error::runtime_error;
  };

}
