# Collaboration Tool (Qt + C++)

A minimal multi-client collaboration tool with a Qt Widgets client and a Qt-based TCP server. It demonstrates:

- Multi-client real-time messaging
- Task list synchronization and status updates
- Thread-safe logging on the server
- Modular, extensible C++ structure with layered folders
- Admin UI for user management
- Admin-only task create/edit/delete (users are read-only)

## Structure

- `apps/` entrypoints for binaries
- `src/` libraries and modules (split by client/server/shared/admin)
- `include/` public headers (.h)
- `config/` runtime configuration

## Build

```bash
cmake -S . -B build
cmake --build build
```

## Run

Start server:

```bash
./build/apps/server/collab_server
```

Start client (multiple instances):

```bash
./build/apps/client/collab_client
```

Start admin UI:

```bash
./build/apps/admin/collab_admin
```

Default server endpoint is `127.0.0.1:45454` (configured in `config/client.json`).
Admin UI uses `config/admin.json`.
Server port/log path/user database/task database/uploads/TLS are configured in `config/server.json`.

## TLS (Transport Encryption)

TLS is enforced by default. Provide `cert_path` and `key_path` on the server, and `ca_path` on the clients.
If the CA or key/cert are missing, the server/client will refuse to connect.
