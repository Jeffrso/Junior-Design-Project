import argparse
import asyncio
import json
import re
import socket
import sys
import time
from pathlib import Path

import websockets

CLASS_SERVER_IP = "10.5.9.24"
HEADER = Path(__file__).resolve().parent.parent / "include" / "joint_demo_track.h"

start = time.monotonic()
heard = [] # every message since starting, so none are missed (like webSocket_heard())
new_msg = asyncio.Event()

def log(text):
    print(f"[{time.monotonic() - start:5.1f}s] {text}", flush=True)

def got(text):
    heard.append(text)
    new_msg.set()

# "#define NAME "text"" / "#define NAME OTHER "text"" -> {NAME: text}
def read_messages():
    defs = {}
    for line in HEADER.read_text().splitlines():
        m = re.match(r'\s*#define\s+(\w+)\s+(.*?)\s*(//.*)?$', line)
        if not m:
            continue
        value = ""
        for tok in re.findall(r'"[^"]*"|\w+', m.group(2)):
            if tok.startswith('"'):
                value += tok[1:-1]
            elif tok in defs:
                value += defs[tok]
            else:
                break # not a string macro
        else:
            defs[m.group(1)] = value
    return defs

# Laptop address on class WiFi (network that reaches the class server), not a VPN's
def wifi_ip():
    s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    try:
        s.connect((CLASS_SERVER_IP, 80)) # sends nothing, just picks interface
        return s.getsockname()[0]
    except OSError:
        return "127.0.0.1"
    finally:
        s.close()

# laptop hosts server (default)
class HostLink:
    def __init__(self, online_msg):
        self.robots = {} # connection -> ID it logged in with
        self.online_msg = online_msg
        self.boots = 0

    async def handler(self, ws):
        ip = ws.remote_address[0]
        try:
            async for m in ws:
                if ws not in self.robots:
                    self.robots[ws] = m # first message is client ID, like class server
                    log(f"robot {m!r} logged in from {ip}")
                    await ws.send(json.dumps({"type": "authenticated", "status": "ok"}))
                    continue
                print(f"           robot: {m}", flush=True)
                if self.online_msg in m:
                    self.boots += 1
                    if self.boots > 1:
                        log("!!! ROBOT RESTARTED: it lost its place in the demo. Fix the cause "
                            "(reset reason above), then rerun this script and the robot")
                got(m)
                websockets.broadcast(self.robots, f"{self.robots[ws]} {m}") # echo, like class server
        except websockets.ConnectionClosed:
            pass # robot lost power / WiFi: reported below
        finally:
            if self.robots.pop(ws, None) is not None:
                log(f"robot {ip} disconnected")

    async def send(self, text):
        if not self.robots:
            log("WARNING: no robot connected, message not delivered")
        websockets.broadcast(self.robots, f"PARTNER {text}")

# connect to an existing server
class ClientLink:
    def __init__(self, ws):
        self.ws = ws

    async def send(self, text):
        await self.ws.send(text)

async def wait_for(text):
    log(f"waiting for {text!r}")
    while not any(text in m for m in heard):
        new_msg.clear()
        await new_msg.wait()
    log(f"heard {text!r}")

async def send(link, text, signal):
    log(f"SIGNAL: {signal} -> sending {text!r}")
    await link.send(text)

async def enter(prompt):
    log(prompt)
    await asyncio.get_running_loop().run_in_executor(None, sys.stdin.readline)

async def play_bot1(link, msg, a):
    log("power on the robot (battery is fine) and put it at the upper left start")
    await wait_for(msg["MSG_ONLINE"])
    await enter("robot is online and waiting. Press Enter to start the demo")
    log(f"Bot 1 'drives' to Bot 2, turns, finds blue ({a.blue_s} s)")
    await asyncio.sleep(a.blue_s)
    await send(link, msg["MSG_BLUE_FOUND"], "Bot 1 on blue lane")
    await wait_for(msg["MSG_RED_FOUND"])
    await asyncio.sleep(a.ack_s)
    await send(link, msg["MSG_ACK"], "Bot 1 ack, taking yellow")
    log(f"Bot 1 'follows' yellow and returns home ({a.yellow_s} s)")
    await asyncio.sleep(a.yellow_s)
    await send(link, msg["MSG_BOT1_RETURNED"], "Bot 1 home")
    await wait_for(msg["MSG_BOT2_RETURNED"])
    log("SIGNAL: Bot 1 acks Bot 2 home. Demo complete")

