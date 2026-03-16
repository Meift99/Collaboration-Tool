# Server core library (network + tasks + logging).
add_library(collab_server_core STATIC
  Server.cpp
  ClientSession.cpp
  TaskStore.cpp
  ChatFileStore.cpp
  Logger.cpp
  UserStore.cpp
  ${PROJECT_INCLUDE_DIR}/server/Server.h
  ${PROJECT_INCLUDE_DIR}/server/ClientSession.h
  ${PROJECT_INCLUDE_DIR}/server/TaskStore.h
  ${PROJECT_INCLUDE_DIR}/server/ChatFileStore.h
  ${PROJECT_INCLUDE_DIR}/server/Logger.h
  ${PROJECT_INCLUDE_DIR}/server/UserStore.h
  ${PROJECT_INCLUDE_DIR}/shared/Protocol.h
  ${PROJECT_INCLUDE_DIR}/shared/Config.h
  ${PROJECT_INCLUDE_DIR}/shared/Auth.h
  ${PROJECT_INCLUDE_DIR}/server/TlsConfig.h
)

# Export headers and shared dependencies.
target_include_directories(collab_server_core PUBLIC ${PROJECT_INCLUDE_DIR})
if(QT_VERSION EQUAL 6)
  target_link_libraries(collab_server_core PUBLIC collab_shared Qt6::Sql)
else()
  target_link_libraries(collab_server_core PUBLIC collab_shared Qt5::Sql)
endif()
