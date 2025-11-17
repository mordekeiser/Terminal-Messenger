# Multi-Threaded Chat Application in C

A lightweight, multi-threaded client-server chat application built using C, TCP sockets, and POSIX threads. This project supports real-time messaging, private whispering, and background server execution.

## 📂 Project Structure

* **`chatd.c`**: The Server code. Handles multiple client connections, broadcasts messages, and manages the online user list. Runs as a daemon (background process).
* **`chat-client.c`**: The Client code. Connects to the server, sends/receives messages, and supports macOS system notifications for incoming chats.
* **`Makefile`**: Automation script to compile both the server and client easily.

## 🚀 Features

* **Multi-threaded:** Handles multiple clients simultaneously using `pthread`.
* **Private Messaging:** Send private messages using `/whisper <name> <message>`.
* **Online Status:** Check who is currently connected using `/online`.
* **Background Server:** The server "daemonizes" (runs in the background) automatically upon startup.
* **Native Notifications:** The client includes AppleScript integration to show native macOS notifications for incoming messages.
* **Logging:** Server activity is logged to `chat.log`.

## 🛠️ Prerequisites

* **GCC Compiler**
* **Make** tool
* **Linux** (recommended for Server) or **macOS** (required for Client notifications)

## ⚙️ Configuration

Before compiling, ensure the **IP Address** is set correctly in `chat-client.c`.

1.  Open `chat-client.c`.
2.  Locate the define line:
    ```c
    #define SERVER_IP "136.115.202.240" // Change this!
    ```
3.  Update it based on your setup:
    * **Local Testing (Same computer):** Use `"127.0.0.1"`.
    * **LAN (Lab/Home Network):** Use the server's local IP (e.g., `"192.168.1.x"`).
    * **Cloud/Internet:** Use the External IP of your cloud server.

*Note: The Port is set to `9002` by default in both files.*

## 📦 Installation & Compilation

1.  Clone the repository.
2.  Run `make` to compile both the server and client:
    ```bash
    make
    ```
    *This will generate two executables: `chatd` and `chat-client`.*

3.  To clean up build files later, run:
    ```bash
    make clean
    ```

## 🖥️ Usage

### 1. Start the Server
Run the server executable. It will start and immediately go into the background (Daemon mode).
```bash
./chatd
