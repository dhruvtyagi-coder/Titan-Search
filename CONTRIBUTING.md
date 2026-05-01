\# 🤝 Contributing to Titan



First off, thank you for considering contributing to Titan! It is our collective goal to keep this engine the fastest file search utility on Linux.



\---



\## 🧠 Core Principles



Before writing any code, please keep these three pillars in mind:

1\. \*\*Performance First:\*\* Every microsecond counts. If a change slows down the scanner, it won't be merged.

2\. \*\*No Unnecessary Abstractions:\*\* We prefer raw, readable system-level code over complex design patterns.

3\. \*\*Memory Safety:\*\* Manual memory management (C) must be flawless. Use the Arena Allocator wherever possible.



\---



\## 🛠 Workflow



1\. \*\*Fork\*\* the repository and create your feature branch:

&#x20;  `git checkout -b feature/AmazingFeature`

2\. \*\*Commit\*\* your changes with descriptive messages.

3\. \*\*Push\*\* to the branch:

&#x20;  `git push origin feature/AmazingFeature`

4\. \*\*Open a Pull Request\*\* against the `main` branch.



\---



\## 📝 Coding Style Guidelines



\### 🔹 C (Scanner Layer)

\- \*\*Avoid Heap Fragmentation:\*\* Use the provided Arena Allocator. Minimize `malloc`/`free` calls in the hot path.

\- \*\*Kernel-First:\*\* Use direct syscalls (`statx`, `getdents64`) instead of glibc wrappers where performance can be gained.

\- \*\*Thread-Safety:\*\* Ensure no race conditions in the worker queue.



\### 🔹 Python (Orchestration Layer)

\- \*\*Non-Blocking I/O:\*\* Always prefer `asyncio`.

\- \*\*Zero Overhead:\*\* Avoid heavy libraries. Stick to standard library and high-performance primitives.

\- \*\*Efficiency:\*\* Use generators or memory-efficient buffers for large data batches.



\---



\## ⚖️ License

By contributing, you agree that your contributions will be licensed under its \*\*MIT License\*\*.

