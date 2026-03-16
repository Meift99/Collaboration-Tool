# Client executable entrypoint.
add_executable(collab_client
  main.cpp
)

# Link the client core library.
target_link_libraries(collab_client PRIVATE collab_client_core)
