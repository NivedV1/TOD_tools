#!/usr/bin/env python3
"""Symbolic stack/register tracker for an objdump listing.

Values are canonical strings with an optional trailing +0xNN offset, e.g.
"0xa3b75c+0x18".  Memory is keyed by such address strings, so a load
[reg+disp] resolves through whatever was last stored at that address.
At every `call`, the receiver expression in ecx is printed.
"""
import re, subprocess, sys

def parse(addr, stop):
    out = subprocess.run(["objdump","-d","-M","intel",
        f"--start-address={addr}", f"--stop-address={stop}", "TOD-GOG.exe"],
        capture_output=True, text=True).stdout
    ins = []
    for line in out.splitlines():
        m = re.match(r"\s*([0-9a-f]+):\s+(?:[0-9a-f]{2} )+\s*(.*)$", line)
        if m: ins.append((int(m.group(1),16), m.group(2).strip()))
    return ins

def clean(s):
    return re.sub(r"^(DWORD PTR|BYTE PTR|WORD PTR)\s+", "", s.strip())

def split_off(v):
    m = re.match(r"^(.*?)([+-]0x[0-9a-f]+)$", v)
    if m: return m.group(1), int(m.group(2), 16)
    return v, 0

def addr(v, disp, esp):
    base, off = split_off(v)
    if base == "esp": off += esp
    off += disp
    return f"{base}+0x{off:x}" if off else base

def main():
    start = int(sys.argv[1],16)
    stop = int(sys.argv[2],16) if len(sys.argv)>2 else start+0x3000
    ins = parse(start,stop)
    # pushes of callee-saved regs that are balanced by pops are frame saves
    pops = {}
    for _,text in ins:
        p = text.split(None,1)
        if len(p)==2 and p[0]=="pop": pops[p[1].strip()] = pops.get(p[1].strip(),0)+1
    is_save = set(); seen = {}
    for idx,(_,text) in enumerate(ins):
        p = text.split(None,1)
        if len(p)==2 and p[0]=="push":
            r = p[1].strip()
            if r in ("ebx","ebp","esi","edi") and seen.get(r,0) < pops.get(r,0):
                is_save.add(idx); seen[r] = seen.get(r,0)+1
    regs, mem, esp = {}, {}, 0
    skip_add = set()
    def ev(x):
        x = clean(x)
        if x in regs: return regs[x]
        return x
    for i,(a,text) in enumerate(ins):
        if not text: continue
        parts = text.split(None,1); op = parts[0]; rest = parts[1] if len(parts)>1 else ""
        args = [s.strip() for s in rest.split(",")] if rest else []
        if op=="push":
            esp -= 4; mem[f"esp+0x{esp:x}"] = ev(args[0])
        elif op=="pop":
            if args: regs[args[0]] = mem.pop(f"esp+0x{esp:x}", f"esp+0x{esp:x}")
            esp += 4
        elif op=="sub" and args and args[0]=="esp":
            esp -= int(args[1],16) if args[1].startswith("0x") else int(args[1])
        elif op=="add" and args and args[0]=="esp":
            if i not in skip_add:
                esp += int(args[1],16) if args[1].startswith("0x") else int(args[1])
        elif op=="mov" and len(args)==2:
            dst, src = clean(args[0]), clean(args[1])
            m = re.match(r"^\[(.*)\]$", dst)
            if m:
                inner = m.group(1)
                mm = re.match(r"^(\w+)(?:\+(0x[0-9a-f]+|\d+))?$", inner)
                if mm:
                    k = addr(ev(mm.group(1)), int(mm.group(2),16) if mm.group(2) else 0, esp)
                    mem[k] = ev(src)
            elif dst in ("ecx","eax","edx","ebx","esi","edi","ebp"):
                m2 = re.match(r"^\[(.*)\]$", src)
                if m2:
                    inner = m2.group(1)
                    mm = re.match(r"^(\w+)(?:\+(0x[0-9a-f]+|\d+))?$", inner)
                    if mm:
                        k = addr(ev(mm.group(1)), int(mm.group(2),16) if mm.group(2) else 0, esp)
                        regs[dst] = mem.get(k, k)
                    else:
                        regs[dst] = "["+inner+"]"
                else:
                    regs[dst] = ev(src)
        elif op=="lea" and len(args)==2:
            dst, src = clean(args[0]), clean(args[1])
            if dst in ("ecx","eax","edx","ebx","esi","edi","ebp"):
                m = re.match(r"^\[(.*)\]$", src)
                if m:
                    inner=m.group(1)
                    mm = re.match(r"^(\w+)(?:\+(0x[0-9a-f]+|\d+))?$", inner)
                    regs[dst] = "&"+addr(ev(mm.group(1)), int(mm.group(2),16) if mm.group(2) else 0, esp) if mm else "&"+inner
                else: regs[dst] = ev(src)
        elif op=="xor" and len(args)==2 and args[0]==args[1]:
            regs[args[0]] = "0"
        elif op=="call":
            recv = regs.get("ecx","<unset>")
            print(f"{a:#08x} call {args[0]:>14}  ecx={recv}")
            nxt=""; cnt=0
            for j in range(i+1,len(ins)):
                if not ins[j][1]: continue
                if re.match(r"^add\s+esp\b", ins[j][1]): nxt=ins[j][1]; skip_add.add(j); break
                cnt+=1
                if cnt>=5: break
            if not nxt:
                j=i-1; steps=0
                while j>=0 and steps<20:
                    t=ins[j][1]
                    if not t: j-=1; continue
                    o=t.split(None,1)[0]
                    if o in ("call","jmp","ret","pop"): break
                    if o=="push" and j not in is_save:
                        esp += 4; mem.pop(f"esp+0x{esp-4:x}",None)
                    j-=1; steps+=1
            for r in ("ecx","eax","edx"): regs.pop(r,None)

main()
