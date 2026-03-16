# Client core library (UI + networking).
add_library(collab_client_core STATIC
  MainWindow.cpp
  ChatClient.cpp
  dialogs/LoginDialog.cpp
  dialogs/ProfileDialog.cpp
  dialogs/ChangePasswordDialog.cpp
  dialogs/TaskCreateDialog.cpp
  dialogs/TaskDetailDialog.cpp
  dialogs/TaskEditDialog.cpp
  ${PROJECT_INCLUDE_DIR}/client/MainWindow.h
  ${PROJECT_INCLUDE_DIR}/client/ChatClient.h
  ${PROJECT_INCLUDE_DIR}/client/dialogs/LoginDialog.h
  ${PROJECT_INCLUDE_DIR}/client/dialogs/ProfileDialog.h
  ${PROJECT_INCLUDE_DIR}/client/dialogs/ChangePasswordDialog.h
  ${PROJECT_INCLUDE_DIR}/client/dialogs/TaskCreateDialog.h
  ${PROJECT_INCLUDE_DIR}/client/dialogs/TaskDetailDialog.h
  ${PROJECT_INCLUDE_DIR}/client/dialogs/TaskEditDialog.h
  ${PROJECT_INCLUDE_DIR}/shared/Protocol.h
  ${PROJECT_INCLUDE_DIR}/shared/Config.h
  ${PROJECT_INCLUDE_DIR}/shared/Auth.h
  ${PROJECT_INCLUDE_DIR}/server/TlsConfig.h
)

target_include_directories(collab_client_core PUBLIC ${PROJECT_INCLUDE_DIR})
if(QT_VERSION EQUAL 6)
  target_link_libraries(collab_client_core PUBLIC Qt6::Widgets Qt6::Network collab_shared)
else()
  target_link_libraries(collab_client_core PUBLIC Qt5::Widgets Qt5::Network collab_shared)
endif()
