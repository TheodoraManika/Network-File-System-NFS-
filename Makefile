# Makefile for Network File System (NFS)
CC = gcc
CFLAGS = -Wall -g

BIN_DIR = bin
TARGETS = $(BIN_DIR)/nfs_manager $(BIN_DIR)/nfs_client $(BIN_DIR)/nfs_console
# Add a new file for globals
OBJECTS_COMMON = modules/file_utils.c modules/hash_table.c modules/queue.c modules/sync_info.c modules/user_command.c modules/utils.c 

# Create separate object sets for each program
MANAGER_OBJ = modules/manager.c
CLIENT_OBJ = modules/client.c
CONSOLE_OBJ = modules/console.c

all: $(BIN_DIR) $(TARGETS)

# Ensure bin/ directory exists
$(BIN_DIR):
	@echo "Creating bin directory..."
	mkdir -p $(BIN_DIR)

$(BIN_DIR)/nfs_manager: src/nfs_manager.c $(MANAGER_OBJ) $(OBJECTS_COMMON)
	@echo "Building nfs_manager..."
	$(CC) $(CFLAGS) $^ -o $@

$(BIN_DIR)/nfs_client: src/nfs_client.c $(CLIENT_OBJ) $(OBJECTS_COMMON)
	@echo "Building nfs_client..."
	$(CC) $(CFLAGS) $^ -o $@

$(BIN_DIR)/nfs_console: src/nfs_console.c $(CONSOLE_OBJ) $(OBJECTS_COMMON)
	@echo "Building nfs_console..."
	$(CC) $(CFLAGS) $^ -o $@

run_manager: $(BIN_DIR)/nfs_manager
	./$(BIN_DIR)/nfs_manager -l m.log -c test/config -n 5 -p 37522 -b 1000

run_console: $(BIN_DIR)/nfs_console
	./$(BIN_DIR)/nfs_console -l c.log -h 127.0.0.1 -p 37522

# Start background services
start_services:
	@chmod +x scripts/start_services.sh scripts/stop_services.sh
	@./scripts/start_services.sh

# Stop background services
stop_services:
	@chmod +x scripts/stop_services.sh
	@./scripts/stop_services.sh

# Complete test sequence
test_full_manager:
	make start_services
	sleep 2
	make run_manager 
	sleep 2
	make stop_services

run_valgrind_manager: $(BIN_DIR)/nfs_manager
	valgrind --tool=memcheck --leak-check=full --show-leak-kinds=all --track-origins=yes ./$(BIN_DIR)/nfs_manager -l m.log -c test/config -n 5 -p 37522 -b 1000

run_valgrind_console: $(BIN_DIR)/nfs_console
	valgrind --tool=memcheck --leak-check=full --show-leak-kinds=all --track-origins=yes ./$(BIN_DIR)/nfs_console -l c.log -h 127.0.0.1 -p 37522

clean:
	@echo "Cleaning up..."
	rm -rf $(BIN_DIR)
	rm -rf logs
	rm -f test/source2/*.txt test/source4/*.txt
	rm -f *~
	rm -f *.log
