/*
 * Copyright © 2017 Vincent Lachenal
 * This work is free. You can redistribute it and/or modify it under the
 * terms of the Do What The Fuck You Want To Public License, Version 2,
 * as published by Sam Hocevar. See the COPYING file for more details.
 */
#include "wsbench/statisticsBusiness.hpp"

#include <sys/utsname.h>

#include "wsbench/errors.hpp"

using wsbench::StatisticsBusiness;
using wsbench::TestSuite;

namespace {

  /*! Server runtime version: compiler (JVM version in Java implementation) */
#if defined(__clang__)
  const std::string RUNTIME_VERSION = "Clang " __clang_version__;
#elif defined(__GNUC__)
  const std::string RUNTIME_VERSION = "GCC " __VERSION__;
#else
  const std::string RUNTIME_VERSION = "unknown";
#endif

  /*! Server runtime vendor (JVM vendor in Java implementation) */
  const std::string RUNTIME_VENDOR = "AnCH Framework";

}

// Constructors +
StatisticsBusiness::StatisticsBusiness(wsbench::StatisticsDAO& dao, wsbench::StatisticsCache& cache, wsbench::Hardware hardware):
  _dao(dao), _cache(cache), _hardware(std::move(hardware)) {
  // Nothing to do
}
// Constructors -

// Methods +
void
StatisticsBusiness::consolidate(TestSuite suite) {
  if(suite.clientCpu.empty() || suite.clientMemory.empty() || suite.clientJvmVersion.empty() || suite.clientJvmVendor.empty()
     || suite.clientOsName.empty() || suite.clientOsVersion.empty()) {
    throw wsbench::InvalidParametersException("Invalid test suite information");
  }
  if(suite.calls.empty()) {
    throw wsbench::InvalidParametersException("No calls to consolidate");
  }

  for(wsbench::Call& call : suite.calls) {
    _cache.mergeCall(call);
  }

  // Gather system informations +
  suite.serverJvmVersion = RUNTIME_VERSION;
  suite.serverJvmVendor = RUNTIME_VENDOR;
  struct utsname name;
  if(::uname(&name) == 0) {
    suite.serverOsName = name.sysname;
    suite.serverOsVersion = name.release;
  } else {
    suite.serverOsName = suite.serverOsVersion = "unknown";
  }
  suite.serverCpu = _hardware.cpu;
  suite.serverMemory = _hardware.memory;
  // Gather system informations -

  _dao.save(suite);
}

void
StatisticsBusiness::purge() {
  _cache.clean();
}
// Methods -
