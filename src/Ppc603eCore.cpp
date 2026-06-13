#include "Ppc603eCore.hpp"
#include "BitOps.hpp"
#include <cmath>
#include <cstdio>
#include <cstring>
#include <sstream>

namespace tz {

static uint32_t bit(uint32_t v, unsigned n) { return (v >> (31 - n)) & 1u; }
static uint32_t field(uint32_t v, unsigned b, unsigned e) { return (v >> (31 - e)) & ((1u << (e - b + 1)) - 1u); }
static uint32_t rt(uint32_t op) { return (op >> 21) & 31u; }
static uint32_t ra(uint32_t op) { return (op >> 16) & 31u; }
static uint32_t rb(uint32_t op) { return (op >> 11) & 31u; }
static uint32_t xo(uint32_t op) { return (op >> 1) & 0x3ffu; }
static bool rc(uint32_t op) { return (op & 1u) != 0; }
static uint32_t uimm(uint32_t op) { return op & 0xffffu; }
static int32_t simm(uint32_t op) { return int16_t(op & 0xffffu); }

bool PpcBatEntry::Translate(uint32_t ea, bool supervisor, bool instr, uint32_t& pa) const {
    const bool validSupervisor = (upper & 0x00000002u) != 0;
    const bool validUser = (upper & 0x00000001u) != 0;
    if ((supervisor && !validSupervisor) || (!supervisor && !validUser)) return false;
    const uint32_t bepi = upper & 0xfffe0000u;
    const uint32_t bl = (upper >> 2) & 0x7ffu;
    const uint32_t blockMask = 0x0001ffffu | (bl << 17);
    if ((ea & ~blockMask) != bepi) return false;
    (void)instr;
    const uint32_t brpn = lower & 0xfffe0000u;
    pa = brpn | (ea & blockMask);
    return true;
}

Ppc603eCore::Ppc603eCore(EmuBus& b) : bus(b) { tlb.reserve(64); }

void Ppc603eCore::Reset(uint32_t pc) {
    s = Ppc603eState{};
    s.msr = 0x00000040u;
    s.pc = pc;
    s.npc = pc + 4;
    s.dec = 0xffffffffu;
    tlb.clear();
    externalIrq = false;
    traceEnabled = false;
}

void Ppc603eCore::Run(uint32_t instructionCount) {
    for (uint32_t i = 0; i < instructionCount && !s.halted; ++i) Step();
}

void Ppc603eCore::Step() {
    if (s.halted) return;
    if (externalIrq && (s.msr & 0x00008000u)) { RaiseException(PpcException::External); return; }
    const uint32_t pcNow = s.pc;
    const uint32_t op = bus.Read32(TranslateInstruction(pcNow));
    s.pc = s.npc;
    s.npc = s.npc + 4;
    Execute(op);
    s.gpr[0] = s.gpr[0];
    UpdateTimebaseAndDecrementer();
    if (traceEnabled) RaiseException(PpcException::Trace);
}

void Ppc603eCore::UpdateTimebaseAndDecrementer() {
    ++s.timebase;
    if (s.dec != 0) {
        --s.dec;
        if (s.dec == 0 && (s.msr & 0x00008000u)) RaiseException(PpcException::Decrementer);
    }
}

void Ppc603eCore::RaiseException(PpcException ex, uint32_t srr1Bits) {
    s.srr0 = s.pc;
    s.srr1 = (s.msr & 0xffff0000u) | srr1Bits;
    s.msr &= ~0x00008000u; // EE off
    s.msr &= ~0x00000030u; // IR/DR off
    s.pc = static_cast<uint32_t>(ex);
    s.npc = s.pc + 4;
}

void Ppc603eCore::SetExternalInterrupt(bool level) { externalIrq = level; }
void Ppc603eCore::SetTrace(bool enabled) { traceEnabled = enabled; }
void Ppc603eCore::AddTlbEntry(const PpcTlbEntry& entry) { if (tlb.size() >= 64) tlb.erase(tlb.begin()); tlb.push_back(entry); }
void Ppc603eCore::InvalidateTlbEa(uint32_t ea) { for (auto& e: tlb) if ((ea & e.mask) == e.eaBase) e.valid = false; }
void Ppc603eCore::InvalidateAllTlb() { for (auto& e: tlb) e.valid = false; }

uint32_t Ppc603eCore::TranslateInstruction(uint32_t ea) {
    if ((s.msr & 0x00000020u) == 0) return ea;
    const bool supervisor = (s.msr & 0x00004000u) != 0;
    uint32_t pa = 0;
    for (const auto& b: s.ibat) if (b.Translate(ea, supervisor, true, pa)) return pa;
    for (const auto& e: tlb) if (e.valid && e.exec && (ea & e.mask) == e.eaBase) return e.paBase | (ea & ~e.mask);
    s.dar = ea; RaiseException(PpcException::ISI); return ea;
}

uint32_t Ppc603eCore::TranslateData(uint32_t ea, bool write) {
    if ((s.msr & 0x00000010u) == 0) return ea;
    const bool supervisor = (s.msr & 0x00004000u) != 0;
    uint32_t pa = 0;
    for (const auto& b: s.dbat) if (b.Translate(ea, supervisor, false, pa)) return pa;
    for (const auto& e: tlb) {
        if (e.valid && (ea & e.mask) == e.eaBase && (!write || e.write)) return e.paBase | (ea & ~e.mask);
    }
    s.dar = ea; s.dsisr = write ? 0x02000000u : 0x40000000u; RaiseException(PpcException::DSI); return ea;
}

uint8_t Ppc603eCore::Read8(uint32_t ea) { return bus.Read8(TranslateData(ea, false)); }
uint16_t Ppc603eCore::Read16(uint32_t ea) { return bus.Read16(TranslateData(ea, false)); }
uint32_t Ppc603eCore::Read32(uint32_t ea) { return bus.Read32(TranslateData(ea, false)); }
void Ppc603eCore::Write8(uint32_t ea, uint8_t v) { bus.Write8(TranslateData(ea, true), v); }
void Ppc603eCore::Write16(uint32_t ea, uint16_t v) { bus.Write16(TranslateData(ea, true), v); }
void Ppc603eCore::Write32(uint32_t ea, uint32_t v) { bus.Write32(TranslateData(ea, true), v); }

void Ppc603eCore::SetCRField(unsigned f, uint8_t v) { const unsigned sh = 28 - f*4; s.cr = (s.cr & ~(0xfu << sh)) | ((uint32_t(v)&0xfu) << sh); }
uint8_t Ppc603eCore::GetCRField(unsigned f) const { return uint8_t((s.cr >> (28 - f*4)) & 0xfu); }
void Ppc603eCore::SetCR0(uint32_t value) {
    uint8_t cr0 = 0;
    if (int32_t(value) < 0) cr0 |= 0x8;
    else if (value > 0) cr0 |= 0x4;
    else cr0 |= 0x2;
    if (s.xer & 0x80000000u) cr0 |= 0x1;
    SetCRField(0, cr0);
}

bool Ppc603eCore::BranchCondition(uint32_t bo, uint32_t bi) {
    bool ctrOk = true;
    bool condOk = true;
    if ((bo & 0x04u) == 0) { --s.ctr; ctrOk = ((s.ctr != 0) == ((bo & 0x02u) == 0)); }
    if ((bo & 0x10u) == 0) { const bool bitval = ((s.cr >> (31 - bi)) & 1u) != 0; condOk = (bitval == ((bo & 0x08u) != 0)); }
    return ctrOk && condOk;
}

uint32_t Ppc603eCore::GetSPR(uint32_t spr) const {
    switch (spr) {
    case 1: return s.xer; case 8: return s.lr; case 9: return s.ctr; case 18: return s.dsisr; case 19: return s.dar;
    case 22: return 0x00030000u; // DEC-compatible PVR-ish placeholder for 603e study
    case 26: return s.srr0; case 27: return s.srr1; case 272: case 273: case 274: case 275: return s.sprg[spr-272];
    case 284: return s.timebase & 0xffffffffu; case 285: return uint32_t(s.timebase >> 32); case 287: return s.dec;
    case 528: return s.ibat[0].upper; case 529: return s.ibat[0].lower; case 530: return s.ibat[1].upper; case 531: return s.ibat[1].lower;
    case 532: return s.ibat[2].upper; case 533: return s.ibat[2].lower; case 534: return s.ibat[3].upper; case 535: return s.ibat[3].lower;
    case 536: return s.dbat[0].upper; case 537: return s.dbat[0].lower; case 538: return s.dbat[1].upper; case 539: return s.dbat[1].lower;
    case 540: return s.dbat[2].upper; case 541: return s.dbat[2].lower; case 542: return s.dbat[3].upper; case 543: return s.dbat[3].lower;
    default: return 0;
    }
}

void Ppc603eCore::SetSPR(uint32_t spr, uint32_t value) {
    switch (spr) {
    case 1: s.xer = value; break; case 8: s.lr = value; break; case 9: s.ctr = value; break; case 18: s.dsisr = value; break; case 19: s.dar = value; break;
    case 26: s.srr0 = value; break; case 27: s.srr1 = value; break; case 272: case 273: case 274: case 275: s.sprg[spr-272] = value; break;
    case 287: s.dec = value; break;
    case 528: s.ibat[0].upper = value; break; case 529: s.ibat[0].lower = value; break; case 530: s.ibat[1].upper = value; break; case 531: s.ibat[1].lower = value; break;
    case 532: s.ibat[2].upper = value; break; case 533: s.ibat[2].lower = value; break; case 534: s.ibat[3].upper = value; break; case 535: s.ibat[3].lower = value; break;
    case 536: s.dbat[0].upper = value; break; case 537: s.dbat[0].lower = value; break; case 538: s.dbat[1].upper = value; break; case 539: s.dbat[1].lower = value; break;
    case 540: s.dbat[2].upper = value; break; case 541: s.dbat[2].lower = value; break; case 542: s.dbat[3].upper = value; break; case 543: s.dbat[3].lower = value; break;
    default: break;
    }
}

void Ppc603eCore::Execute(uint32_t op) {
    const uint32_t opc = op >> 26;
    const uint32_t rD = rt(op), rA = ra(op), rB = rb(op);
    switch (opc) {
    case 3: { // twi minimal
        const int32_t a = int32_t(s.gpr[rA]); const int32_t b = simm(op); const uint32_t to = rD;
        bool trap = ((to&16)&&a<b)||((to&8)&&a>b)||((to&4)&&a==b)||((to&2)&&uint32_t(a)<uint32_t(b))||((to&1)&&uint32_t(a)>uint32_t(b));
        if (trap) RaiseException(PpcException::Program); break;
    }
    case 7: s.gpr[rD] = s.gpr[rA] * uint32_t(simm(op)); if (rD){} break; // mulli
    case 8: { uint32_t v = s.gpr[rA] - uint32_t(simm(op)); s.gpr[rD]=v; SetCR0(v); break; } // subfic approximated CR
    case 10: { // cmpli
        uint32_t bf=(op>>23)&7, a=s.gpr[rA], b=uimm(op); uint8_t c=(a<b)?8:(a>b)?4:2; SetCRField(bf,c); break;
    }
    case 11: { uint32_t bf=(op>>23)&7; int32_t a=int32_t(s.gpr[rA]), b=simm(op); uint8_t c=(a<b)?8:(a>b)?4:2; SetCRField(bf,c); break; }
    case 12: s.gpr[rD] = s.gpr[rA] + uint32_t(simm(op)); SetCR0(s.gpr[rD]); break; // addic
    case 13: s.gpr[rD] = s.gpr[rA] + uint32_t(simm(op)); SetCR0(s.gpr[rD]); break; // addic.
    case 14: s.gpr[rD] = (rA ? s.gpr[rA] : 0) + uint32_t(simm(op)); break; // addi/li
    case 15: s.gpr[rD] = (rA ? s.gpr[rA] : 0) + (uint32_t(op & 0xffffu) << 16); break; // addis/lis
    case 16: { // bc
        uint32_t bo=(op>>21)&31, bi=(op>>16)&31; int32_t bd = int16_t(op & 0xfffcu); uint32_t target = (op&2) ? uint32_t(bd) : s.pc - 4 + uint32_t(bd);
        if (op&1) s.lr = s.npc;
        if (BranchCondition(bo,bi)) { s.pc = target; s.npc = target + 4; } break;
    }
    case 17: RaiseException(PpcException::SystemCall); break;
    case 18: { int32_t li = sign26(op & 0x03fffffcu); uint32_t target = (op&2) ? uint32_t(li) : s.pc - 4 + uint32_t(li); if (op&1) s.lr = s.npc; s.pc=target; s.npc=target+4; break; }
    case 19: ExecuteOpcode19(op); break;
    case 20: { // rlwimi
        uint32_t sh=(op>>11)&31, mb=(op>>6)&31, me=(op>>1)&31; uint32_t m=mask32(mb,me); uint32_t rot=rotl32(s.gpr[rD],sh); s.gpr[rA]=(s.gpr[rA]&~m)|(rot&m); if(rc(op))SetCR0(s.gpr[rA]); break;
    }
    case 21: { uint32_t sh=(op>>11)&31, mb=(op>>6)&31, me=(op>>1)&31; uint32_t v=rotl32(s.gpr[rD],sh)&mask32(mb,me); s.gpr[rA]=v; if(rc(op))SetCR0(v); break; }
    case 23: { uint32_t mb=(op>>6)&31, me=(op>>1)&31; uint32_t sh=s.gpr[rB]&31; uint32_t v=rotl32(s.gpr[rD],sh)&mask32(mb,me); s.gpr[rA]=v; if(rc(op))SetCR0(v); break; }
    case 24: s.gpr[rA] = s.gpr[rD] | uimm(op); break;
    case 25: s.gpr[rA] = s.gpr[rD] | (uimm(op) << 16); break;
    case 26: s.gpr[rA] = s.gpr[rD] ^ uimm(op); break;
    case 27: s.gpr[rA] = s.gpr[rD] ^ (uimm(op) << 16); break;
    case 28: s.gpr[rA] = s.gpr[rD] & uimm(op); SetCR0(s.gpr[rA]); break;
    case 29: s.gpr[rA] = s.gpr[rD] & (uimm(op) << 16); SetCR0(s.gpr[rA]); break;
    case 31: ExecuteOpcode31(op); break;
    case 32: s.gpr[rD]=Read32(s.gpr[rA]+simm(op)); break;
    case 33: { uint32_t ea=s.gpr[rA]+simm(op); s.gpr[rD]=Read32(ea); s.gpr[rA]=ea; break; }
    case 34: s.gpr[rD]=Read8(s.gpr[rA]+simm(op)); break;
    case 35: { uint32_t ea=s.gpr[rA]+simm(op); s.gpr[rD]=Read8(ea); s.gpr[rA]=ea; break; }
    case 36: Write32(s.gpr[rA]+simm(op),s.gpr[rD]); break;
    case 37: { uint32_t ea=s.gpr[rA]+simm(op); Write32(ea,s.gpr[rD]); s.gpr[rA]=ea; break; }
    case 38: Write8(s.gpr[rA]+simm(op),uint8_t(s.gpr[rD])); break;
    case 39: { uint32_t ea=s.gpr[rA]+simm(op); Write8(ea,uint8_t(s.gpr[rD])); s.gpr[rA]=ea; break; }
    case 40: s.gpr[rD]=Read16(s.gpr[rA]+simm(op)); break;
    case 41: { uint32_t ea=s.gpr[rA]+simm(op); s.gpr[rD]=Read16(ea); s.gpr[rA]=ea; break; }
    case 42: s.gpr[rD]=uint32_t(int16_t(Read16(s.gpr[rA]+simm(op)))); break;
    case 43: { uint32_t ea=s.gpr[rA]+simm(op); s.gpr[rD]=uint32_t(int16_t(Read16(ea))); s.gpr[rA]=ea; break; }
    case 44: Write16(s.gpr[rA]+simm(op),uint16_t(s.gpr[rD])); break;
    case 45: { uint32_t ea=s.gpr[rA]+simm(op); Write16(ea,uint16_t(s.gpr[rD])); s.gpr[rA]=ea; break; }
    case 46: { uint32_t ea=s.gpr[rA]+simm(op); for(uint32_t r=rD;r<32;r++,ea+=4)s.gpr[r]=Read32(ea); break; }
    case 47: { uint32_t ea=s.gpr[rA]+simm(op); for(uint32_t r=rD;r<32;r++,ea+=4)Write32(ea,s.gpr[r]); break; }
    case 48: { uint32_t bits=Read32(s.gpr[rA]+simm(op)); float f; std::memcpy(&f,&bits,4); s.fpr[rD]=f; break; }
    case 52: { float f=float(s.fpr[rD]); uint32_t bits; std::memcpy(&bits,&f,4); Write32(s.gpr[rA]+simm(op),bits); break; }
    case 59: ExecuteOpcode59(op); break;
    case 63: ExecuteOpcode63(op); break;
    default: RaiseException(PpcException::Program, op); break;
    }
}

void Ppc603eCore::ExecuteOpcode19(uint32_t op) {
    const uint32_t x = xo(op); const uint32_t bo=(op>>21)&31, bi=(op>>16)&31;
    switch(x) {
    case 16: if (op&1) s.lr=s.npc; if(BranchCondition(bo,bi)){s.pc=s.lr&~3u; s.npc=s.pc+4;} break; // bclr
    case 528: if (op&1) s.lr=s.npc; if(BranchCondition(bo,bi)){s.pc=s.ctr&~3u; s.npc=s.pc+4;} break; // bcctr
    case 150: { uint32_t bt=rt(op), ba=ra(op), bb=rb(op); uint32_t a=(s.cr>>(31-ba))&1,b=(s.cr>>(31-bb))&1; if(a&b)s.cr|=(1u<<(31-bt));else s.cr&=~(1u<<(31-bt)); break; }
    case 193: { uint32_t bt=rt(op), ba=ra(op), bb=rb(op); uint32_t a=(s.cr>>(31-ba))&1,b=(s.cr>>(31-bb))&1; if(a^b)s.cr|=(1u<<(31-bt));else s.cr&=~(1u<<(31-bt)); break; }
    case 257: { uint32_t bt=rt(op), ba=ra(op), bb=rb(op); uint32_t a=(s.cr>>(31-ba))&1,b=(s.cr>>(31-bb))&1; if(a|b)s.cr|=(1u<<(31-bt));else s.cr&=~(1u<<(31-bt)); break; }
    case 50: case 18: break; // rfi/isync placeholders
    default: RaiseException(PpcException::Program, op); break;
    }
}


void Ppc603eCore::ExecuteOpcode31(uint32_t op) {
    const uint32_t x=xo(op), rD=rt(op), rA=ra(op), rB=rb(op);
    uint32_t ea=0;
    auto maybeCR=[&](uint32_t v){ if(rc(op)) SetCR0(v); };
    switch(x) {
    case 0: { uint32_t bf=(op>>23)&7; uint32_t a=s.gpr[rA], b=s.gpr[rB]; SetCRField(bf,(a<b)?8:(a>b)?4:2); break; } // cmp/cmpl approximation
    case 4:  s.gpr[rA]=s.gpr[rD]&s.gpr[rB]; maybeCR(s.gpr[rA]); break; // and
    case 8:  s.gpr[rA]=~(s.gpr[rD]&s.gpr[rB]); maybeCR(s.gpr[rA]); break; // nand
    case 10: { uint64_t r=uint64_t(s.gpr[rA])+uint64_t(s.gpr[rB]); s.gpr[rD]=uint32_t(r); if(r>>32) s.xer|=0x20000000u; else s.xer&=~0x20000000u; maybeCR(s.gpr[rD]); break; } // addc
    case 19: s.gpr[rA]=s.gpr[rD] << (s.gpr[rB]&31); maybeCR(s.gpr[rA]); break; // slw
    case 20: s.gpr[rA]=s.gpr[rD] >> (s.gpr[rB]&31); maybeCR(s.gpr[rA]); break; // srw
    case 23: s.gpr[rA]=rotl32(s.gpr[rD],s.gpr[rB]&31); maybeCR(s.gpr[rA]); break; // rlwnm-ish without mask
    case 24: s.gpr[rA]=s.gpr[rD]^s.gpr[rB]; maybeCR(s.gpr[rA]); break; // xor
    case 26: s.gpr[rD]=s.gpr[rA]+s.gpr[rB]; maybeCR(s.gpr[rD]); break; // add
    case 28: s.gpr[rA]=s.gpr[rD]|s.gpr[rB]; maybeCR(s.gpr[rA]); break; // and/or fallback
    case 32: { uint32_t bf=(op>>23)&7; int32_t a=int32_t(s.gpr[rA]), b=int32_t(s.gpr[rB]); SetCRField(bf,(a<b)?8:(a>b)?4:2); break; } // cmp
    case 40: s.gpr[rD]=s.gpr[rB]-s.gpr[rA]; maybeCR(s.gpr[rD]); break; // subf
    case 83: s.gpr[rA]=~(s.gpr[rD]|s.gpr[rB]); maybeCR(s.gpr[rA]); break; // nor form A
    case 87: s.gpr[rA]=s.gpr[rD]&~s.gpr[rB]; maybeCR(s.gpr[rA]); break; // andc
    case 104: s.gpr[rD]=uint32_t(0u - s.gpr[rA]); maybeCR(s.gpr[rD]); break; // neg
    case 124: s.gpr[rA]=~s.gpr[rD]|s.gpr[rB]; maybeCR(s.gpr[rA]); break; // nor/orc approx
    case 144: s.gpr[rA]=s.gpr[rD]|~s.gpr[rB]; maybeCR(s.gpr[rA]); break; // orc
    case 146: s.gpr[rD]=s.gpr[rA]+s.gpr[rB]+((s.xer & 0x20000000u)?1u:0u); maybeCR(s.gpr[rD]); break; // adde
    case 150: s.gpr[rA]=~(s.gpr[rD]^s.gpr[rB]); maybeCR(s.gpr[rA]); break; // eqv
    case 151: s.gpr[rA]=uint32_t(int32_t(s.gpr[rD]) >> (s.gpr[rB]&31)); maybeCR(s.gpr[rA]); break; // sraw
    case 183: s.gpr[rA]=uint32_t(int32_t(s.gpr[rD]) >> ((op>>11)&31)); maybeCR(s.gpr[rA]); break; // srawi
    case 235: s.gpr[rD]=uint32_t(int64_t(int32_t(s.gpr[rA]))*int64_t(int32_t(s.gpr[rB]))); maybeCR(s.gpr[rD]); break; // mullw
    case 266: s.gpr[rD]=uint32_t(int32_t(s.gpr[rA])/int32_t(s.gpr[rB] ? s.gpr[rB] : 1)); maybeCR(s.gpr[rD]); break; // divw
    case 459: s.gpr[rD]=uint32_t(s.gpr[rA]/(s.gpr[rB] ? s.gpr[rB] : 1)); maybeCR(s.gpr[rD]); break; // divwu
    case 444: s.gpr[rA]=s.gpr[rD]|s.gpr[rB]; maybeCR(s.gpr[rA]); break; // or/mr
    case 476: s.gpr[rD]=~(s.gpr[rA]|s.gpr[rB]); maybeCR(s.gpr[rD]); break; // nor
    case 533: s.gpr[rD]=clz32(s.gpr[rA]); maybeCR(s.gpr[rD]); break; // cntlzw

    // Indexed load/store subset.
    case 21:  ea=(rA?s.gpr[rA]:0)+s.gpr[rB]; s.gpr[rD]=Read32(ea); break; // lwzx
    case 53:  ea=s.gpr[rA]+s.gpr[rB]; s.gpr[rD]=Read32(ea); s.gpr[rA]=ea; break; // lwzux
    case 85:  ea=(rA?s.gpr[rA]:0)+s.gpr[rB]; s.gpr[rD]=Read16(ea); break; // lhzx
    case 119: ea=(rA?s.gpr[rA]:0)+s.gpr[rB]; s.gpr[rD]=Read8(ea); break; // lbzx
    case 149: ea=(rA?s.gpr[rA]:0)+s.gpr[rB]; s.gpr[rD]=uint32_t(int16_t(Read16(ea))); break; // lhax
    case 181: ea=(rA?s.gpr[rA]:0)+s.gpr[rB]; Write32(ea,s.gpr[rD]); break; // stwx
    case 213: ea=s.gpr[rA]+s.gpr[rB]; Write32(ea,s.gpr[rD]); s.gpr[rA]=ea; break; // stwux
    case 215: ea=(rA?s.gpr[rA]:0)+s.gpr[rB]; Write8(ea,uint8_t(s.gpr[rD])); break; // stbx
    case 247: ea=(rA?s.gpr[rA]:0)+s.gpr[rB]; Write16(ea,uint16_t(s.gpr[rD])); break; // sthx
    case 277: ea=(rA?s.gpr[rA]:0)+s.gpr[rB]; s.gpr[rD]=Read32(ea); break; // lwarx without reservation model
    case 310: ea=(rA?s.gpr[rA]:0)+s.gpr[rB]; Write32(ea,s.gpr[rD]); SetCRField(0,2); break; // stwcx.
    case 279: { ea=(rA?s.gpr[rA]:0)+s.gpr[rB]; uint32_t v=Read32(ea); s.gpr[rD]=((v&0xff)<<24)|((v&0xff00)<<8)|((v&0xff0000)>>8)|((v>>24)&0xff); break; }
    case 311: { ea=(rA?s.gpr[rA]:0)+s.gpr[rB]; uint32_t v=s.gpr[rD]; Write32(ea,((v&0xff)<<24)|((v&0xff00)<<8)|((v&0xff0000)>>8)|((v>>24)&0xff)); break; }

    // System registers.
    case 824: s.gpr[rD]=s.cr; break; // mfcr
    case 339: { uint32_t mask=(op>>12)&0xff; for(int f=0; f<8; ++f) if(mask & (0x80>>f)) SetCRField(f, uint8_t((s.gpr[rD]>>(28-f*4))&0xf)); break; } // mtcrf
    case 467: { uint32_t spr = ((op >> 16) & 0x1f) | (((op >> 11) & 0x1f) << 5); s.gpr[rD]=GetSPR(spr); break; } // mfspr
    case 371: { uint32_t spr = ((op >> 16) & 0x1f) | (((op >> 11) & 0x1f) << 5); SetSPR(spr,s.gpr[rD]); break; } // mtspr
    case 306: InvalidateTlbEa(s.gpr[rB]); break; // tlbie
    case 370: InvalidateAllTlb(); break; // tlbia
    case 598: break; // sync
    default: RaiseException(PpcException::Program, op); break;
    }
}

void Ppc603eCore::ExecuteOpcode59(uint32_t op) {
    const uint32_t rD=rt(op), rA=ra(op), rB=rb(op), x=(op>>1)&0x1f;
    switch(x) {
    case 18: s.fpr[rD] = s.fpr[rA] / s.fpr[rB]; break;
    case 20: s.fpr[rD] = s.fpr[rA] - s.fpr[rB]; break;
    case 21: s.fpr[rD] = s.fpr[rA] + s.fpr[rB]; break;
    case 25: s.fpr[rD] = s.fpr[rA] * s.fpr[rB]; break;
    default: RaiseException(PpcException::Program, op); break;
    }
}

void Ppc603eCore::ExecuteOpcode63(uint32_t op) {
    const uint32_t rD=rt(op), rA=ra(op), rB=rb(op), x=xo(op);
    switch(x) {
    case 18: s.fpr[rD]=s.fpr[rA]/s.fpr[rB]; break;
    case 20: s.fpr[rD]=s.fpr[rA]-s.fpr[rB]; break;
    case 21: s.fpr[rD]=s.fpr[rA]+s.fpr[rB]; break;
    case 25: s.fpr[rD]=s.fpr[rA]*s.fpr[rB]; break;
    case 72: s.fpr[rD]=std::fabs(s.fpr[rB]); break;
    case 264: s.fpr[rD]=-s.fpr[rB]; break;
    default: RaiseException(PpcException::Program, op); break;
    }
}

std::string Ppc603eCore::DisassembleBrief(uint32_t pc, uint32_t op) const {
    std::ostringstream ss;
    ss << std::hex << pc << ": " << op << " opc=" << std::dec << (op>>26);
    return ss.str();
}

} // namespace tz
