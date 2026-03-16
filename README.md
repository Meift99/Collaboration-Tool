# Collaboration Tool (Qt + C++)

--- 

## 中文说明

### 项目简介
这是一个桌面协作系统示例，包含客户端、管理员端与服务器三部分。系统支持多用户实时聊天与任务协作，并具备权限控制、TLS 加密传输、日志记录、数据库持久化等功能，可作为可上线项目的基础框架。

### 主要功能
1. 多客户端实时聊天  
   - 多用户同时在线  
   - 聊天消息实时广播  
   - 支持发送图片与文件  
   - 图片支持预览、文件支持下载  
   - 消息带时间戳（精确到分钟，跨天显示完整日期）

2. 任务管理（管理员可编辑，普通用户只读）  
   - 新建/编辑/删除任务（仅管理员）  
   - 任务字段：标题、详情、状态（todo/inprogress/done）、优先级（1-5）  
   - 任务附件：图片与文件上传、下载  
   - 任务列表排序：inprogress → todo → done，同组按优先级降序  
   - done 状态且 7 天未更新的任务自动隐藏  
   - 所有任务数据持久化到数据库

3. 用户与权限体系  
   - 登录与会话控制  
   - 强制首次登录修改密码  
   - 密码强度校验：8-16 位，必须包含大小写字母与数字  
   - 管理员可创建新用户、禁用/启用用户  

4. 管理员界面  
   - 管理员登录  
   - 用户管理（创建、启用/禁用、查看列表）  
   - 管理员个人资料（仅修改密码）

5. 传输安全  
   - 全链路 TLS 加密  
   - 客户端校验服务器证书  
   - 证书不写入仓库，使用本地 `certs/` 目录

6. 服务器日志  
   - 连接/断开、消息、任务操作均写入日志  
   - 日志路径可配置

### 技术架构与实现
1. 编程语言  
   - C++17

2. GUI  
   - Qt Widgets 实现客户端与管理员端界面

3. 网络  
   - 多客户端 TCP 服务器  
   - 客户端/服务器通过 JSON 行协议通讯  
   - 每个客户端使用独立线程处理连接

4. 并发与线程安全  
   - 服务器端每个连接单独线程  
   - 共享资源使用互斥锁保护  
   - 日志写入线程安全

5. 数据存储  
   - SQLite 用户库：`data/users.db`  
   - SQLite 任务库：`data/tasks.db`  
   - 任务文件与聊天附件存储：`data/uploads/`

6. 模块化结构  
   - `apps/` 可执行入口  
   - `src/` 具体实现（client/server/admin/shared）  
   - `include/` 头文件  
   - `config/` 运行时配置

### 默认账号与首次启动
- 默认管理员账号：`admin`
- 默认密码：`11111111`
- 首次登录强制修改密码

#### 第一次启动说明（详细）
第一次启动时如果 `data/` 目录或数据库文件不存在，程序会自动完成以下步骤：
1. 创建 `data/` 目录（如果不存在）
2. 创建 `data/users.db`（用户库）与 `data/tasks.db`（任务库）
3. 自动创建所需的数据库表结构  
   - 用户表 `users`  
   - 任务表 `tasks`  
   - 任务附件表 `task_files`  
   - 聊天附件表 `chat_files`
4. 自动创建默认管理员账号  
   - 账号：`admin`  
   - 密码：`11111111`  
   - 登录后强制修改密码
5. 创建文件上传目录 `data/uploads/`（用于保存任务附件与聊天附件）

你不需要手动初始化数据库。

### 构建与运行
```bash
cmake -S . -B build
cmake --build build
```

启动服务端：
```bash
./build/apps/server/collab_server
```

启动客户端（可多开）：
```bash
./build/apps/client/collab_client
```

启动管理员端：
```bash
./build/apps/admin/collab_admin
```

### 配置文件
- `config/server.json`  
  包含端口、日志路径、用户库路径、任务库路径、上传目录、TLS 证书路径等
- `config/client.json`  
  包含服务器地址、端口、CA 证书路径
- `config/admin.json`  
  管理员端连接配置

