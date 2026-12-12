/*
 * Copyright © 2017 Vincent Lachenal
 * This work is free. You can redistribute it and/or modify it under the
 * terms of the Do What The Fuck You Want To Public License, Version 2,
 * as published by Sam Hocevar. See the COPYING file for more details.
 */
#include "wsbench/statisticsCache.hpp"

using wsbench::StatisticsCache;
using wsbench::Call;

// Methods +
void
StatisticsCache::registerCall(Call call) {
  std::string key = call.key();
  std::lock_guard<std::mutex> lock(_mutex);
  _calls.insert_or_assign(std::move(key), std::move(call));
}

void
StatisticsCache::mergeCall(Call& call) const {
  const std::string key = call.key();
  std::lock_guard<std::mutex> lock(_mutex);
  auto iter = _calls.find(key);
  if(iter != _calls.end()) {
    call.serverStart = iter->second.serverStart;
    call.serverEnd = iter->second.serverEnd;
  }
}

void
StatisticsCache::clean() {
  std::lock_guard<std::mutex> lock(_mutex);
  _calls.clear();
}

std::size_t
StatisticsCache::size() const {
  std::lock_guard<std::mutex> lock(_mutex);
  return _calls.size();
}
// Methods -
