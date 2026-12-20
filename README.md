# webservices-bench-cpp

C++ implementation of [webservices-bench](https://github.com/vlachenal/webservices-bench) server with
[AnCH framework](https://github.com/vlachenal/anch-framework), to be called by
[webservices-bench-client](https://github.com/vlachenal/webservices-bench-client).

## Services

The same customer and statistics services as the Java implementation, with the same paths, headers and messages:

| Protocol                  | Customer service                                           | Statistics service                 |
|---------------------------|------------------------------------------------------------|------------------------------------|
| RESTful (JSON)            | `GET/POST/DELETE /rest/customer`, `GET /rest/customer/{id}` | `PUT/DELETE /rest/stats`           |
| Protocol Buffers (REST)   | `GET/POST/DELETE /protobuf/customer`, `GET /protobuf/customer/{id}` | `PUT/DELETE /protobuf/stats` |
| Thrift (HTTP)             | `POST /thrift/customer`                                    | `POST /thrift/statistics`          |

`request_seq` header (or Thrift request header) enables server side call statistics, consolidated with client
statistics by `PUT .../stats` and saved in database.

Differences with the Java implementation:
- one mapping implementation (the `mapper` header is accepted and the test suite mapper is saved, but Dozer and
  MapStruct are Java libraries) ;
- no HATEOAS (Spring HATEOAS) and no SOAP (not supported by AnCH framework) ;
- SQLite database instead of HSQLDB (the database file and its tables are created at startup), PostgreSQL and
  MySQL/MariaDB with the tables of webservices-bench scripts (see [Databases](#databases)) ;
- `application/x-thrift` content type is Thrift compact protocol, as Java server and `THttpClient` client
  (`thrift-compact` setting) ;
- Thrift code is generated with the `templates` option: processors are instantiated on the protocols that
  anch-codec-thrift creates in memory (`anch::codec::ThriftConcreteProtocol`: `TCompactProtocolT<TMemoryBuffer>`,
  `TBinaryProtocolT<TMemoryBuffer>`) and call them without virtual call per value ;
- the customers search reserves its list with the number of rows of the result when the database driver knows it
  (PostgreSQL) ;
- server runtime in test suites is the compiler (`server_jvm_version`) and `AnCH Framework` (`server_jvm_vendor`).

## Layout

| Path                         | Content                                                                          |
|------------------------------|----------------------------------------------------------------------------------|
| `inc/wsbench/dto.hpp`        | data transfer objects and their `anch::Mapping` description (JSON)               |
| `inc/wsbench`, `src/wsbench` | database, DAO, business, statistics cache, application and protocol endpoints   |
| `src/nginx.cpp`              | nginx application entry point (`libwsbench-nginx.so`)                           |
| `thrift/`, `protobuf/`       | IDL copied from webservices-bench (code generated at build time)                 |
| `conf/wsbench.ini`           | configuration example (SQLite)                                                   |
| `conf/wsbench-postgresql.ini`, `conf/wsbench-mysql.ini` | PostgreSQL and MySQL/MariaDB configuration examples   |
| `nginx/nginx.conf`           | nginx configuration example                                                      |
| `test/`                      | unit tests (anch-ut) of every endpoint through `anch::rest::Api::handle`        |

## Build

Prerequisites: GCC 13+ or Clang, CMake 3.25+, Thrift (compiler and library), Boost headers, Protobuf, SQLite3 and
AnCH framework installed with REST (nginx, Thrift, Protocol Buffers) and SQLite3 support (PostgreSQL and MySQL
drivers to use these databases). The version after 0.4.0
(`master`, since [anch-framework#86](https://github.com/vlachenal/anch-framework/pull/86)) is required: it installs
the nginx module C ABI header, its SQLite3 driver creates the database file and waits for locks (`busy-timeout`), its
result sets give their number of rows (`ResultSet::rowCount`) and anch-codec-thrift names the protocols it creates
(`ThriftConcreteProtocol`):

```sh
# AnCH framework
cmake -S anch-framework -B anch-build -G Ninja -DCMAKE_BUILD_TYPE=Release -DANCH_BUILD_TESTS=OFF -DCMAKE_INSTALL_PREFIX=$HOME/anch
cmake --build anch-build && cmake --install anch-build

# webservices-bench-cpp
cmake -S . -B build -G Ninja -DCMAKE_PREFIX_PATH=$HOME/anch
cmake --build build
ctest --test-dir build
```

## Run with nginx

The service is served by the anch-rest nginx module, built with nginx (installed by AnCH framework in
`share/anch/nginx-module`):

```sh
cd nginx-1.30.6
./configure --with-threads --with-compat --add-dynamic-module=$HOME/anch/share/anch/nginx-module
make && make install
```

Then use `nginx/nginx.conf` (replace its `@...@` placeholders) and `conf/wsbench.ini`:
- `worker_processes 1`: server call statistics are kept in worker memory until consolidation, requests are
  executed concurrently by the nginx thread pool ;
- `underscores_in_headers on`: nginx ignores `request_seq` header otherwise ;
- the second `anch_rest_app` argument is the configuration file. Database file is relative to nginx working
  directory unless it is absolute (`anch::sql.wsbench.database`): nginx removes environment variables from worker
  processes (use the `env` directive to keep `WSBENCH_DB`, `WSBENCH_CPU` and `WSBENCH_MEMORY`).

## Databases

The database is chosen by the configuration file given to `anch_rest_app` (`anch::sql.wsbench.driver`):

| Database      | Configuration                 | Tables                                                                     |
|---------------|-------------------------------|----------------------------------------------------------------------------|
| SQLite        | `conf/wsbench.ini`            | created at startup                                                         |
| PostgreSQL    | `conf/wsbench-postgresql.ini` | webservices-bench `sql/customer.sql` script (`uuid-ossp` extension)        |
| MySQL/MariaDB | `conf/wsbench-mysql.ini`      | webservices-bench `sql/customer-mysql.sql` script                          |

PostgreSQL and MySQL/MariaDB configurations use the database and the account of the Java implementation
(`apibenchmark`), which can be changed with `WSBENCH_DB_HOST`, `WSBENCH_DB_PORT`, `WSBENCH_DB`, `WSBENCH_DB_USER` and
`WSBENCH_DB_PASSWORD` environment variables. Their vacuum statements are the Java implementation ones, except for
MySQL: `OPTIMIZE TABLE` returns rows, tables are rebuilt with `ALTER TABLE ... FORCE` (as `OPTIMIZE TABLE` on
InnoDB).

## Results

The comparison with the Java implementation on PostgreSQL (throughput, call durations, CPU and memory of servers,
clients and PostgreSQL) is published in webservices-bench:
[results-java-vs-cpp.md](https://github.com/vlachenal/webservices-bench/blob/master/results-java-vs-cpp.md).

## License

[WTFPL](COPYING).
