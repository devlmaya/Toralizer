# Toralize (SOCKS4 `LD_PRELOAD` wrapper in C)

Educational C implementation of a **toralizer** inspired by Jonas Birch's tutorial. It intercepts `connect()` calls via `LD_PRELOAD` and routes IPv4 TCP traffic through a local Tor SOCKS4 proxy (`127.0.0.1:9050`).

## How it works

1. A wrapper script sets `LD_PRELOAD` to `toralize.so` before executing the target command.
2. `connect()` is hooked using `dlsym(RTLD_NEXT, "connect")`.
3. Non-`AF_INET` and loopback (`127.0.0.1`) connections fall through to the real `connect()`.
4. Eligible IPv4 connections open a TCP socket to `127.0.0.1:9050`, send a SOCKS4 `CONNECT` request (`Req`), and check for response code `90`.
5. The tunnel descriptor is duplicated onto the original socket with `dup2()`.

## Requirements

- GCC / Clang
- `make`
- Tor running and listening on `127.0.0.1:9050`
- Linux dynamic linker supporting `LD_PRELOAD` (tested on Artix Linux with `dinit`)

## Build & Install

```bash
make
sudo install -m 755 toralize /usr/local/bin/toralize
sudo install -m 644 toralize.so /usr/local/lib/toralize.so
