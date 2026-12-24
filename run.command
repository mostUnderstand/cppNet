#!/bin/bash
# Double-click in Finder to build and run Server + client.
cd "$(dirname "$0")"
./run.sh
status=$?
echo
echo "Press Enter to close..."
read -r _
exit "$status"
