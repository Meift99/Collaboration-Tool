# Admin executable entrypoint.
add_executable(collab_admin
  main.cpp
)

target_link_libraries(collab_admin PRIVATE collab_admin_core)
