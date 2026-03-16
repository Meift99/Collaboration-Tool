# Shared include path and common network dependency.
add_library(collab_shared INTERFACE)
target_include_directories(collab_shared INTERFACE ${PROJECT_INCLUDE_DIR})
if(QT_VERSION EQUAL 6)
  target_link_libraries(collab_shared INTERFACE Qt6::Network)
else()
  target_link_libraries(collab_shared INTERFACE Qt5::Network)
endif()
