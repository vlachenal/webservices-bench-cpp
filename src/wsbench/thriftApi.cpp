/*
 * Copyright © 2017 Vincent Lachenal
 * This work is free. You can redistribute it and/or modify it under the
 * terms of the Do What The Fuck You Want To Public License, Version 2,
 * as published by Sam Hocevar. See the COPYING file for more details.
 */
#include <istream>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include <thrift/protocol/TBinaryProtocol.h>
#include <thrift/protocol/TCompactProtocol.h>
#include <thrift/transport/TBufferTransports.h>

#include "CustomerService.h"
#include "StatsService.h"
#include "codec/codec.hpp"
#include "codec/thrift.hpp"
#include "rest/httpException.hpp"
#include "rest/request.hpp"
#include "rest/response.hpp"
#include "wsbench/application.hpp"
#include "requests.hpp"

namespace th = wsbench::thrift;

namespace {

  /*! Protocol in statistics */
  constexpr const char* PROTOCOL = "thrift";

  /*! Maximum request message size */
  constexpr std::size_t MAX_MESSAGE_SIZE = 16 * 1024 * 1024;

  /*!
   * Request sequence of a Thrift request header
   *
   * \param request the request which has a header
   *
   * \return the request sequence, \c -1 when absent
   */
  template<typename R>
  int32_t
  requestSeq(const R& request) {
    return (request.__isset.header && request.header.__isset.requestSeq) ? request.header.requestSeq : -1;
  }

  /*!
   * Customer service error
   *
   * \param code the error code
   * \param message the error message
   *
   * \return the error
   */
  th::CustomerException
  customerError(th::ErrorCode::type code, const std::string& message) {
    th::CustomerException error;
    error.__set_code(code);
    error.__set_message(message);
    return error;
  }

  /*!
   * \brief Thrift customer service
   */
  class CustomerHandler: public th::CustomerServiceIf {

    // Attributes +
  private:
    /*! Application */
    wsbench::Application& _app;
    // Attributes -

    // Constructors +
  public:
    explicit CustomerHandler(wsbench::Application& app): _app(app) {
      // Nothing to do
    }
    // Constructors -

    // Methods +
  public:
    void
    listCustomers(std::vector<th::Customer>& result, const th::ListAllRequest& request) override {
      wsbench::CallTracker call(_app.cache(), requestSeq(request), PROTOCOL, "list");
      // As Java implementation: empty strings and 0 timestamps are absent criteria
      wsbench::SearchRequest search;
      if(!request.firstName.empty()) {
	search.firstName = request.firstName;
      }
      if(!request.lastName.empty()) {
	search.lastName = request.lastName;
      }
      if(!request.email.empty()) {
	search.email = request.email;
      }
      if(request.birthDate != 0) {
	search.birthDate = wsbench::detail::fromMillis(request.birthDate);
      }
      if(request.bornBefore != 0) {
	search.bornBefore = wsbench::detail::fromMillis(request.bornBefore);
      }
      if(request.bornAfter != 0) {
	search.bornAfter = wsbench::detail::fromMillis(request.bornAfter);
      }
      search.ids = request.ids;
      execute([&]() {
	std::vector<wsbench::Customer> customers = _app.customers().search(search);
	// Generated structures have no noexcept move constructor: growth would copy every customer
	result.reserve(customers.size());
	for(wsbench::Customer& customer : customers) {
	  toThrift(std::move(customer), result.emplace_back());
	}
      });
    }

    void
    get(th::Customer& result, const th::GetRequest& request) override {
      wsbench::CallTracker call(_app.cache(), requestSeq(request), PROTOCOL, "get");
      execute([&]() {
	toThrift(_app.customers().getDetails(request.id), result);
      });
    }

    void
    create(std::string& result, const th::CreateRequest& request) override {
      wsbench::CallTracker call(_app.cache(), requestSeq(request), PROTOCOL, "create");
      if(!request.__isset.customer) {
	throw customerError(th::ErrorCode::PARAMETER, "Customer is null");
      }
      execute([&]() {
	result = _app.customers().create(fromThrift(request.customer));
      });
    }

    void
    deleteAll() override {
      execute([&]() {
	_app.customers().deleteAll();
      });
    }

  private:
    /*!
     * Execute business function and convert errors into \c CustomerException
     *
     * \param func the function
     */
    template<typename F>
    static void
    execute(F&& func) {
      try {
	func();
      } catch(const wsbench::InvalidParametersException& error) {
	throw customerError(th::ErrorCode::PARAMETER, error.what());
      } catch(const wsbench::NotFoundException& error) {
	throw customerError(th::ErrorCode::NOT_FOUND, error.what());
      } catch(const std::exception& error) {
	throw customerError(th::ErrorCode::SERVER, error.what());
      }
    }

