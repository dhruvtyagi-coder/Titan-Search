# ⚡ Titan Search Engine

[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](https://opensource.org/licenses/MIT)
[![Platform: Linux](https://img.shields.io/badge/Platform-Linux-orange.svg)](https://www.kernel.org/)
[![Language: C](https://img.shields.io/badge/Language-C-blue.svg)](https://en.cppreference.com/)
[![Language: Python](https://img.shields.io/badge/Language-Python-3776AB.svg)](https://www.python.org/)

> **Titan** is an ultra-high-performance file indexing and search engine built for speed-demons. It bypasses standard high-level APIs to interact directly with the Linux kernel via low-level syscalls, delivering near-instant results across millions of files.

---

## 🚀 What is Titan?

Titan is not just a script; it is a **systems-level search engine**. Traditional tools like `find` or `locate` are either too slow or rely on outdated caches. Titan bridges this gap by using a **multi-threaded C scanner** for raw disk traversal and a **Python-orchestrated SQLite FTS5 engine** for intelligent, lightning-fast searching.

---

## 🧠 Core Philosophy

- **Minimum Overhead:** Zero unnecessary abstractions between the code and the kernel.
- **Maximum Throughput:** Multi-threaded scaling that saturates I/O capabilities.
- **Memory Efficiency:** Custom Arena Allocation to eliminate `malloc/free` fragmentation.
- **Kernel-First:** Leveraging modern Linux syscalls (`statx`, `getdents64`) for metadata retrieval.

---

## ⚙️ Architecture Deep Dive

### 🔹 Scanner Layer (C)
- **getdents64:** Bulk directory reading (bypasses overhead of `readdir`).
- **statx:** Modern syscall for lightweight metadata (size, mtime) without full `stat` overhead.
- **Lock-Minimized Queue:** High-concurrency worker pool with thread-local buffers.
- **Linked Arena Allocator:** Prevents memory crashes and fragmentation by using pre-allocated memory pages.

### 🔹 Engine Layer (Python)
- **Async Subprocess Pipeline:** Streams binary data from the scanner without blocking.
- **Binary Protocol:** Raw memory mapping of structs—zero JSON/String parsing overhead.
- **SQLite FTS5:** High-speed Full-Text Search with **BM25 Ranking** for relevant results.
- **WAL Mode:** Write-Ahead Logging enabled for high-concurrency database ingestion.

---

## 🔥 Why It’s Fast

| Optimization | Impact |
|:--- |:--- |
| **Direct Syscalls** | Bypasses GLIBC wrappers for raw kernel speed |
| **statx Flags** | Fetches only required metadata (size/mtime), reducing kernel I/O |
| **Arena Alloc** | Constant-time memory allocation ($O(1)$) |
| **Binary Pipe** | Data travels from C to Python as raw bytes, skipping serialization |
| **LTO & Native** | Compiled with Link-Time Optimization and hardware-specific instructions |

---

## 📋 Prerequisites

Titan is optimized for modern Linux systems:
- **OS:** Linux (Kernel 4.11+ required for `statx` support)
- **Compiler:** `gcc` (with `pthread` support)
- **Python:** Version 3.8 or higher
- **Storage:** Recommended on SSD for maximum indexing throughput

---

## 🏁 Installation & Setup

### 1. Clone the repository
```bash
git clone [https://github.com/yourusername/titan-search.git](https://github.com/yourusername/titan-search.git)
cd titan-search

##Build the Scanner

The included Makefile uses aggressive optimizations (-O3, -march=native, -flto):
make

*🚀 Usage*


Indexing

Scan and index a directory (e.g., your home folder):

```python3 app.py --index /home/user```

Note: Run with sudo for system-wide indexing (/) to access restricted paths.

Searching

Search through millions of records instantly:

```python3 app.py --search "my_project_file"```

Benchmarking

Compare Titan against find and fd:

```chmod +x bench.sh
./bench.sh /home```

📊 Performance

Titan is designed to handle millions of files with:

Linear scaling across CPU cores.

Near disk-speed directory traversal.

Sub-second search latency via FTS5 indexing.

📌 Roadmap
[ ] Real-time Watcher: inotify integration for instant index updates.

[ ] Content Indexing: Deep-search inside text/code files.

[ ] Web UI: A clean React-based dashboard for visual searching.

[ ] Distributed Scanning: Network-level indexing for clusters.

🤝 Contributing
We welcome performance-focused contributions. If you can optimize the syscall layer or the binary pipeline further, feel free to open a PR!

🛡️ License
This project is licensed under the MIT License.

Star this repo if you find it useful! ⭐