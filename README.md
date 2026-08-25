# QueueCTL

QueueCTL is a lightweight command-line job queue and scheduler built with C++ and MySQL.

It can enqueue and prioritize shell commands, execute jobs with multiple worker threads, retry failed work with exponential backoff, schedule one-time or recurring jobs, run native C++ plugins, and monitor queue activity from the terminal.

---

## Features

- Persistent MySQL-backed job queue
- HIGH / MEDIUM / LOW priority levels
- Multiple worker threads
- Automatic retries with exponential backoff and jitter
- Dead-letter queue (DLQ) for permanently failed jobs
- Configurable job execution timeout
- One-time and recurring job scheduling
- Native C++ plugin system (`.dll` / `.so`)
- Job output and error capture
- Queue dashboard and job inspection
- Atomic job claiming for concurrent workers

---

## Tech Stack

### Core

- C++17
- MySQL (via C API `libmysql`)
- `std::thread`, `std::mutex`
- subprocess (Windows `CreateProcess` / POSIX `popen`)

### Build

- CMake 3.20+

---

## Job Lifecycle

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
                               │ retry limit reached
                          ┌────▼───┐
                          │ FAILED │ ─────▶ Dead-letter queue
                          └────────┘
```

Jobs with the same priority are processed in creation order. Failed jobs are retried up to the configured limit before being moved to the dead-letter queue.

---

## Functionalities

### Queue Management

- Enqueue shell commands or plugin jobs
- Assign HIGH, MEDIUM, or LOW priority
- Persist job status, output, errors, and retry count
- Safely claim pending jobs across concurrent workers

### Worker Processing

- Run multiple worker threads
- Capture standard output and standard error
- Stop commands that exceed the configured timeout
- Retry failures using exponential backoff with random jitter

### Scheduling

- Schedule a job for a specific date and time
- Create recurring jobs using an interval in seconds
- Schedule both shell commands and plugins
- Track the last run, next run, and schedule status

### Plugins

- Load native C++ plugins from the `plugins/` directory (`.dll` on Windows, `.so` on Linux)
- Run plugins directly or through the queue
- Schedule plugin execution
- Capture plugin output and errors

### Monitoring

- View queue metrics in a terminal dashboard
- List recent jobs
- Inspect an individual job
- List scheduled jobs
- Monitor pending, running, retrying, successful, failed, and DLQ totals

---

## Requirements

- C++17 Compiler (`g++`, `clang++`, or MSVC)
- CMake 3.20+
- MySQL Server (with `include` headers and `libmysql`)

---

## Installation

```bash
git clone https://github.com/sagarkumar2175/QueueCTL.git
cd QueueCTL

# Configure build (Windows with MinGW)
cmake -B build -G "MinGW Makefiles"

# Build executable
cmake --build build
```

This generates `queuectl.exe` (or `queuectl` on Linux) inside the `build/` directory.

### Initialize the database

Connects to MySQL, creates the `queuectl` database, and sets up the `jobs`, `scheduled_jobs`, and `dlq` tables:

```bash
# Set your MySQL password if required
$env:MYSQL_PASSWORD="your_password"   # Windows (PowerShell)
export MYSQL_PASSWORD="your_password" # Linux / macOS

./build/queuectl init
```

---

## Usage

### Add Jobs

```bash
# Add a shell command with the default MEDIUM priority
./build/queuectl add "echo Hello QueueCTL"

# Add a high-priority command
./build/queuectl add "echo urgent" --priority HIGH

# Queue a plugin
./build/queuectl add-plugin example --priority LOW
```

### Start Workers

```bash
./build/queuectl worker
```

Workers continuously poll the queue and execute pending jobs in priority order.

### Schedule Jobs

```bash
# Run once at a specific local date and time
./build/queuectl schedule "echo report" --at "2026-06-27 18:30:00"

# Run every 60 seconds
./build/queuectl schedule "echo heartbeat" --every 60

# Schedule a recurring plugin
./build/queuectl schedule-plugin example --every 300
```

Start the scheduler in a separate terminal:

```bash
./build/queuectl scheduler
```

View configured schedules:

```bash
./build/queuectl scheduled
```

### Monitor Jobs

```bash
# Show queue metrics
./build/queuectl dashboard

# List recent jobs
./build/queuectl jobs

# Inspect a job and its captured output
./build/queuectl inspect 1
```

### Run a Plugin Directly

```bash
./build/queuectl plugin example
```

---

## Creating Plugins

Create a native shared library inside the `plugins/` directory and expose a `run()` function:

```cpp
// plugins/my_plugin.cpp
#include <cstring>

extern "C"
#ifdef _WIN32
__declspec(dllexport)
#endif
int run(char* out_buf, int out_size, char* err_buf, int err_size) {
    const char* msg = "Plugin started\nPlugin completed";
    strncpy(out_buf, msg, out_size - 1);
    return 0;
}
```

Compile the plugin:

```bash
# Windows
g++ -shared -o plugins/my_plugin.dll plugins/my_plugin.cpp

# Linux
g++ -shared -fPIC -o plugins/libmy_plugin.so plugins/my_plugin.cpp
```

The filename becomes the plugin name:

```bash
./build/queuectl add-plugin my_plugin
```

---

## Configuration

Runtime settings are read from environment variables (or fall back to defaults):

| Setting | Environment Variable | Default | Description |
|---|---|---|---|
| MySQL Host | `MYSQL_HOST` | `127.0.0.1` | MySQL server hostname / IP |
| MySQL Port | `MYSQL_PORT` | `3306` | MySQL server port |
| MySQL User | `MYSQL_USER` | `root` | MySQL username |
| MySQL Password | `MYSQL_PASSWORD` / `MYSQL_PWD` | `""` | MySQL user password |
| Database Name | `MYSQL_DB` | `queuectl` | Database name (auto-created on init) |
| Worker Threads | `WORKER_COUNT` | `2` | Number of concurrent worker threads |
| Max Retries | `MAX_RETRIES` | `3` | Execution attempts before DLQ |
| Poll Interval | *(hardcoded)* | `2` | Seconds between worker queue polls |
| Job Timeout | `JOB_TIMEOUT` | `10` | Shell command timeout in seconds |
| Scheduler Poll | *(hardcoded)* | `10` | Seconds between scheduler ticks |

---

## Project Structure

```text
queuectl/
├── src/
│   ├── main.cpp            # CLI entry point
│   ├── job_manager.cpp     # Queue operations and job claiming
│   ├── worker.cpp          # Job execution, retries, and worker threads
│   ├── scheduler.cpp       # One-time and interval scheduling
│   ├── storage.cpp         # MySQL connection and schema setup
│   ├── monitor.cpp         # Terminal tables and dashboard
│   ├── metrics.cpp         # Queue statistics
│   ├── plugin_manager.cpp  # Plugin loading and output capture
│   ├── models.h            # Job and schedule enums / structs
│   ├── config.cpp          # Runtime configuration
│   └── logger.cpp          # Application logging
├── plugins/
│   └── example_plugin.cpp  # Example plugin source
├── CMakeLists.txt          # Build system
└── README.md
```

