#!/bin/bash
# Start all NFS services

echo "Starting NFS Client daemons..."

# Create necessary directories
mkdir -p logs 

# Check if binaries exist
if [ ! -f "./bin/nfs_client" ]; then
    echo "Error: nfs_client binary not found in ./bin/"
    echo "Please compile the project first"
    exit 1
fi

# Start client daemons
nohup ./bin/nfs_client -p 8000 > logs/client_8000.log 2>&1 &
CLIENT1_PID=$!
echo "Client 1 started with PID: $CLIENT1_PID"

nohup ./bin/nfs_client -p 8080 > logs/client_8080.log 2>&1 &
CLIENT2_PID=$!
echo "Client 2 started with PID: $CLIENT2_PID"

# Save PIDs to file for later cleanup
echo $CLIENT1_PID > logs/client1.pid
echo $CLIENT2_PID > logs/client2.pid

echo "All clients started. You can now run the manager and console."
echo "To stop services, run: make stop_services"