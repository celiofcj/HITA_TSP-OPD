cmake_minimum_required(VERSION 4.0)
project(HITA_TSP_OPD)

set(CMAKE_CXX_STANDARD 23)

add_executable(HITA_TSP_OPD
        Program/Searcher.h
        Program/Searcher.cpp
        Program/LazyPropagationSegmentTree.h
        Program/LazyPropagationSegmentTree.cpp
        Program/TSPOPD.h
        Program/TSPOPD.cpp
        Program/Output.h
        Program/Main.cpp
        Program/Main.h
        Program/Define.h
)
