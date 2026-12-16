# SPDX-License-Identifier: GPL-3.0-or-later
# Build SQLite with the same compiler, SDK and CRT as the host, never a desktop DLL.
function(arara_add_sqlite_source directory)
    if(NOT CMAKE_SYSTEM_NAME STREQUAL "WindowsStore" OR NOT MSVC OR NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
        message(FATAL_ERROR "Arara SQLite source build requires the x64 WindowsStore MSVC toolchain")
    endif()
    if(TARGET SQLite::SQLite3)
        message(FATAL_ERROR "Arara SQLite: existing SQLite target must not be reused")
    endif()
    foreach(file IN ITEMS sqlite3.c sqlite3.h)
        if(NOT EXISTS "${directory}/${file}" OR IS_DIRECTORY "${directory}/${file}")
            message(FATAL_ERROR "Arara SQLite: missing ${directory}/${file}")
        endif()
    endforeach()
    add_library(arara_uwp_sqlite STATIC "${directory}/sqlite3.c")
    target_include_directories(arara_uwp_sqlite PUBLIC "${directory}")
    target_compile_definitions(arara_uwp_sqlite PRIVATE SQLITE_OS_WINRT=1 SQLITE_UWP=1
        SQLITE_OMIT_LOAD_EXTENSION=1 SQLITE_THREADSAFE=1)
    target_link_libraries(arara_uwp_sqlite PUBLIC WindowsApp.lib)
    add_library(SQLite::SQLite3 ALIAS arara_uwp_sqlite)
    # FindSQLite3 still runs in the external core. It must find the same header
    # and existing target, not a desktop library from the system search path.
    set(SQLite3_INCLUDE_DIR "${directory}" PARENT_SCOPE)
    set(SQLite3_LIBRARY arara_uwp_sqlite PARENT_SCOPE)
endfunction()
