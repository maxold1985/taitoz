#pragma once
#include "EmuBus.hpp"
#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace tz {

enum class PpcException : uint32_t {
    SystemReset = 0x00100,
    MachineCheck = 0x00200,
    DSI = 0x00300,
    ISI = 0x00400,
    External = 0x00500,
    Alignment = 0x00600,
    Program = 0x00700,
    FloatingUnavailable = 0x00800,
    Decrementer = 0x00900,
    SystemCall = 0x00C00,
    Trace = 0x00D00
};

struct PpcBatEntry {
    uint32_t upper = 0;
    uint32_t lower = 0;
    bool Translate(uint32_t ea, bool supervisor, bool instr, uint32_t& pa) const;
};

struct PpcTlbEntry {
    bool valid = false;
    uint32_t eaBase = 0;
    uint32_t paBase = 0;
    uint32_t mask = 0xFFFFF000u;
    bool supervisor = true;
    bool user = true;
    bool read = true;
    bool write = true;
    bool exec = true;
};

struct Ppc603eState {
    uint32_t gpr[32]{};
    double fpr[32]{};
    uint32_t pc = 0;
    uint32_t npc = 4;
    uint32_t lr = 0;
    uint32_t ctr = 0;
    uint32_t cr = 0;
    uint32_t xer = 0;
    uint32_t msr = 0x00000040u; // ME set as a safe default
    uint32_t srr0 = 0;
    uint32_t srr1 = 0;
    uint32_t dar = 0;
    uint32_t dsisr = 0;
    uint32_t dec = 0;
    uint64_t timebase = 0;
    uint32_t fpscr = 0;
    uint32_t sprg[4]{};
    uint32_t sr[16]{};
    PpcBatEntry ibat[4];
    PpcBatEntry dbat[4];
    bool halted = false;
};

class Ppc603eCore {
public:
    explicit Ppc603eCore(EmuBus& bus);

    void Reset(uint32_t pc = 0x00000100u);
    void Step();
    void Run(uint32_t instructionCount);
    void RaiseException(PpcException ex, uint32_t srr1Bits = 0);
    void SetExternalInterrupt(bool level);
    void SetTrace(bool enabled);
    void AddTlbEntry(const PpcTlbEntry& entry);
    void InvalidateTlbEa(uint32_t ea);
    void InvalidateAllTlb();

    const Ppc603eState& State() const { return s; }
    Ppc603eState& MutableState() { return s; }
    std::string DisassembleBrief(uint32_t pc, uint32_t op) const;

    uint32_t TranslateInstruction(uint32_t ea);
    uint32_t TranslateData(uint32_t ea, bool write);

private:
    uint8_t Read8(uint32_t ea);
    uint16_t Read16(uint32_t ea);
    uint32_t Read32(uint32_t ea);
    void Write8(uint32_t ea, uint8_t v);
    void Write16(uint32_t ea, uint16_t v);
    void Write32(uint32_t ea, uint32_t v);

    void Execute(uint32_t op);
    void ExecuteOpcode31(uint32_t op);
    void ExecuteOpcode19(uint32_t op);
    void ExecuteOpcode59(uint32_t op);
    void ExecuteOpcode63(uint32_t op);

    void SetCR0(uint32_t value);
    void SetCRField(unsigned field, uint8_t value);
    uint8_t GetCRField(unsigned field) const;
    bool BranchCondition(uint32_t bo, uint32_t bi);
    uint32_t GetSPR(uint32_t spr) const;
    void SetSPR(uint32_t spr, uint32_t value);
    void UpdateTimebaseAndDecrementer();

private:
    EmuBus& bus;
    Ppc603eState s;
    std::vector<PpcTlbEntry> tlb;
    bool externalIrq = false;
    bool traceEnabled = false;
};

inline int32_t sign16(uint32_t v) { return static_cast<int16_t>(v & 0xffffu); }
inline int32_t sign26(uint32_t v) { return (v & 0x02000000u) ? int32_t(v | 0xfc000000u) : int32_t(v); }

} // namespace tz
