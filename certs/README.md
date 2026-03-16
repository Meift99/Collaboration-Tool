# 证书说明（中文）

当启用 TLS 时，本项目需要在此目录中准备证书文件。

请不要将私钥提交到版本库。

## 必需文件

- `server.crt` 服务器证书（公开）
- `server.key` 服务器私钥（保密）
- `ca.crt` 客户端/管理端用来校验服务器证书的 CA

## SAN 说明

现代 TLS 需要 SAN (Subject Alternative Name)。本项目提供的 `openssl.cnf` 会让证书同时
支持 `localhost` 与 `127.0.0.1`。

## 示例（10 年自签证书）

生成 10 年有效期的自签证书：

```bash
openssl req -x509 -newkey rsa:2048 -days 3650 -nodes \
  -keyout certs/server.key \
  -out certs/server.crt \
  -config certs/openssl.cnf

cp certs/server.crt certs/ca.crt
```


---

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
