# Server executable entrypoint.
add_executable(collab_server
  main.cpp
)

# Link the server core library.
target_link_libraries(collab_server PRIVATE collab_server_core)
