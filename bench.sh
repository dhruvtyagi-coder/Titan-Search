#!/bin/bash

# Target directory from argument or default to /home
TARGET=${1:-/home}

# Colors for better visibility
GREEN='\033[0;32m'
BLUE='\033[0;34m'
NC='\033[0m' # No Color

echo -e "${BLUE}🚀 Titan Benchmark Starting...${NC}"
echo -e "Target Directory: ${GREEN}$TARGET${NC}"
echo "--------------------------------------"

# Function to run the benchmark
run_bench() {
    local label=$1
    local cmd=$2
    
    echo -e "\n${BLUE}🔹 Testing $label:${NC}"
    # Using 'time' to capture Real, User, and System time
    time $cmd > /dev/null
}

# 1. Standard 'find'
run_bench "find (Standard Linux Tool)" "find $TARGET"

# 2. 'fd' (Rust based - if installed)
if command -v fd &> /dev/null; then
    run_bench "fd (Fast Rust Alternative)" "fd . $TARGET"
else
    echo -e "\n${BLUE}🔹 fd:${NC} Skipping (Not installed)"
fi

# 3. Titan Scanner
if [ -f "./scanner" ]; then
    run_bench "Titan (Your C Engine)" "./scanner $TARGET"
else
    echo -e "\n${BLUE}❌ Error:${NC} scanner binary not found! Run 'make' first."
fi

echo "--------------------------------------"
echo -e "${GREEN}✅ Benchmark complete!${NC}"
echo -e "Note: Run this twice to see 'Warm Cache' performance."