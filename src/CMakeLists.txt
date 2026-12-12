add_library(project_name
    type_mapper.cpp
)


target_include_directories(project_name
    PUBLIC
        ${PROJECT_SOURCE_DIR}/include
)

target_link_libraries(project_name
    PUBLIC
        project_options
)

# Add executable from source
# add_executable(exec_name main.cpp)

# target_link_libraries(exec_name
#     project_name
# )
