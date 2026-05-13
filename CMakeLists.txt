cmake_minimum_required(VERSION 3.20)

project(cpp_oop_assignments LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(hw01_vat_register assignments/01-vat-register/solution.cpp)
add_executable(hw02_date_class assignments/02-date-class/solution.cpp)
add_executable(hw03_versioned_file assignments/03-versioned-file/solution.cpp)
add_executable(hw04_mailbox assignments/04-mailbox/solution.cpp)
add_executable(hw05_audit_log assignments/05-audit-log/solution.cpp)
add_executable(hw06_dns_zone assignments/06-dns-zone/solution.cpp)
add_executable(hw06_dns_zone_v2 assignments/06-dns-zone-v2/solution.cpp)
add_executable(hw07_tensor assignments/07-tensor/solution.cpp)