### TLS 证书说明
本项目启用 TLS。你需要在本地 `certs/` 目录准备证书：  
- `server.crt`  
- `server.key`  
- `ca.crt`  
证书文件不会被提交到 GitHub。

#### 证书生成指引（10 年自签）
如果没有证书，可使用以下命令生成一套 10 年有效期的自签证书：
```bash
openssl req -x509 -newkey rsa:2048 -days 3650 -nodes \
  -keyout certs/server.key \
  -out certs/server.crt \
  -config certs/openssl.cnf

cp certs/server.crt certs/ca.crt
```
注意：证书文件请保留在本地，不要提交到 GitHub。

---

## English

### Overview
This project is an industrial-grade desktop collaboration tool composed of a client app, an admin app, and a multi-client server. It supports real-time chat and task management with role-based permissions, TLS encryption, logging, and SQLite persistence.

### Key Features
1. Real-time multi-client chat  
   - Multi-user online  
   - Broadcast chat messages  
   - Send images and files  
   - Image preview and file download  
   - Timestamped messages (minute precision, full date on non-today)

2. Task management (admin edit, users read-only)  
   - Create/Edit/Delete tasks (admin only)  
   - Task fields: title, details, status (todo/inprogress/done), priority (1-5)  
   - Attach images/files with upload/download  
   - Ordered list: inprogress → todo → done, each group by priority desc  
   - Done tasks older than 7 days are hidden  
   - All tasks persisted to database

3. User and permission system  
   - Login + session control  
   - Force password change on first login  
   - Password policy: 8-16 chars, upper+lower+digit  
   - Admin can create users and enable/disable accounts

4. Admin UI  
   - Admin login  
   - User management (create/list/enable/disable)  
   - Admin profile (password only)

5. Transport security  
   - Full TLS encryption  
   - Client verifies server certificate  
   - Certificates kept in local `certs/` directory (not committed)

6. Server logging  
   - Connection, disconnection, chat, and task operations  
   - Configurable log path

### Tech Stack & Architecture
1. Language  
   - C++17

2. GUI  
   - Qt Widgets for client and admin apps

3. Networking  
   - Multi-client TCP server  
   - Line-delimited JSON protocol  
   - Dedicated thread per client connection

4. Concurrency & Thread Safety  
   - One thread per client session  
   - Mutex-protected shared state  
   - Thread-safe logging

5. Storage  
   - SQLite users DB: `data/users.db`  
   - SQLite tasks DB: `data/tasks.db`  
   - File storage: `data/uploads/`

6. Modular layout  
   - `apps/` binary entrypoints  
   - `src/` implementation (client/server/admin/shared)  
   - `include/` headers  
   - `config/` runtime config

### Default Account
- Default admin: `admin`
- Default password: `11111111`
- First login requires password change

#### First-Run Details
On first run, if `data/` or the database files do not exist, the server will:
1. Create the `data/` directory
2. Create `data/users.db` and `data/tasks.db`
3. Create required tables  
   - `users`  
   - `tasks`  
   - `task_files`  
   - `chat_files`
4. Create the default admin account  
   - user: `admin`  
   - password: `11111111`  
   - must change password on first login
5. Create `data/uploads/` for task + chat attachments

### Build & Run
```bash
cmake -S . -B build
cmake --build build
```

Start server:
```bash
./build/apps/server/collab_server
```

Start client (multiple instances supported):
```bash
./build/apps/client/collab_client
```

Start admin app:
```bash
./build/apps/admin/collab_admin
```

### Configuration
- `config/server.json`  
  Port, log path, DB paths, uploads path, TLS cert/key paths
- `config/client.json`  
  Host, port, CA path
- `config/admin.json`  
  Admin client connection settings

### TLS Certificates
TLS is enabled by default. Provide certificates in `certs/`:
- `server.crt`
- `server.key`
- `ca.crt`
These files should not be committed to GitHub.

#### Certificate Generation (10-year self-signed)
If you don't have certificates yet:
```bash
openssl req -x509 -newkey rsa:2048 -days 3650 -nodes \
  -keyout certs/server.key \
  -out certs/server.crt \
  -config certs/openssl.cnf

cp certs/server.crt certs/ca.crt
```
Keep these files local and do not commit them to GitHub.
