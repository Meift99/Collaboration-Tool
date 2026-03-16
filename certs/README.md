# Certificates

This project expects TLS certificates in this folder when running with TLS enabled.

Do not commit private keys to source control.

## Required files

- `server.crt` server certificate (public)
- `server.key` server private key (secret)
- `ca.crt` CA certificate used by clients/admins to verify the server

## SAN note

Modern TLS requires SAN (Subject Alternative Name). The included `openssl.cnf` ensures the
certificate is valid for both `localhost` and `127.0.0.1`.

## Example (self-signed, 10 years)

Generate a 10-year self-signed certificate using SAN:

```bash
openssl req -x509 -newkey rsa:2048 -days 3650 -nodes \
  -keyout certs/server.key \
  -out certs/server.crt \
  -config certs/openssl.cnf

cp certs/server.crt certs/ca.crt
```
