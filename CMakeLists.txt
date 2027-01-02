cmake_minimum_required(VERSION 3.16)

project(IWallet LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(PostgreSQL REQUIRED)

add_executable(iwallet
    src/main.cpp
    src/User.cpp
    src/Category.cpp
    src/Transaction.cpp
    src/Budget.cpp
    src/Database.cpp
    src/Input.cpp
)

target_include_directories(iwallet PRIVATE include)

target_link_libraries(iwallet PRIVATE PostgreSQL::PostgreSQL)

enable_testing()

add_executable(money_test
    tests/MoneyTest.cpp
    src/Input.cpp
)

target_include_directories(money_test PRIVATE include)

add_test(NAME MoneyValidation COMMAND money_test)

# Date validation test

add_executable(date_test
    tests/DateTest.cpp
    src/Input.cpp
)

target_include_directories(date_test PRIVATE include)

add_test(NAME DateValidation COMMAND date_test)