    /*!
     * Convert customer to Thrift
     *
     * \param dto the customer
     * \param customer the Thrift customer to fill
     */
    static void
    toThrift(wsbench::Customer&& dto, th::Customer& customer) {
      if(dto.id) {
	customer.__set_id(std::move(*dto.id));
      }
      customer.__set_firstName(std::move(dto.firstName));
      customer.__set_lastName(std::move(dto.lastName));
      if(dto.birthDate) {
	customer.__set_birthDate(wsbench::detail::toMillis(*dto.birthDate));
      }
      if(dto.email) {
	customer.__set_email(std::move(*dto.email));
      }
      if(dto.address) {
	th::Address address;
	address.__set_lines(std::move(dto.address->lines));
	address.__set_zipCode(std::move(dto.address->zipCode));
	address.__set_city(std::move(dto.address->city));
	address.__set_country(std::move(dto.address->country));
	customer.__set_address(std::move(address));
      }
      if(!dto.phones.empty()) {
	std::vector<th::Phone> phones;
	phones.reserve(dto.phones.size());
	for(wsbench::Phone& phone : dto.phones) {
	  th::Phone& thPhone = phones.emplace_back();
	  thPhone.__set_type(phone.type == wsbench::PhoneType::MOBILE ? th::PhoneType::MOBILE : th::PhoneType::LANDLINE);
	  thPhone.__set_number(std::move(phone.number));
	}
	customer.__set_phones(std::move(phones));
      }
    }

    /*!
     * Convert Thrift customer
     *
     * \param customer the Thrift customer
     *
     * \return the customer
     */
    static wsbench::Customer
    fromThrift(const th::Customer& customer) {
      wsbench::Customer dto;
      dto.firstName = customer.firstName;
      dto.lastName = customer.lastName;
      if(customer.__isset.birthDate) {
	dto.birthDate = wsbench::detail::fromMillis(customer.birthDate);
      }
      if(customer.__isset.email) {
	dto.email = customer.email;
      }
      // C++ clients always write default requiredness fields: an empty address is an absent address
      const th::Address& addr = customer.address;
      if(customer.__isset.address && !(addr.lines.empty() && addr.zipCode.empty() && addr.city.empty() && addr.country.empty())) {
	wsbench::Address& address = dto.address.emplace();
	address.lines = customer.address.lines;
	address.zipCode = customer.address.zipCode;
	address.city = customer.address.city;
	address.country = customer.address.country;
      }
      for(const th::Phone& phone : customer.phones) {
	wsbench::Phone& dtoPhone = dto.phones.emplace_back();
	dtoPhone.type = phone.type == th::PhoneType::MOBILE ? wsbench::PhoneType::MOBILE : wsbench::PhoneType::LANDLINE;
	dtoPhone.number = phone.number;
      }
      return dto;
    }
    // Methods -

  };

  /*!
   * \brief Thrift statistics service
   */
  class StatsHandler: public th::StatsServiceIf {

    // Attributes +
  private:
    /*! Application */
    wsbench::Application& _app;
    // Attributes -

    // Constructors +
  public:
    explicit StatsHandler(wsbench::Application& app): _app(app) {
      // Nothing to do
    }
    // Constructors -

    // Methods +
  public:
    void
    consolidate(const th::TestSuite& test) override {
      wsbench::TestSuite suite;
      suite.clientCpu = test.cpu;
      suite.clientMemory = test.memory;
      suite.clientJvmVersion = test.jvm;
      suite.clientJvmVendor = test.vendor;
      suite.clientOsName = test.osFamily;
      suite.clientOsVersion = test.osVersion;
      suite.nbThreads = test.nbThread;
      if(test.__isset.compression) {
	suite.compression = test.compression;
      }
      suite.protocol = (test.__isset.protocol && !test.protocol.empty()) ? test.protocol : PROTOCOL;
      if(test.__isset.comment) {
	suite.comment = test.comment;
      }
      suite.mapper = "manual";
      if(test.__isset.mapper) {
	if(test.mapper == th::Mapper::DOZER) {
	  suite.mapper = "dozer";
	} else if(test.mapper == th::Mapper::MAPSTRUCT) {
	  suite.mapper = "mapstruct";
	}
      }
      suite.calls.reserve(test.calls.size());
      for(const th::ClientCall& call : test.calls) {
	wsbench::Call& dto = suite.calls.emplace_back();
	dto.seq = call.requestSeq;
	dto.protocol = call.protocol.empty() ? PROTOCOL : call.protocol;
	dto.method = call.method;
	dto.clientStart = call.clientStart;
	dto.clientEnd = call.clientEnd;
	dto.ok = call.ok;
	if(call.__isset.errMsg) {
	  dto.errMsg = call.errMsg;
	}
      }
      try {
	_app.statistics().consolidate(std::move(suite));
      } catch(const std::exception& error) {
	th::StatsException exc;
	exc.__set_message(error.what());
	throw exc;
      }
    }