async def play_bot2(link, msg, a):
    log("power on the robot at the lower left start: it starts by itself once online")
    await wait_for(msg["MSG_ONLINE"])
    await wait_for(msg["MSG_BLUE_FOUND"])
    log(f"SIGNAL: Bot 2 starting, 'drives' to the red lane ({a.red_s} s)")
    await asyncio.sleep(a.red_s)
    await send(link, msg["MSG_RED_FOUND"], "Bot 2 on red lane")
    await wait_for(msg["MSG_ACK"])
    await wait_for(msg["MSG_BOT1_RETURNED"])
    log(f"Bot 2 'follows' yellow and returns home ({a.yellow_s} s)")
    await asyncio.sleep(a.yellow_s)
    await send(link, msg["MSG_BOT2_RETURNED"], "Bot 2 home")
    log("Demo complete (robot should flash twice to ack)")

async def main(a):
    msg = read_messages()
    for name in ("MSG_ONLINE", "MSG_BLUE_FOUND", "MSG_RED_FOUND", "MSG_ACK",
                 "MSG_BOT1_RETURNED", "MSG_BOT2_RETURNED"):
        if name not in msg:
            sys.exit(f"{name} not found in {HEADER} (commented out?)")
        print(f"  {name:18} = {msg[name]!r}")
    play = play_bot1 if a.role == "bot1" else play_bot2

    if a.server is None:
        link = HostLink(msg["MSG_ONLINE"])
        try:
            server = await websockets.serve(link.handler, "0.0.0.0", a.port)
        except OSError:
            sys.exit(f"port {a.port} is in use: is another copy of this script still running? "
                     "Close it (Ctrl+C) first")
        async with server:
            log(f"hosting the server on this laptop: ws://{wifi_ip()}:{a.port}/ws")
            use = re.search(r'USE_LAPTOP_SERVER\s*=\s*(\w+)', HEADER.read_text())
            if msg.get("LAPTOP_IP") != wifi_ip() or not use or use.group(1) != "true":
                log(f"  WARNING: include/joint_demo_track.h needs USE_LAPTOP_SERVER = true and "
                    f"LAPTOP_IP \"{wifi_ip()}\" (laptop IP changed?), then reflash")
            await play(link, msg, a)
            await asyncio.sleep(1) # let the last message go out
        return

    async with websockets.connect(a.server) as ws:
        await ws.send(a.id) # first message must be an approved client ID
        log(f"connected to {a.server} as {a.id!r}, playing {a.role}")

        async def listen():
            async for m in ws:
                print(f"           server: {m}", flush=True)
                got(m)

        listener = asyncio.create_task(listen())
        player = asyncio.create_task(play(ClientLink(ws), msg, a))
        await asyncio.wait({listener, player}, return_when=asyncio.FIRST_COMPLETED)
        if not player.done():
            player.cancel()
            sys.exit("server closed the connection. If the robot logged in with the same ID, "
                     "it kicked this script off: run without --server instead")
        await asyncio.sleep(1)
        listener.cancel()

if __name__ == "__main__":
    p = argparse.ArgumentParser(description="Fake companion bot for the joint track demo")
    p.add_argument("role", choices=["bot1", "bot2"], help="which bot the SCRIPT plays (the other team's)")
    p.add_argument("--port", type=int, default=8765, help="port when hosting the server")
    p.add_argument("--server", help="connect to this server instead of hosting, e.g. ws://10.5.9.24:80/ws")
    p.add_argument("--id", default="BITBANGER123", help="login ID with --server (not the robot's)")
    p.add_argument("--blue-s", type=float, default=5, help="bot1: time before 'blue lane found'")
    p.add_argument("--ack-s", type=float, default=1, help="bot1: time from 'red lane found' to ack")
    p.add_argument("--red-s", type=float, default=8, help="bot2: time from start to 'red lane found'")
    p.add_argument("--yellow-s", type=float, default=15, help="time to follow yellow and get home")
    try:
        asyncio.run(main(p.parse_args()))
    except KeyboardInterrupt:
        pass
