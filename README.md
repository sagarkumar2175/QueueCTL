# QueueCTL-CPP (MySQL Edition)

**QueueCTL-CPP** is a lightweight, high-performance command-line task queue, job worker pool, and cron scheduler converted from Python into **modern C++17** backed by **MySQL**.

It can enqueue and prioritize shell commands, execute jobs with multiple worker threads, retry failed work with exponential backoff and jitter, schedule one-time or recurring jobs, load native C++ plugins dynamically (`.dll` / `.so`), and monitor queue activity directly from the terminal.

---

## Features

- **Persistent MySQL Backend**: Safe, scalable InnoDB database storage (`queuectl`).
- **Atomic Job Claiming**: Uses MySQL InnoDB transaction row locks (`FOR UPDATE`) for concurrent, race-free worker execution.
- **Priority Queue**: `HIGH`, `MEDIUM`, and `LOW` priority levels processed in creation order.
- **Multi-Threaded Worker Pool**: Configurable concurrent worker threads.
- **Automatic Retries**: Exponential backoff with random jitter.
- **Dead-Letter Queue (DLQ)**: Permanently failed jobs moved to DLQ table after reaching max retries.
- **Subprocess Timeout**: Enforces execution timeouts on shell commands to prevent hung workers.
- **Cron & Date Scheduler**: Supports date-time one-shot jobs (`--at`) and interval recurring jobs (`--every`).
- **Native C++ Plugins**: Dynamic library loader (`LoadLibrary` / `dlopen`) to execute compiled C++ plugins with stdout/stderr capture.
- **Terminal CLI Dashboard**: Metrics dashboard, job listing, detailed job inspector, and schedule monitor.

---

## Tech Stack

- **Language**: C++17
- **Database**: MySQL Server (via C API `libmysql`)
- **Concurrency**: C++17 `std::thread`, `std::mutex`, `std::atomic`
- **Build System**: CMake

---

## Architecture & Job Lifecycle

```text
                 ┌─────────┐
New job ───────▶ │ PENDING │
                 └────┬────┘
                      │ claimed atomically (SELECT ... FOR UPDATE)
                 ┌────▼────┐
                 │ RUNNING │
                 └────┬────┘
                      │
             ┌────────┴────────┐
             │                 │
        ┌────▼────┐       ┌────▼───┐
        │ SUCCESS │       │ RETRY  │
        └─────────┘       └────┬───┘
                               │ retry limit reached (default 3)
                          ┌────▼───┐
                          │ FAILED │ ─────▶ Dead-Letter Queue (DLQ)
                          └────────┘
```

---

## Database Configuration

QueueCTL-CPP connects to MySQL using standard environment variables or defaults:

| Setting | Environment Variable | Default | Description |
| --- | --- | ---: | --- |
| Host | `MYSQL_HOST` | `127.0.0.1` | MySQL server hostname / IP |
| Port | `MYSQL_PORT` | `3306` | MySQL port |
| User | `MYSQL_USER` | `root` | MySQL username |
| Password | `MYSQL_PASSWORD` / `MYSQL_PWD` | `""` | MySQL user password |
| Database | `MYSQL_DB` | `queuectl` | Database name (auto-created on init) |
| Worker Threads | `WORKER_COUNT` | `2` | Number of concurrent worker threads |
| Max Retries | `MAX_RETRIES` | `3` | Execution attempts before DLQ |
| Job Timeout | `JOB_TIMEOUT` | `10` | Shell command timeout in seconds |

---

## Building

### Requirements
- C++17 Compiler (`g++`, `clang++`, or MSVC)
- CMake 3.20+
- MySQL Server (with `include` and `libmysql`)

### Compile with CMake

```bash
# Clone or navigate to the project directory
cd QueueCTL-CPP

# Configure build
cmake -B build -G "MinGW Makefiles"

# Build executable
cmake --build build
```

This generates `queuectl.exe` inside the `build/` folder.

---

## Usage

### 1. Initialize Database

Connects to MySQL, creates database `queuectl`, sets up tables (`jobs`, `dlq`, `scheduled_jobs`), and creates performance indexes:

```bash
# Set your MySQL password (if required)
$env:MYSQL_PASSWORD="your_mysql_password"

# Initialize schema
./build/queuectl init
```

### 2. Enqueue Shell Jobs

```bash
# Add a shell command (default MEDIUM priority)
./build/queuectl add "echo Hello QueueCTL"

# Add a high-priority command
./build/queuectl add "ping -n 3 127.0.0.1" --priority HIGH

# Add a low-priority command
./build/queuectl add "timeout /t 2" --priority LOW
```

### 3. Start Workers

Worker threads poll MySQL, claim pending jobs atomically, and execute them:

```bash
./build/queuectl worker
```

### 4. Schedule Jobs

```bash
# Run once at a specific date and time
./build/queuectl schedule "python report.py" --at "2026-06-27 18:30:00"

# Run every 60 seconds
./build/queuectl schedule "echo heartbeat" --every 60

# Schedule a recurring plugin
./build/queuectl schedule-plugin example --every 300
```

Start the background scheduler process:

```bash
./build/queuectl scheduler
```

List active schedules:

```bash
./build/queuectl scheduled
```

### 5. Monitor Queue

```bash
# Display terminal statistics dashboard
./build/queuectl dashboard

# List recent jobs
./build/queuectl jobs

# Inspect job details and captured output
./build/queuectl inspect 1
```

### 6. Native C++ Plugins

Plugins are compiled native shared libraries (`.dll` or `.so`) placed in `plugins/`:

```cpp
// plugins/example_plugin.cpp
#include <iostream>
#include <cstring>

extern "C" __declspec(dllexport)
int run(char* out_buf, int out_size, char* err_buf, int err_size) {
    std::string msg = "Native C++ plugin executed!";
    strncpy(out_buf, msg.c_str(), out_size - 1);
    return 0;
}
```

Compile plugin:
```bash
g++ -shared -o plugins/example.dll plugins/example_plugin.cpp
```

Run plugin directly or enqueue it:
```bash
./build/queuectl plugin example
./build/queuectl add-plugin example --priority HIGH
```

---

## Pushing to GitHub

To push this converted C++ codebase to your own GitHub repository:

```bash
# 1. Initialize Git repository
git init

# 2. Add files and commit
git add .
git commit -m "Initial commit: QueueCTL C++ implementation with MySQL backend"

# 3. Rename branch to main
git branch -M main

# 4. Add your GitHub remote repository URL
git remote add origin https://github.com/<your-username>/<your-repo-name>.git

# 5. Push to GitHub
git push -u origin main
```
