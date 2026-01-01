cmake_minimum_required(VERSION 4.1)
project(lambda_interpreter)

set(CMAKE_CXX_STANDARD 20)

add_executable(lambda_interpreter main.cpp
        src/tokenizer.h
        src/parser.h
        src/debruijn.h
        src/interpreter.h)
