/*
 * Copyright © 2017 Vincent Lachenal
 * This work is free. You can redistribute it and/or modify it under the
 * terms of the Do What The Fuck You Want To Public License, Version 2,
 * as published by Sam Hocevar. See the COPYING file for more details.
 */
#pragma once

#include <chrono>
#include <cstdint>
#include <mutex>
#include <string>
#include <unordered_map>

#include "wsbench/dto.hpp"

namespace wsbench {

  /*!
   * \brief Server side calls statistics (in memory, until consolidation)
   *
   * \author Vincent Lachenal
   */
  class StatisticsCache {

    // Attributes +
  private:
    /*! Calls by key ( \ref Call::key ) */
    std::unordered_map<std::string, wsbench::Call> _calls;

    /*! Calls mutex */
    mutable std::mutex _mutex;
    // Attributes -

    // Methods +
  public:
    /*!
     * Register server call
     *
     * \param call the call
     */
    void registerCall(wsbench::Call call);

    /*!
     * Merge client call with server timestamps (when the server call has been registered)
     *
     * \param call the client call
     */
    void mergeCall(wsbench::Call& call) const;

    /*!
     * Remove every call
     */
    void clean();

    /*!
     * Number of calls
     *
     * \return the number of calls
     */
    std::size_t size() const;

    /*!
     * Server timestamp: \c std::chrono::steady_clock nanoseconds (as Java \c System.nanoTime() )
     *
     * \return the timestamp
     */
    static int64_t now() noexcept;
    // Methods -

  };

  /*!
   * \brief Server call tracker: the call is registered when the tracker is destroyed, errors included.\n
   * Nothing is registered when the request sequence is \c -1 (no statistics requested by the client).
   *
   * \author Vincent Lachenal
   */
  class CallTracker {

    // Attributes +
  private:
    /*! Statistics cache */
    wsbench::StatisticsCache& _cache;

    /*! Call */
    wsbench::Call _call;
    // Attributes -

    // Constructors +
  public:
    /*!
     * \ref CallTracker constructor: call start
     *
     * \param cache the statistics cache
     * \param requestSeq the request sequence
     * \param protocol the protocol
     * \param method the method
     */
    CallTracker(wsbench::StatisticsCache& cache, int32_t requestSeq, const char* protocol, const char* method);

    CallTracker(const CallTracker&) = delete;
    // Constructors -

    // Destructor +
    /*!
     * \ref CallTracker destructor: call end
     */
    ~CallTracker() noexcept;
    // Destructor -

  };

}

// Inline implementations +
inline int64_t
wsbench::StatisticsCache::now() noexcept {
  return std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
}

inline
wsbench::CallTracker::CallTracker(wsbench::StatisticsCache& cache, int32_t requestSeq, const char* protocol, const char* method):
  _cache(cache), _call() {
  if(requestSeq != -1) {
    _call.serverStart = wsbench::StatisticsCache::now();
    _call.seq = requestSeq;
    _call.protocol = protocol;
    _call.method = method;
  }
}

inline
wsbench::CallTracker::~CallTracker() noexcept {
  if(_call.seq != -1) {
    _call.serverEnd = wsbench::StatisticsCache::now();
    try {
      _cache.registerCall(std::move(_call));
    } catch(...) {
      // Statistics are lost (out of memory)
    }
  }
}
// Inline implementations -
