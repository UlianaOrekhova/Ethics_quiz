cmake_minimum_required(VERSION 3.10)
project(EthicsQuiz CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(MSVC)
    add_compile_options(/utf-8)
endif()

add_executable(ethics_quiz
    main.cpp menu.cpp game.cpp editor.cpp auth.cpp question.cpp
    default_questions.cpp theory.cpp console.cpp fileio.cpp sha256.cpp)
