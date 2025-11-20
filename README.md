# Simple C++ Backend — README

**Project:** Minimal cross-platform C++ HTTP server for local development. It serves static files from the current working directory and exposes a simple `/api/echo` POST endpoint that returns the request body.

**Files:**
- `server.cpp` : single-file HTTP server (Winsock on Windows, BSD sockets on Unix).
- `CMakeLists.txt` : simple CMake build script.

**Requirements:**
- Windows: `g++` (MinGW-w64) or Visual Studio + CMake. PowerShell is used for examples.
- If using MinGW, link `ws2_32` when compiling (`-lws2_32`).

**Build**

- Quick with g++ (MinGW / MinGW-w64):

```powershell
cd 'd:\oops harhs'
g++ server.cpp -o server.exe -lws2_32
```

- With CMake (recommended for IDEs / MSVC):

```powershell
cd 'd:\oops harhs'
cmake -S . -B build
cmake --build build --config Release
# When using Visual Studio generators the executable will be under build\Release or the IDE's output folder
```

**Run**

- Run in foreground (see console logs directly):

```powershell
cd 'd:\oops harhs'
.\server.exe 8080
```

- Run detached (background):

```powershell
cd 'd:\oops harhs'
Start-Process -FilePath '.\server.exe' -ArgumentList '8080'
```

- Notes:
	- Always run the server from the project root (`d:\oops harhs`) so it serves `index.html`, `script.js`, and `style.css` correctly.
	- The port argument is optional; default is `8080`. Example: `./server.exe 3000`.

**Test the server**

- GET root (PowerShell):

```powershell
Invoke-WebRequest -Uri http://localhost:8080/ -UseBasicParsing
```

- POST JSON to the echo endpoint (PowerShell):

```powershell
Invoke-RestMethod -Uri http://localhost:8080/api/echo -Method Post -Body '{"hello":"world"}' -ContentType 'application/json'
```

- Using `curl.exe` (Windows):

```powershell
curl.exe -i http://localhost:8080/
curl.exe -i -X POST http://localhost:8080/api/echo -H "Content-Type: application/json" -d "{\"hello\":\"world\"}"
```

**Stop the server**

- By image name:

```powershell
taskkill /IM server.exe /F
```

- Or with PowerShell:

```powershell
Get-Process -Name server | Stop-Process
```

**Troubleshooting**

- "Unable to connect": confirm the process is running:

```powershell
tasklist /FI "IMAGENAME eq server.exe"
```

- Port in use: start the server on a different port, e.g. `server.exe 3000`.
- Build errors with threads: the provided `server.cpp` is compiled in single-threaded mode for maximum portability. If you want concurrency, reintroduce `std::thread` and compile with a thread-capable toolchain.

**Notes & limitations**

- This server is intentionally minimal and intended for local development and testing only. It is not hardened for production use (no TLS, no advanced header handling, limited MIME types, minimal security checks).
- The default implementation in this repository handles clients sequentially (one at a time). If you need concurrent handling, I can update `server.cpp` to use `std::thread` and update build instructions accordingly.

**License / Disclaimer**

- Use at your own risk. The code is provided for learning and local development purposes only.

---

If you want, I can also:
- Add request logging to `server.cpp`.
- Re-enable threaded handling and update `CMakeLists.txt` with thread-related flags.
- Add small PowerShell test script that runs the health checks automatically.

Tell me which of those you'd like next.
