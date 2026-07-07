add_library(util coordinate.cpp zobrist.cpp)
target_compile_options(util PRIVATE ${MY_COMPILE_OPTIONS})

add_library(model board.cpp moveGen.cpp move.cpp tt.cpp)
target_compile_options(model PRIVATE ${MY_COMPILE_OPTIONS})
target_link_libraries(model
    PUBLIC util)

add_library(view viewmodel.cpp button.cpp)
target_compile_options(view PRIVATE ${MY_COMPILE_OPTIONS})
target_link_libraries(view 
    PRIVATE sfml-graphics 
    PUBLIC model 
    PRIVATE chessbot
)

add_library(chessbot chessbot.cpp)
target_compile_options(chessbot PRIVATE ${MY_COMPILE_OPTIONS})
target_link_libraries(chessbot PRIVATE model)

install(TARGETS util model view chessbot DESTINATION lib)

include_directories(${CMAKE_SOURCE_DIR}/include)
