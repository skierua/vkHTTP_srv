cmake_minimum_required(VERSION 3.16)

project(httpSrv LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(SQLite3 REQUIRED)

add_executable(httpSrv  WIN32 MACOSX_BUNDLE
    main.cpp
    RaiiSocket.h HttpResponse.h HttpResponse.cpp HttpReqData.h HttpReqData.cpp
    endpoints.yml
    drivers/drvsqlite3.h drivers/drvsqlite3.cpp
    data/dummy.sqlite
    html/404.html html/500.html html/about.html html/root.html
    README.md
    .gitignore
)

set(RESOURCE_FILES
    endpoints.yml
    html/about.html
    html/404.html
    html/root.html
    html/500.html
    data/dummy.sqlite
)

set_target_properties(httpSrv PROPERTIES
  MACOSX_BUNDLE TRUE
  # MACOSX_FRAMEWORK_IDENTIFIER org.cmake.ExecutableTarget
  RESOURCE "${RESOURCE_FILES}"
  WIN32_EXECUTABLE TRUE
)

target_link_libraries(httpSrv PRIVATE sqlite3)

include(GNUInstallDirs)

install(TARGETS httpSrv
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
