# Admin core library (admin UI + networking).
add_library(collab_admin_core STATIC
  AdminClient.cpp
  AdminWindow.cpp
  AdminLoginDialog.cpp
  AdminChangePasswordDialog.cpp
  AdminProfileDialog.cpp
  ${PROJECT_INCLUDE_DIR}/admin/AdminClient.h
  ${PROJECT_INCLUDE_DIR}/admin/AdminWindow.h
  ${PROJECT_INCLUDE_DIR}/admin/AdminLoginDialog.h
  ${PROJECT_INCLUDE_DIR}/admin/AdminChangePasswordDialog.h
  ${PROJECT_INCLUDE_DIR}/admin/AdminProfileDialog.h
  ${PROJECT_INCLUDE_DIR}/shared/Protocol.h
  ${PROJECT_INCLUDE_DIR}/shared/Config.h
  ${PROJECT_INCLUDE_DIR}/shared/Auth.h
  ${PROJECT_INCLUDE_DIR}/server/TlsConfig.h
)

target_include_directories(collab_admin_core PUBLIC ${PROJECT_INCLUDE_DIR})
if(QT_VERSION EQUAL 6)
  target_link_libraries(collab_admin_core PUBLIC Qt6::Widgets Qt6::Network collab_shared)
else()
  target_link_libraries(collab_admin_core PUBLIC Qt5::Widgets Qt5::Network collab_shared)
endif()
