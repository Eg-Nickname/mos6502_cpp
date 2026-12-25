add_library(mos6502_cpp
    Computer.cpp
    Cpu.cpp
)

target_include_directories(mos6502_cpp
    PUBLIC
        ${PROJECT_SOURCE_DIR}/include
)

target_link_libraries(mos6502_cpp
    PUBLIC
        project_options
)

# Add executable from source
# add_executable(exec_name main.cpp)

# target_link_libraries(exec_name
#     mos6502_cpp
# )
