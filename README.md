# The Parser Engine ⚙️🩸
**Visualizing Compiler Design: A C-Powered Web Engine for CLR and LALR Parsers**

The Parser Engine is an advanced, full-stack compiler visualization tool designed to bridge the gap between theoretical compiler algorithms and interactive software. It dynamically generates, analyzes, and compares **Canonical LR (CLR)** and **Lookahead LR (LALR)** parsing tables in real-time.

Instead of relying on standard command-line outputs, this project implements a custom **Inter-Process Communication (IPC)** architecture, wrapping a high-performance C parsing engine inside a modern Node.js web interface.

---

## 🚀 Key Features

* **Dynamic Grammar Ingestion:** Define custom, multi-line grammar rules (e.g., `S->E`) on the fly.
* **Lexical Analysis Phase:** Scans and categorizes raw input into identifiable tokens (Identifiers, Numbers, Operators) while stripping whitespace.
* **CLR(1) State Generation:** Computes full DFA state transitions using strict LR(1) lookaheads with automated `closure()` and `GOTO()` calculations.
* **LALR State Merging Engine:** Scans the generated CLR matrix and intelligently merges states with identical LR(0) cores, drastically compressing the parsing table.
* **Advanced Theoretical Metrics:**
  * **Memory Footprint:** Calculates the exact operational matrix cells required for both algorithms to prove LALR memory efficiency.
  * **Performance Profiling:** Benchmarks C-engine generation times in milliseconds.
  * **Structural Conflict Detection:** Automatically flags ambiguous grammars by detecting Shift/Reduce and Reduce/Reduce conflicts.

---

## 🏗️ System Architecture 

This project operates on a **Three-Layer Bridge** architecture, completely decoupling the frontend interface from the backend compiler engine.

1. **Frontend (The Interface):** A dark-themed, interactive UI built with HTML/CSS/JS. It utilizes the native `Fetch API` to send user-defined grammars and expressions to the backend.
2. **Backend (The API Wrapper):** An Express.js Node server. It intercepts the HTTP requests and utilizes Node's `child_process.spawn()` to boot the C executable, establishing a direct memory pipe to the operating system.
3. **Core Engine (The Compiler):** Written strictly in **C** for low-level memory management and high execution speed. It ingests the data stream via `stdin`, executes the parser algorithms, and streams the formatted matrix data back through `stdout` to the Node server.

---

## 🛠️ Tech Stack

* **Core Engine:** C 
* **Backend API:** Node.js, Express.js
* **Frontend:** HTML5, CSS3, Vanilla JavaScript
* **Communication:** REST API, Inter-Process Communication (IPC)

---

## 💻 Installation & Setup

### Prerequisites
* **Node.js** (v14 or higher)
* **GCC Compiler** (MinGW for Windows, or standard gcc for Mac/Linux)

### 1. Clone the Repository
```bash
git clone [https://github.com/yourusername/berserker-engine.git](https://github.com/yourusername/berserker-engine.git)
cd berserker-engine
