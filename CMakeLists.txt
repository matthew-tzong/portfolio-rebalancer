cmake_minimum_required(VERSION 3.14)
project(portfolio-rebalancer VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(PkgConfig REQUIRED)
pkg_check_modules(SQLITE3 REQUIRED sqlite3)
pkg_check_modules(CURL REQUIRED libcurl)

include(FetchContent)
FetchContent_Declare(
  json
  GIT_REPOSITORY https://github.com/nlohmann/json.git
  GIT_TAG v3.11.2
)
FetchContent_MakeAvailable(json)

add_library(portfolio_lib
  src/db/schema.cpp
  src/db/repository.cpp
  src/prices/yahoo_price_provider.cpp
  src/portfolio/valuation.cpp
)
target_include_directories(portfolio_lib PUBLIC
  ${CMAKE_CURRENT_SOURCE_DIR}/src
  ${SQLITE3_INCLUDE_DIRS}
  ${CURL_INCLUDE_DIRS}
)
target_link_libraries(portfolio_lib
  ${SQLITE3_LIBRARIES}
  ${CURL_LIBRARIES}
  nlohmann_json::nlohmann_json
)
target_compile_options(portfolio_lib PRIVATE -Wall -Wextra)

add_executable(rebalance src/main.cpp)
target_link_libraries(rebalance portfolio_lib)

# Tests
enable_testing()
add_executable(test_runner
  tests/test_main.cpp
  tests/test_portfolio.cpp
  tests/test_repository.cpp
  tests/test_integration.cpp
  tests/test_prices.cpp
)
target_include_directories(test_runner PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(test_runner portfolio_lib)
add_test(NAME PortfolioTests COMMAND test_runner)