    void
    purge() override {
      _app.statistics().purge();
    }
    // Methods -

  };

  /*!
   * Install Thrift processor in API as Thrift \c THttpServer : protocol is chosen with request content type.
   * Unlike \c anch::rest::installThrift , \c application/x-thrift (sent by Java \c THttpClient whatever its
   * protocol is) can be the compact protocol (as Java implementation server).
   *
   * \param api the API
   * \param path the path
   * \param processor the Thrift processor
   * \param defaultProtocol the protocol of \c application/x-thrift
   */
  void
  installProcessor(anch::rest::Api& api, std::string_view path, std::shared_ptr<apache::thrift::TProcessor> processor,
		   anch::codec::ThriftProtocol defaultProtocol) {
    api.post(path, [processor = std::move(processor), defaultProtocol](const anch::rest::Request& request, std::istream& body) {
      std::optional<anch::codec::MediaType> type = request.getContentType();
      std::optional<anch::codec::ThriftProtocol> protocol;
      if(type) {
	protocol = type->essence() == "application/x-thrift" ? defaultProtocol : anch::codec::thriftProtocolOf(*type);
      }
      if(!protocol) {
	throw anch::rest::HttpException(anch::rest::Status::UNSUPPORTED_MEDIA_TYPE);
      }
      std::string content = anch::codec::readContent(body, MAX_MESSAGE_SIZE);
      auto input = std::make_shared<apache::thrift::transport::TMemoryBuffer>(reinterpret_cast<uint8_t*>(content.data()),
									      static_cast<uint32_t>(content.size()),
									      apache::thrift::transport::TMemoryBuffer::OBSERVE);
      auto output = std::make_shared<apache::thrift::transport::TMemoryBuffer>();
      try {
	if(!processor->process(anch::codec::thriftProtocol(*protocol, input), anch::codec::thriftProtocol(*protocol, output), nullptr)) {
	  throw anch::rest::HttpException(anch::rest::Status::BAD_REQUEST, "Invalid Thrift message");
	}
      } catch(const apache::thrift::TException& error) {
	throw anch::rest::HttpException(anch::rest::Status::BAD_REQUEST, std::string("Invalid Thrift message: ") + error.what());
      }
      return anch::rest::Response(anch::rest::Status::OK).contentType(type->essence()).body(output->getBufferAsString());
    });
  }

  /*!
   * Install Thrift services with processors instantiated on protocol \c P : \c anch::codec::thriftProtocol reads and
   * writes messages in memory with this concrete type, the processors (code generated with \c templates option) find
   * it and call it without virtual call per value ; messages of the other protocol go through \c TProtocol .
   *
   * \tparam P the protocol of \c anch::codec::thriftProtocol on \c TMemoryBuffer
   *
   * \param api the API
   * \param app the application
   * \param defaultProtocol the protocol of \c application/x-thrift
   */
  template<typename P>
  void
  installProcessors(anch::rest::Api& api, wsbench::Application& app, anch::codec::ThriftProtocol defaultProtocol) {
    installProcessor(api, "/thrift/customer", std::make_shared<th::CustomerServiceProcessorT<P>>(std::make_shared<CustomerHandler>(app)),
		     defaultProtocol);
    installProcessor(api, "/thrift/statistics", std::make_shared<th::StatsServiceProcessorT<P>>(std::make_shared<StatsHandler>(app)),
		     defaultProtocol);
  }

}

void
wsbench::installThrift(anch::rest::Api& api, wsbench::Application& app, bool compact) {
  using apache::thrift::transport::TMemoryBuffer;
  if(compact) {
    installProcessors<apache::thrift::protocol::TCompactProtocolT<TMemoryBuffer>>(api, app, anch::codec::ThriftProtocol::COMPACT);
  } else {
    installProcessors<apache::thrift::protocol::TBinaryProtocolT<TMemoryBuffer>>(api, app, anch::codec::ThriftProtocol::BINARY);
  }
}
