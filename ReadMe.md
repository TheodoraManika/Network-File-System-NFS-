# NFS: Network File Synchronization System

## Description

**NFS** is a distributed file-synchronization system that transfers files in real time between remote hosts over TCP. It has three programs:

- `nfs_manager`: the main manager, which coordinates file synchronization
- `nfs_console`: a user interface for sending commands to the manager
- `nfs_client`: a client service that handles file operations on remote hosts

## Project structure

```
hw2-TheodoraManika/
├── bin/                # compiled executables
├── includes/           # headers (manager.h, console.h, client.h and helpers)
├── modules/            # core implementations (manager.c, client.c, console.c and helpers)
├── src/                # entry points (nfs_manager.c, nfs_console.c, nfs_client.c)
├── scripts/            # start_services.sh, stop_services.sh
├── test/               # test config and source directories
├── logs/               # log files and process IDs
├── Makefile
└── README.md
```

## Features

### Networking
- **TCP socket programming** for reliable manager-client communication
- **Multiple hosts:** synchronizes files across different network hosts
- **Connection handling:** serves several clients at the same time

### File operations
- `LIST`: list files in remote directories
- `PULL`: fetch files from source hosts
- `PUSH`: send files to destination hosts
- **Chunked transfer:** large files are sent in buffered pieces

### Concurrency and performance
- **Multithreading:** worker threads process tasks in parallel
- **Queue management:** tasks wait in a queue when the worker limit is reached
- **Non-blocking network operations** with timeouts

## Makefile targets

| Target | What it does |
|---|---|
| `all` | Build `nfs_manager`, `nfs_console` and `nfs_client`, creating `bin/` if needed |
| `run_manager` | Run the manager with default parameters (log file, config file, number of workers, port, buffer size) |
| `run_console` | Run the console with default parameters to connect to the manager |
| `start_services` | Start client services in the background on ports 8000 and 8080, as defined in the config |
| `stop_services` | Stop all running client services and clean up process-ID files |
| `clean` | Remove `bin/`, log files, process-ID files, test files in source directories and backup files |
| `test_full_manager` | Start services, run the manager, then stop services |
| `run_valgrind_manager` / `run_valgrind_console` | Run with Valgrind to detect memory leaks |

## Running

1. Build:
   ```bash
   make all
   ```
2. Start the client services:
   ```bash
   make start_services
   ```
3. Run the manager:
   ```bash
   make run_manager
   ```
4. Run the console in another terminal:
   ```bash
   make run_console
   ```
5. Test synchronization with this console command:
   ```
   add test/source3@127.0.0.1:8000 test/source4@127.0.0.1:8080
   ```
6. Stop the services:
   ```bash
   make stop_services
   ```
