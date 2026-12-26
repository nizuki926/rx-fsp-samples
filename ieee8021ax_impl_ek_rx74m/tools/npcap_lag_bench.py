#!/usr/bin/env python3
"""Windows Npcap two-port LACP peer and paced IPv4/UDP echo benchmark.

Pass only the two dedicated EK-RX74M adapters. Requires Npcap.
No Windows interface addresses or routes are changed.
"""
import argparse
import ctypes as C
import os
import struct
import threading
import time
from collections import Counter

BOARD = bytes.fromhex("02744d000001")
SYSTEM = bytes.fromhex("02744dbb0001")
SLOW = bytes.fromhex("0180c2000002")
ZERO = (0, bytes(6), 0, 0, 0, 0)

def info(i, kind):
    return bytes((kind, 20)) + struct.pack("!H6sHHHB3x", *i)

def checksum(b):
    if len(b) % 2: b += b"\0"
    n = sum(struct.unpack("!%dH" % (len(b)//2), b))
    while n >> 16: n = (n & 65535) + (n >> 16)
    return ~n & 65535

class Header(C.Structure):
    _fields_ = [("sec", C.c_int32), ("usec", C.c_int32),
                ("caplen", C.c_uint32), ("len", C.c_uint32)]

class Queue(C.Structure):
    _fields_ = [("maxlen", C.c_uint), ("len", C.c_uint), ("buffer", C.c_void_p)]

class Bpf(C.Structure):
    _fields_ = [("len", C.c_uint), ("insns", C.c_void_p)]

class Pcap:
    def __init__(self):
        self.dll_dir = os.add_dll_directory(r"C:\Windows\System32\Npcap")
        self.p = p = C.CDLL(r"C:\Windows\System32\Npcap\wpcap.dll")
        def bind(name, args, result):
            f = getattr(p, name); f.argtypes=args; f.restype=result
        V=C.c_void_p; I=C.c_int; S=C.c_char_p; U=C.c_uint
        bind("pcap_open_live",[S,I,I,I,S],V)
        bind("pcap_close",[V],None)
        bind("pcap_geterr",[V],S)
        bind("pcap_setnonblock",[V,I,S],I)
        bind("pcap_setmintocopy",[V,I],I)
        bind("pcap_compile",[V,C.POINTER(Bpf),S,I,C.c_uint32],I)
        bind("pcap_setfilter",[V,C.POINTER(Bpf)],I)
        bind("pcap_freecode",[C.POINTER(Bpf)],None)
        bind("pcap_next_ex",[V,C.POINTER(C.POINTER(Header)),C.POINTER(V)],I)
        bind("pcap_sendpacket",[V,S,I],I)
        bind("pcap_sendqueue_alloc",[U],C.POINTER(Queue))
        bind("pcap_sendqueue_destroy",[C.POINTER(Queue)],None)
        bind("pcap_sendqueue_queue",[C.POINTER(Queue),C.POINTER(Header),V],I)
        bind("pcap_sendqueue_transmit",[V,C.POINTER(Queue),I],U)
        bind("pcap_stats",[V,V],I)
    def open(self, guid):
        err=C.create_string_buffer(256)
        h=self.p.pcap_open_live((r"\Device\NPF_"+guid).encode(),65535,1,1,err)
        if not h: raise RuntimeError(err.value.decode(errors="replace"))
        return h

class Port:
    def __init__(self, cap, guid, number):
        self.cap=cap; self.p=cap.p; self.number=number
        self.rx=cap.open(guid); self.tx=cap.open(guid)
        err=C.create_string_buffer(256)
        if self.p.pcap_setnonblock(self.rx,1,err) < 0: raise RuntimeError(err.value)
        self.p.pcap_setmintocopy(self.rx,0)
        bpf=Bpf()
        if self.p.pcap_compile(self.rx,C.byref(bpf),
            b"ether src 02:74:4d:00:00:01 and (ether proto 0x8809 or ether proto 0x0800)",1,0xffffffff)<0:
            raise RuntimeError(self.p.pcap_geterr(self.rx))
        try:
            if self.p.pcap_setfilter(self.rx,C.byref(bpf))<0: raise RuntimeError(self.p.pcap_geterr(self.rx))
        finally: self.p.pcap_freecode(C.byref(bpf))
        self.queue=self.p.pcap_sendqueue_alloc(256*1024)
        if not self.queue: raise MemoryError()
        self.peer=ZERO; self.first=0.; self.last_rx=0.; self.last_tx=0.
        self.seen=set(); self.duplicates=0; self.reordered=0; self.last_seq={}
        self.frames=0; self.bytes=0; self.error=None; self.invalid=0
        self.lacp_events=[]
    def actor(self, now):
        state=7
        if self.first and now-self.first>=2:
            state |= 8
            if self.peer[5]&8: state |= 16
            if self.peer[5]&16: state |= 32
        return (32768,SYSTEM,7,32768,self.number,state)
    def control(self, now):
        if now-self.last_tx < 1: return
        f=SLOW+SYSTEM+bytes.fromhex("88090102")+info(self.actor(now),1)+info(self.peer,2)
        f+=bytes((3,16))+bytes(14)+bytes(52)
        if self.p.pcap_sendpacket(self.tx,f,len(f))<0:
            raise RuntimeError(self.p.pcap_geterr(self.tx))
        self.last_tx=now
    def receive(self, stop, nonce, expected=None):
        hdr=C.POINTER(Header)(); data=C.c_void_p()
        try:
            while not stop.is_set():
                result=self.p.pcap_next_ex(self.rx,C.byref(hdr),C.byref(data))
                if result==0: time.sleep(.0002); continue
                if result<0: raise RuntimeError(self.p.pcap_geterr(self.rx))
                size=hdr.contents.caplen
                if size<66: continue
                f=C.string_at(data,size)
                now=time.monotonic()
                if f[12:15]==bytes.fromhex("880901") and len(f)>=58:
                    actor=struct.unpack_from("!H6sHHHB",f,18)
                    if actor[:5]!=self.peer[:5]: self.first=now
                    self.peer=actor; self.last_rx=now
                    self.lacp_events.append((now, actor[5]))
                    continue
                if f[12:14]!=b"\x08\x00" or f[23]!=17: continue
                off=14+(f[14]&15)*4
                if off<34 or len(f)<off+32 or f[off:off+2]!=b"\xc0\x00": continue
                if f[off+8:off+24]!=b"LAGTEST1"+nonce: continue
                key=struct.unpack_from("!II",f,off+24)
                flow,seq=key
                if expected is not None and (flow >= len(expected) or len(f) != len(expected[flow]) or
                    f[:62] != expected[flow][:62] or f[66:] != expected[flow][66:]):
                    self.invalid+=1
                    continue
                if key in self.seen: self.duplicates+=1; continue
                self.seen.add(key); self.frames+=1; self.bytes+=len(f)
                flow,seq=key
                if seq<self.last_seq.get(flow,-1): self.reordered+=1
                self.last_seq[flow]=seq
        except Exception as e: self.error=repr(e)
    def close(self):
        self.p.pcap_sendqueue_destroy(self.queue)
        self.p.pcap_close(self.rx); self.p.pcap_close(self.tx)

def echo_hash(src, dst):
    h=2166136261
    for b in SYSTEM+BOARD+dst+src:
        h=((h^b)*16777619)&0xffffffff
    h=((h^(h>>16))*0x7feb352d)&0xffffffff
    h=((h^(h>>15))*0x846ca68b)&0xffffffff
    return h^(h>>16)


def flow_addresses():
    pools=[[],[]]
    occupied=set()
    for key in range(256):
        src=bytes((10,74,0,key))
        dst=bytes((10,75,0,(key*37)&255))
        h=echo_hash(src,dst)
        bucket=h&255
        egress=(h>>8)&1
        if bucket in occupied or len(pools[egress])==32:
            continue
        pools[egress].append((src,dst))
        occupied.add(bucket)
    assert all(len(pool)==32 for pool in pools)
    # Balance both links on ingress and egress while still exercising
    # cross-port buffer transfer on half of the echo flows.
    return [pools[(flow>>1)&1][(flow//4)*2+(flow&1)] for flow in range(64)]


ADDRESSES=flow_addresses()


def template(flow, size, nonce):
    src,dst=ADDRESSES[flow]
    udp=struct.pack("!HHHH",40000+flow,49152,size+8,0)
    ip=struct.pack("!BBHHHBBH4s4s",0x45,0,20+8+size,0,0,64,17,0,src,dst)
    ip=ip[:10]+struct.pack("!H",checksum(ip))+ip[12:]
    return bytearray(BOARD+SYSTEM+b"\x08\x00"+ip+udp+b"LAGTEST1"+nonce+
                     struct.pack("!II",flow,0)+bytes((flow * 7 + i) & 255 for i in range(size-24)))

def expected_echo(frame):
    frame = bytearray(frame)
    frame[:6], frame[6:12] = frame[6:12], frame[:6]
    frame[26:30], frame[30:34] = frame[30:34], frame[26:30]
    frame[34:36], frame[36:38] = frame[36:38], frame[34:36]
    return bytes(frame)


def send_load(port, frames, rate, total, start, end, result):
    # Each worker owns its port's TX handle and its half of the flow IDs.
    pointers=[(C.c_ubyte*len(f)).from_buffer(f) for f in frames]
    header=Header(0,0,len(frames[0]),len(frames[0]))
    sent=set()
    errors=0
    packet=0
    try:
        while True:
            now=time.monotonic()
            if now>=end:
                break
            port.control(now)
            due=min(total, int((now-start)*rate)+1) if now>=start else 0
            target=(due+2-port.number)//2
            if target<=packet:
                time.sleep(.0003)
                continue
            port.queue.contents.len=0
            batch=[]
            for _ in range(min(target-packet,128)):
                local_flow=packet%len(frames)
                seq=packet//len(frames)
                struct.pack_into("!I",frames[local_flow],62,seq)
                if port.p.pcap_sendqueue_queue(port.queue,C.byref(header),pointers[local_flow])<0:
                    raise RuntimeError("send queue full")
                batch.append((local_flow*2+port.number-1,seq))
                packet+=1
            expected=port.queue.contents.len
            written=port.p.pcap_sendqueue_transmit(port.tx,port.queue,0)
            count=min(len(batch),written//(C.sizeof(Header)+header.len))
            if written!=expected:
                errors+=len(batch)-count
            sent.update(batch[:count])
    except Exception as error:
        result['error']=repr(error)
    result.update(sent=sent, errors=errors)


def main():
    ap=argparse.ArgumentParser()
    ap.add_argument("guids",nargs=2,help="Npcap interface GUIDs, dedicated board links only")
    ap.add_argument("--seconds",type=float,default=15)
    ap.add_argument("--rate",type=int,default=11000,help="Total offered frames/s across both ports")
    ap.add_argument("--payload",type=int,default=1400)
    a=ap.parse_args()
    if a.guids[0]==a.guids[1] or a.seconds<=0 or a.rate<=0 or not 24<=a.payload<=1472: ap.error("invalid parameters")
    cap=Pcap(); ports=[]; threads=[]; stop=threading.Event(); nonce=os.urandom(8)
    frames=[template(i,a.payload,nonce) for i in range(64)]
    expected=[expected_echo(f) for f in frames]
    try:
        for n,g in enumerate(a.guids,1): ports.append(Port(cap,g,n))
        for p in ports:
            t=threading.Thread(target=p.receive,args=(stop,nonce,expected),daemon=True); t.start(); threads.append(t)
        deadline=time.monotonic()+20
        while time.monotonic()<deadline:
            now=time.monotonic()
            for p in ports: p.control(now)
            if all(p.peer[5]&32 and now-p.last_rx<3 for p in ports): break
            time.sleep(.01)
        else: raise RuntimeError("LACP did not converge: "+str([p.peer for p in ports]))
        print("LACP synchronized", [hex(p.peer[5]) for p in ports],flush=True)
        start=time.monotonic()+1.1
        end=start+a.seconds
        outcomes=[{},{}]
        total=max(1,int(a.seconds*a.rate))
        senders=[threading.Thread(target=send_load,args=(port,frames[n::2],a.rate,total,start,end,outcomes[n]))
                 for n,port in enumerate(ports)]
        for sender in senders:
            sender.start()
        for sender in senders:
            sender.join()
        if any('error' in outcome for outcome in outcomes):
            raise RuntimeError([o.get('error') for o in outcomes])
        print("submitted per port",[len(o['sent']) for o in outcomes],flush=True)
        sent=outcomes[0]['sent'] | outcomes[1]['sent']
        errors=sum(o['errors'] for o in outcomes)
        time.sleep(1)
        stop.set()
        for t in threads: t.join()
        for p in ports:
            previous=[(t, state) for t, state in p.lacp_events if t <= start]
            during=[(t, state) for t, state in p.lacp_events if start < t <= end]
            events=previous[-1:] + during
            states=sorted({f'{state:02X}' for _, state in events})
            times=[t for t, _ in events]+[end]
            max_gap=max((b-a for a,b in zip(times,times[1:])), default=a.seconds)
            print("lacp port",p.number,"start",f'{previous[-1][1]:02X}' if previous else 'none',
                  "pdus",len(during),"states",','.join(states),"max_gap_s",round(max_gap,3),flush=True)
        seen=set().union(*(p.seen for p in ports))
        valid=seen & sent
        size=14+20+8+a.payload
        for p in ports:
            stats=(C.c_uint*8)()
            cap.p.pcap_stats(p.rx,stats)
            print("port",p.number,"frames",p.frames,"capture",list(stats)[:3],"invalid_echo",p.invalid,"error",p.error,flush=True)
        print("sent",len(sent),"received",len(valid),"lost",len(sent-seen),
              "duplicates",sum(p.duplicates for p in ports)+sum(len(p.seen) for p in ports)-len(seen),"reordered",sum(p.reordered for p in ports),
              "send_errors",errors,"frame_Mbps",round(len(valid)*size*8/a.seconds/1e6,3),flush=True)
    finally:
        stop.set()
        for t in threads: t.join(timeout=2)
        for p in ports: p.close()

if __name__=="__main__": main()
