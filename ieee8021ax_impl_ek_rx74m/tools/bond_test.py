#!/usr/bin/env python3
"""Exercise a Linux 802.3ad bond against the EK-RX74M diagnostic echo."""
import argparse
import collections
import fcntl
import os
import select
import socket
import struct
import threading
import time
from contextlib import ExitStack
from types import SimpleNamespace
from pathlib import Path



BOARD = bytes.fromhex("02744d000001")
SYSTEM = bytes.fromhex("02744daa0001")


def checksum(data):
    if len(data) & 1:
        data += b"\0"
    n = sum(struct.unpack("!%dH" % (len(data) // 2), data))
    while n >> 16:
        n = (n & 65535) + (n >> 16)
    return (~n) & 65535


class Mii:
    """Linux SIOCxMII ioctls, supported by the ax88179_178a driver."""
    def __init__(self, name):
        self.name = name.encode().ljust(16, b"\0")
        self.sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        self.phy = self.ioctl(0x8947)[0]

    def ioctl(self, cmd, reg=0, value=0):
        data = bytearray(self.name + struct.pack("=HHHH", getattr(self, "phy", 0), reg, value, 0) + bytes(16))
        fcntl.ioctl(self.sock.fileno(), cmd, data, True)
        return struct.unpack_from("=HHHH", data, 16)

    def read(self, reg):
        return self.ioctl(0x8948, reg)[3]

    def write(self, reg, value):
        self.ioctl(0x8949, reg, value)

    def close(self):
        self.sock.close()


class Traffic:
    def __init__(self, payload_size=120):
        self.payload_size = payload_size
        self.nonce = os.urandom(8)
        self.sent = set()
        self.received = set()
        self.duplicates = 0
        self.ports = collections.Counter()
        self.last_seq = {}
        self.reordered = 0
        self.flow_ports = collections.defaultdict(set)
        self.start = time.monotonic()
        self.bytes = 0
        self.port_bytes = collections.Counter()
        self.send_errors = 0

    def frame(self, flow, seq):
        src = bytes((10, 74, (flow >> 8) & 255, flow & 255))
        dst = bytes((10, 75, (flow >> 8) & 255, ((flow * 37) ^ (flow >> 2)) & 255))
        payload = b"LAGTEST1" + self.nonce + struct.pack("!II", flow, seq) + bytes(self.payload_size - 24)
        udp = struct.pack("!HHHH", 40000 + flow % 20000, 49152, 8 + len(payload), 0)
        ip = struct.pack("!BBHHHBBH4s4s", 0x45, 0, 20 + len(udp) + len(payload),
                         seq & 65535, 0, 64, 17, 0, src, dst)
        ip = ip[:10] + struct.pack("!H", checksum(ip)) + ip[12:]
        return BOARD + SYSTEM + b"\x08\x00" + ip + udp + payload

    def send(self, port, flow, seq):
        try:
            port.sock.send(self.frame(flow, seq))
            self.sent.add((flow, seq))
        except OSError:
            self.send_errors += 1

    def receive(self, frame, port):
        if len(frame) < 66 or frame[12:14] != b"\x08\x00" or frame[23] != 17:
            return
        ihl = (frame[14] & 15) * 4
        off = 14 + ihl
        if ihl < 20 or len(frame) < off + 32 or frame[off:off+2] != b"\xc0\x00":
            return
        if frame[off+8:off+24] != b"LAGTEST1" + self.nonce:
            return
        flow, seq = struct.unpack_from("!II", frame, off + 24)
        key = (flow, seq)
        if key not in self.sent:
            return
        if key in self.received:
            self.duplicates += 1
            return
        self.received.add(key)
        self.ports[port.number] += 1
        self.flow_ports[flow].add(port.number)
        self.bytes += len(frame)
        self.port_bytes[port.number] += len(frame)
        if seq < self.last_seq.get(flow, -1):
            self.reordered += 1
        self.last_seq[flow] = seq

    def report(self):
        elapsed = time.monotonic() - self.start
        return ("sent=%d received=%d lost=%d duplicates=%d reordered=%d "
                "rx_ports=%s split_flows=%d elapsed=%.2fs" %
                (len(self.sent), len(self.received), len(self.sent-self.received),
                 self.duplicates, self.reordered, dict(self.ports),
                 sum(len(v) > 1 for v in self.flow_ports.values()), elapsed))


def state(bond):
    return Path("/proc/net/bonding", bond).read_text()


def ready(bond, n=2, timeout=20):
    end = time.monotonic()+timeout
    while time.monotonic() < end:
        s = state(bond)
        if f"Number of ports: {n}" in s and s.count("port state: 63") >= 2*n:
            return
        time.sleep(.2)
    raise RuntimeError("bond did not converge: "+state(bond))


def capture(name):
    s = socket.socket(socket.AF_PACKET, socket.SOCK_RAW, socket.htons(3))
    s.setsockopt(socket.SOL_SOCKET, socket.SO_RCVBUF, 4*1024*1024)
    s.bind((name, 0))
    s.setsockopt(263, 1, struct.pack("IHH8s", socket.if_nametoindex(name), 1, 0, bytes(8)))
    s.setblocking(False)
    return s


def send_load(tx, traffic, worker, start, end, rate, total, stop, result):
    # Each worker owns a socket on the bond and half of the flow IDs.
    frames = {flow: bytearray(traffic.frame(flow, 0)) for flow in range(worker, 64, 2)}
    packet = errors = submitted = 0
    try:
        while not stop.is_set():
            now = time.monotonic()
            if now >= end:
                break
            target = min(total, int((now-start)*rate)+1) if now >= start else 0
            target = (target+1-worker)//2
            if packet >= target:
                time.sleep(.0003)
                continue
            for _ in range(min(target-packet, 128)):
                index = 2*packet + worker
                flow, seq = index % 64, index // 64
                frame = frames[flow]
                struct.pack_into("!I", frame, 62, seq)
                key = (flow, seq)
                # Register before send so a fast echo cannot outrun registration.
                traffic.sent.add(key)
                try:
                    tx.send(frame)
                    submitted += 1
                except OSError:
                    traffic.sent.discard(key)
                    errors += 1
                packet += 1
    except Exception as error:
        result["error"] = repr(error)
    result.update(submitted=submitted, errors=errors)


def run_phase(bond, sockets, seconds, rate, payload, fault=None):
    traffic = Traffic(payload)
    outgoing = collections.Counter()
    cpu = time.process_time()
    triggered = False
    stop = threading.Event()
    workers, results = [], [{}, {}]
    with ExitStack() as resources:
        for n in range(2):
            tx = resources.enter_context(socket.socket(socket.AF_PACKET, socket.SOCK_RAW, socket.htons(0x0800)))
            tx.bind((bond, 0x0800))
            tx.setblocking(False)
            workers.append((tx, n))
        start = time.monotonic()+.05
        end = start+seconds
        total = max(1, int(seconds*rate))
        threads = [threading.Thread(target=send_load, args=(tx, traffic, n, start, end, rate, total, stop, results[n]))
                   for tx, n in workers]
        try:
            for thread in threads: thread.start()
            while time.monotonic() < end+1:
                now = time.monotonic()
                if fault and not triggered and now >= start+2:
                    fault()
                    triggered = True
                readable,_,_ = select.select(list(sockets), [], [], .001)
                for s in readable:
                    n = sockets[s]
                    for _ in range(512):
                        try:
                            f, addr = s.recvfrom(65535)
                        except BlockingIOError:
                            break
                        if addr[2] == 4:
                            if len(f) >= 58 and f[42:58] == b"LAGTEST1"+traffic.nonce:
                                outgoing[n] += 1
                        else:
                            traffic.receive(f, SimpleNamespace(number=n))
            for thread in threads: thread.join()
            if any("error" in result for result in results):
                raise RuntimeError(str(results))
            traffic.send_errors = sum(result["errors"] for result in results)
        finally:
            stop.set()
            for thread in threads:
                if thread.ident is not None: thread.join()
        drops = {}
        for s,n in sockets.items():
            _, lost = struct.unpack("II", s.getsockopt(263, 6, 8))
            drops[n] = lost
        print("submitted per worker", [result["submitted"] for result in results], flush=True)
        print(traffic.report(), "tx_ports", dict(outgoing), "capture_drops", drops, flush=True)
        print("frame_Mbps", round(traffic.bytes*8/seconds/1e6,3),
              "frame_Mbps_per_port", {n: round(b*8/seconds/1e6,3) for n,b in traffic.port_bytes.items()},
              "host_cpu_s", round(time.process_time()-cpu,3), "send_errors",traffic.send_errors, flush=True)
        return traffic, outgoing


def main():
    p=argparse.ArgumentParser()
    p.add_argument("interfaces", nargs=2)
    p.add_argument("--bond",default="bond0")
    p.add_argument("--seconds",type=float,default=10)
    p.add_argument("--rate",type=int,default=1000,help="Total offered frames/s across both workers")
    p.add_argument("--payload",type=int,default=1400)
    p.add_argument("--phy-fail",action="store_true",help="Power down and restore the second interface PHY using MII ioctls")
    a=p.parse_args()
    if a.seconds<=0 or a.rate<=0 or not 24<=a.payload<=1472: p.error("invalid traffic parameters")
    global SYSTEM
    SYSTEM=bytes.fromhex(Path("/sys/class/net",a.bond,"address").read_text().strip().replace(":",""))
    ready(a.bond)
    sockets={}
    try:
        for i,name in enumerate(a.interfaces,1): sockets[capture(name)]=i
        traffic, outgoing=run_phase(a.bond,sockets,a.seconds,a.rate,a.payload)
        if set(outgoing)!={1,2} or set(traffic.ports)!={1,2}:
            raise RuntimeError("Both directions must use both ports")
        if a.phy_fail:
            mii=Mii(a.interfaces[1]); saved=mii.read(0)
            try:
                def fail():
                    mii.write(0,saved|0x0800)
                    print("PHY power down during traffic",flush=True)
                run_phase(a.bond,sockets,8,500,120,fail)
                print("carrier",Path("/sys/class/net",a.interfaces[1],"carrier").read_text().strip(),flush=True)
                traffic, outgoing=run_phase(a.bond,sockets,3,500,120)
                if set(outgoing)!={1} or set(traffic.ports)!={1} or len(traffic.sent)!=len(traffic.received):
                    raise RuntimeError("Surviving link did not carry all traffic")
            finally:
                mii.write(0,saved|(0x0200 if saved&0x1000 else 0)); mii.close()
            ready(a.bond,timeout=30)
            print("bond recovered",flush=True)
    finally:
        for s in sockets: s.close()


if __name__=="__main__": main()

