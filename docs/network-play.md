# Playing over a network

How to play with several computers (Linux and Windows mixed or not), and how to fix the
client that stays on **"connecting..."**. The game code is the same on every OS: when two
computers can't play together, the cause is almost always the **network** or a
**firewall**, not the game.

- [Checklist](#checklist)
- [Why it works on one computer and not on two](#why-it-works-on-one-computer-and-not-on-two)
- [Start a game step by step](#start-a-game-step-by-step)
- [Find the right IP address](#find-the-right-ip-address)
- [The network between the computers](#the-network-between-the-computers)
- [Firewalls](#firewalls)
- [Same version on both sides](#same-version-on-both-sides)
- [Find the cause in 3 minutes](#find-the-cause-in-3-minutes)
- [Troubleshooting](#troubleshooting)

---

## Checklist

Before a demo or a game with several computers, check all of this:

- [ ] Both computers run the **same commit** (`git log -1`), built after the last `git pull`.
- [ ] Both computers are on the **same network**, and it is **not** a network that isolates
      devices (school or public Wi-Fi, guest Wi-Fi). When in doubt: a **phone hotspot**.
- [ ] The client uses the **network IP** of the server computer, not `127.0.0.1`.
- [ ] **Windows**: the network profile is **Private**, and `r-type_server.exe` and
      `r-type_client.exe` are allowed in the firewall.
- [ ] **Linux**: the firewall (`ufw` or `firewalld`) lets UDP port **4242** in, or is off.
- [ ] No virtual machine in **NAT** mode (use **bridged** mode).

## Why it works on one computer and not on two

When the server and the client run on the **same computer**, the client talks to
`127.0.0.1` (*localhost*): the packets never leave the computer. No Wi-Fi, no router, and
firewalls let localhost through. So it almost always works.

With **two computers**, each packet goes through:

```mermaid
flowchart LR
    C[Client] --> FC[Client computer firewall] --> N[Network: Wi-Fi, router, VM] --> FS[Server computer firewall] --> S[Server]
    S -. reply .-> FS -.-> N -.-> FC -.-> C
```

If **any** of these steps blocks the packets, in either direction, the client stays on
"connecting...". That's why "Linux with Linux works" and "Windows with Windows works" on one
computer prove nothing about two computers.

> **How the connection works.** The game uses **UDP** on port **4242** (default). The client
> sends a `Connect` packet every 0.5 s until the server answers with `Welcome`. As long as no
> `Welcome` comes back, the window title shows **connecting...**. There is no error message:
> UDP does not know whether the other side received anything.

## Start a game step by step

1. **On the server computer**, start the server. It prints:

    ```
    [Server] listening on UDP port 4242
    ```

    Another port: `r-type_server 5000` (then give the same port to the clients).

2. **Find the IP address** of the server computer ([see below](#find-the-right-ip-address)),
   for example `192.168.1.42`.

3. **On each player's computer**, start the client with that IP:

    ```sh
    ./r-type_client 192.168.1.42 4242                      # Linux
    .\r-type_client.exe 192.168.1.42 4242                   # Windows (PowerShell)
    ```

    Without arguments, the client connects to `127.0.0.1 4242`, which only works on the
    server computer itself.

4. **Check the server terminal.** For each client that reaches it, it prints:

    ```
    [Server] 192.168.1.37:51234 connected as client 1 (1/16)
    ```

    and the title of the client window stops saying "connecting...".

Up to 4 players per game (16 clients connected at most).

## Find the right IP address

You need the address of the server computer **on the local network**, usually
`192.168.x.x`, `10.x.x.x` or `172.16.x.x` to `172.31.x.x`.

| OS | Command | What to read |
|---|---|---|
| Linux | `ip a` (or `hostname -I`) | the `inet` line of the Wi-Fi (`wlan0`, `wlp...`) or Ethernet (`eth0`, `enp...`) interface |
| Windows | `ipconfig` | *IPv4 Address* (*Adresse IPv4*) under the **Wi-Fi** or **Ethernet** adapter |

Traps:

- **`127.0.0.1`** is always "this computer". Never give it to another player.
- **Several addresses**: ignore the virtual ones. On Linux: `docker0` (`172.17.x.x`),
  `virbr0`, `vboxnet`, `tun0` (VPN). On Windows: `vEthernet (WSL)`, `vEthernet (Default
  Switch)`, VirtualBox / VMware adapters, VPN adapters.
- **The address changes** when you change networks, and sometimes after a reboot. Check it
  again before each game.
- **IPv4 only**: the game does not use IPv6. Don't use an address with `:` in it.

## The network between the computers

**Same network.** Both computers must be on the same Wi-Fi or the same wired network. One on
Ethernet and one on another Wi-Fi of the same building may not see each other.

**Networks that isolate devices.** Many school, office, hotel and public Wi-Fi networks, and
home *guest* networks, block traffic **between** devices (*client isolation*): each device
can reach the internet, but not the others. Nothing works, whatever you do on the computers.
**Fix: use a phone hotspot** and connect both computers to it. This is the quickest way to
rule out the network, and the safest choice for a demo.

**Virtual machines.** A VM in **NAT** mode (the VirtualBox default) is hidden behind the host:
other computers can't reach a server running in it. Switch the VM network to **Bridged
Adapter** (*accès par pont*), restart the VM network, and use the new IP of the VM. WSL on
Windows has the same problem: run the Windows build instead.

**VPN.** A VPN on one computer can send its traffic elsewhere. Turn it off for the game.

**Over the internet** (players in different places). The server's router must forward
**UDP port 4242** to the server computer (*port forwarding*), and the clients use the
router's **public** IP. Easier: install a mesh VPN such as Tailscale or ZeroTier on every
computer, and use the IP it gives to the server computer.

## Firewalls

The firewall of the **server** computer must let UDP packets **in** on port 4242. The
firewall of the **client** computer must let the replies in (usually automatic, except on
Windows with a strict profile).

### Windows

**The first-run prompt.** The first time you start `r-type_server.exe` (and sometimes
`r-type_client.exe`), Windows asks whether to allow it on networks. Click **Allow**. If you
clicked *Cancel*, Windows silently blocks it from then on.

**Allow the game afterwards:**

1. *Windows Security* → *Firewall & network protection* → *Allow an app through firewall*
   (*Sécurité Windows → Pare-feu et protection du réseau → Autoriser une application via le
   pare-feu*).
2. *Change settings*, then find `r-type_server.exe` and `r-type_client.exe` (*Allow another
   app...* if they are not listed), and tick **Private** and **Public**.
3. If you see them twice, tick both lines: there is one per copy of the `.exe` (each build
   folder counts).

**The network profile.** On a **Public** network, Windows blocks much more.
*Settings* → *Network & internet* → your Wi-Fi → *Network profile type* → **Private**
(on your own network or hotspot only).

**One command instead** (PowerShell **as administrator**), allows UDP 4242 for every
program and every profile:

```powershell
New-NetFirewallRule -DisplayName "R-Type UDP 4242" -Direction Inbound -Protocol UDP -LocalPort 4242 -Action Allow
```

To remove it later: `Remove-NetFirewallRule -DisplayName "R-Type UDP 4242"`.

**Another antivirus** (Avast, Norton, Kaspersky...) has its own firewall, which also needs
an exception.

### Linux

Most desktop distributions have no firewall enabled by default, but check:

| Firewall | Check | Open UDP 4242 |
|---|---|---|
| `ufw` (Ubuntu) | `sudo ufw status` | `sudo ufw allow 4242/udp` |
| `firewalld` (Fedora) | `sudo firewall-cmd --state` | `sudo firewall-cmd --add-port=4242/udp` (add `--permanent` to keep it after a reboot) |

If the status is `inactive` / `not running`, the Linux firewall is not the problem.

## Same version on both sides

Each packet starts with a magic number and a **protocol version** (`VERSION` in
`R-type/common/src/Protocol.hpp`). The server **silently ignores** packets with another
version: the client stays on "connecting..." and the server prints **nothing**, exactly as if
the network was broken.

So before testing between two computers:

1. `git pull` on both, and check that `git log -1` shows the **same commit**;
2. rebuild on both;
3. start the freshly built executables (not an old copy or an old zip).

## Find the cause in 3 minutes

Start the server, start the client with the server's IP, then follow the arrows:

```mermaid
flowchart TD
    A[Client stays on connecting...] --> B{Server terminal prints<br/>'connected as client'?}
    B -- Yes --> C[The reply does not come back:<br/>client firewall / Windows profile]
    B -- No --> D{Same commit on both,<br/>rebuilt?}
    D -- No --> E[Pull, rebuild both]
    D -- Yes --> F{IP = network IP<br/>of the server computer?}
    F -- No --> G[Use the IP from ip a / ipconfig]
    F -- Yes --> H{Both on a phone hotspot:<br/>does it work?}
    H -- Yes --> I[The network isolates devices:<br/>keep the hotspot]
    H -- No --> J[Server computer firewall,<br/>or a VM in NAT mode]
```

Useful tools:

- **`ping <ip>`** from one computer to the other: if it fails, the computers don't see each
  other at all (network, VM). Windows does not answer pings by default, so a ping **to**
  Windows that fails proves nothing; ping **from** Windows to Linux instead.
- **See whether packets reach a Linux server**: `sudo tcpdump -n -i any udp port 4242`, then
  start the client. Lines appear → the packets arrive (look at version and server). Nothing →
  they are blocked before (network, client side, VM).
- **On Windows**, [Wireshark](https://www.wireshark.org) with the filter `udp.port == 4242`
  shows the same thing.

## Troubleshooting

| Symptom | Likely cause | Fix |
|---|---|---|
| Client stays on "connecting...", server prints nothing | Packets don't reach the server: wrong IP, isolated network, server firewall, VM in NAT, other version | Follow [Find the cause](#find-the-cause-in-3-minutes) |
| Client stays on "connecting...", server prints `connected as client` | Replies are blocked on the client side | Allow `r-type_client.exe` in the Windows firewall, set the profile to **Private**; on Linux check `ufw` |
| Works on one computer, not between two | localhost skips network and firewalls | See [Why](#why-it-works-on-one-computer-and-not-on-two) |
| Works on a phone hotspot, not on the school Wi-Fi | The Wi-Fi isolates devices | Use the hotspot (or a wired network that allows it) |
| Worked yesterday, not today | IP changed, or one computer was not updated | Check the IP again; same commit on both |
| `[Server] bind on port 4242 failed: address already in use` | A server is already running (maybe hidden in another terminal) | Close it, or start on another port: `r-type_server 5000` and `r-type_client <ip> 5000` |
| Client prints `[Network] resolve failed` and closes | Host name or IP mistyped | Check the IP (four numbers separated by dots) |
| Client prints `[Client] lost connection to the server, reconnecting...` | No packet from the server for 5 s: server stopped, Wi-Fi drop | Check the server is still running and the Wi-Fi is stable |
| Client prints `[Client] server is full` and closes | The server accepts 16 clients at most | Close unused clients |
| Very laggy over the internet | Distance, Wi-Fi quality | Prefer a local network; the game is made for LAN |
