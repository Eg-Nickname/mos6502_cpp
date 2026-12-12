# Building and testing

This template uses CMake and GoogleTest. Run the commands below from the
repository root. They create a `build` directory, configure the project, build
the library and test executable, and run the registered tests.

## Configure and build

```sh
cmake -S . -B build
cmake --build build
```

The build creates the `template_project_library_name` library and the
`unit_tests` test executable. The first configure downloads GoogleTest if it is
not already available locally.

Configuration creates `build/compile_commands.json` with the include paths and
compiler options clangd needs. The `.clangd` file points clangd to this
compilation database. After changing CMake settings, reconfigure with
`cmake -S . -B build`, then restart clangd or reload your editor's C++ language
server.

## Run tests

```sh
ctest --test-dir build --output-on-failure
```

To build only the test executable:

```sh
cmake --build build --target unit_tests
```

