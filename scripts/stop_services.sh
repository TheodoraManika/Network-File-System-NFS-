#!/bin/bash
# Stop all NFS services

echo "Stopping NFS services..."

# Kill client daemons
if [ -f logs/client1.pid ]; then
    kill $(cat logs/client1.pid) 2>/dev/null
    rm logs/client1.pid
fi

if [ -f logs/client2.pid ]; then
    kill $(cat logs/client2.pid) 2>/dev/null
    rm logs/client2.pid
fi

# Remove logs directory
if [ -d logs ]; then
    rm -rf logs
fi
# Kill any remaining nfs_client processes
pkill -f nfs_client

echo "All services stopped."