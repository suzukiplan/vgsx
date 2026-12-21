/**
 * VGS-X Emulator Core Module
 * The MIT License (MIT)
 *
 * Copyright (c) 2025 Yoji Suzuki.
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
 * THE SOFTWARE.
 */

#include <algorithm>
#include <stdarg.h>
#include <math.h>
#include <vector>
#include <string>
#include "vgsx.h"
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

#ifdef EXCEPTION_ILLEGAL_INSTRUCTION
#undef EXCEPTION_ILLEGAL_INSTRUCTION
#endif
#include "musashi.hpp"
#include "vgs_io.h"
#include "utf8_to_sjis.h"
#include "vgmdrv.hpp"

#define LIMIT_CLOCKS 100000000

static int illegal_instruction_logger(int opcode);
static VGSX* g_vgsx_instance = nullptr;

VGSX vgsx;

#define FADEOUT_FRAMES 100

extern "C" {
extern const int vgsx_sin[360];
extern const int vgsx_cos[360];
extern const unsigned short vgs0_rand16[65536];
extern const uint8_t bios[930188];
};

typedef struct {
    uint8_t e_ident[16];
    uint16_t e_type;
    uint16_t e_machine;
    uint32_t e_version;
    uint32_t e_entry;
    uint32_t e_phoff;
    uint32_t e_shoff;
    uint32_t e_flags;
    uint16_t e_ehsize;
    uint16_t e_phentsize;
    uint16_t e_phnum;
    uint16_t e_shentsize;
    uint16_t e_shnum;
    uint16_t e_shstrndx;
} Elf32_Ehdr;

typedef struct {
    uint32_t p_type;
    uint32_t p_offset;
    uint32_t p_vaddr;
    uint32_t p_paddr;
    uint32_t p_filesz;
    uint32_t p_memsz;
    uint32_t p_flags;
    uint32_t p_align;
} Elf32_Phdr;

typedef struct {
    uint32_t sh_name;
    uint32_t sh_type;
    uint32_t sh_flags;
    uint32_t sh_addr;
    uint32_t sh_offset;
    uint32_t sh_size;
    uint32_t sh_link;
    uint32_t sh_info;
    uint32_t sh_addralign;
    uint32_t sh_entsize;
} Elf32_Shdr;

typedef struct {
    uint32_t st_name;
    uint32_t st_value;
    uint32_t st_size;
    uint8_t st_info;
    uint8_t st_other;
    uint16_t st_shndx;
} Elf32_Sym;

static std::string elf32_program_type(uint32_t type)
{
    switch (type) {
        case 0: return "NULL";
        case 1: return "LOAD";
        case 2: return "DYNAMIC";
        case 3: return "INTERP";
        case 4: return "NOTE";
        case 5: return "SHLIB";
        case 6: return "PHDR";
        case 7: return "TLS";
        default: return std::to_string(type);
    }
}

static std::string elf32_section_type(uint32_t type)
{
    switch (type) {
        case 0: return "NULL";
        case 1: return "PROGBITS";
        case 2: return "SYMTAB";
        case 3: return "STRTAB";
        case 4: return "RELA";
        case 5: return "HASH";
        case 6: return "DYNAMIC";
        case 7: return "NOTE";
        case 8: return "NOBITS";
        case 9: return "REL";
        case 10: return "SHLIB";
        case 11: return "DYNSYM";
        default: return std::to_string(type);
    }
}

static std::string getButtonIdString(VGSX::ButtonId buttonId)
{
    switch (buttonId) {
        case VGSX::ButtonId::Unknown: return "UNKNOWN";
        case VGSX::ButtonId::A: return "A";
        case VGSX::ButtonId::B: return "B";
        case VGSX::ButtonId::X: return "X";
        case VGSX::ButtonId::Y: return "Y";
        case VGSX::ButtonId::Z: return "Z";
        case VGSX::ButtonId::S: return "S";
        case VGSX::ButtonId::Cross: return "CROSS";
        case VGSX::ButtonId::Circle: return "CIRCLE";
        case VGSX::ButtonId::Triangle: return "TRIANGLE";
        case VGSX::ButtonId::Square: return "SQUARE";
        case VGSX::ButtonId::Start: return "START";
        case VGSX::ButtonId::Space: return "SPACE";
        case VGSX::ButtonId::Plus: return "+";
        case VGSX::ButtonId::Options: return "OPTIONS";
    }
    return "";
}

static uint16_t b2h16(uint16_t n)
{
    uint8_t* ptr = (uint8_t*)&n;
    uint16_t result = ptr[0];
    result <<= 8;
    result |= ptr[1];
    return result;
}

static uint32_t b2h32(uint32_t n)
{
    uint8_t* ptr = (uint8_t*)&n;
    uint32_t result = ptr[0];
    result <<= 8;
    result |= ptr[1];
    result <<= 8;
    result |= ptr[2];
    result <<= 8;
    result |= ptr[3];
    return result;
}

static void loadElfHeader(Elf32_Ehdr* header, const void* prg)
{
    memcpy(header, prg, sizeof(Elf32_Ehdr));
    header->e_type = b2h16(header->e_type);
    header->e_machine = b2h16(header->e_machine);
    header->e_version = b2h32(header->e_version);
    header->e_entry = b2h32(header->e_entry);
    header->e_phoff = b2h32(header->e_phoff);
    header->e_shoff = b2h32(header->e_shoff);
    header->e_flags = b2h32(header->e_flags);
    header->e_ehsize = b2h16(header->e_ehsize);
    header->e_phentsize = b2h16(header->e_phentsize);
    header->e_phnum = b2h16(header->e_phnum);
    header->e_shentsize = b2h16(header->e_shentsize);
    header->e_shnum = b2h16(header->e_shnum);
    header->e_shstrndx = b2h16(header->e_shstrndx);
}

struct BacktraceSymbol {
    uint32_t address;
    uint32_t size;
    const char* name;
};

static constexpr uint32_t RAM_BASE = 0xF00000;
static constexpr uint32_t RAM_SIZE = 0x100000;
static constexpr uint32_t RAM_LIMIT = RAM_BASE + RAM_SIZE;

static bool loadSectionHeader(const uint8_t* elf, size_t elfSize, const Elf32_Ehdr& eh, uint32_t index, Elf32_Shdr* out)
{
    if (!eh.e_shentsize) {
        return false;
    }
    uint64_t sectionOffset = static_cast<uint64_t>(eh.e_shoff) + static_cast<uint64_t>(index) * eh.e_shentsize;
    if (sectionOffset + eh.e_shentsize > elfSize) {
        return false;
    }
    memset(out, 0, sizeof(*out));
    size_t copySize = std::min<size_t>(sizeof(*out), static_cast<size_t>(eh.e_shentsize));
    memcpy(out, &elf[sectionOffset], copySize);
    out->sh_name = b2h32(out->sh_name);
    out->sh_type = b2h32(out->sh_type);
    out->sh_flags = b2h32(out->sh_flags);
    out->sh_addr = b2h32(out->sh_addr);
    out->sh_offset = b2h32(out->sh_offset);
    out->sh_size = b2h32(out->sh_size);
    out->sh_link = b2h32(out->sh_link);
    out->sh_info = b2h32(out->sh_info);
    out->sh_addralign = b2h32(out->sh_addralign);
    out->sh_entsize = b2h32(out->sh_entsize);
    return true;
}

static bool readRam32(const VGSX::Context& ctx, uint32_t address, uint32_t& out)
{
    uint64_t addr = address;
    if (addr < RAM_BASE || addr + 3 >= RAM_LIMIT) {
        return false;
    }
    uint32_t offset = static_cast<uint32_t>(addr - RAM_BASE);
    const uint8_t* ptr = &ctx.ram[offset];
    out = (uint32_t(ptr[0]) << 24) |
          (uint32_t(ptr[1]) << 16) |
          (uint32_t(ptr[2]) << 8) |
          uint32_t(ptr[3]);
    return true;
}

static const std::vector<BacktraceSymbol>& getBacktraceSymbols(const VGSX& vgs)
{
    static const uint8_t* cachedElf = nullptr;
    static size_t cachedElfSize = 0;
    static std::vector<BacktraceSymbol> cachedSymbols;

    if (cachedElf == vgs.ctx.elf && cachedElfSize == vgs.ctx.elfSize) {
        return cachedSymbols;
    }

    cachedElf = vgs.ctx.elf;
    cachedElfSize = vgs.ctx.elfSize;
    cachedSymbols.clear();

    if (!vgs.ctx.elf || vgs.ctx.elfSize < sizeof(Elf32_Ehdr)) {
        return cachedSymbols;
    }

    Elf32_Ehdr eh;
    loadElfHeader(&eh, vgs.ctx.elf);
    if (!eh.e_shoff || !eh.e_shentsize || !eh.e_shnum) {
        return cachedSymbols;
    }

    uint64_t tableEnd = static_cast<uint64_t>(eh.e_shoff) + static_cast<uint64_t>(eh.e_shentsize) * eh.e_shnum;
    if (tableEnd > vgs.ctx.elfSize) {
        return cachedSymbols;
    }

    for (uint32_t i = 0; i < eh.e_shnum; ++i) {
        Elf32_Shdr sh;
        if (!loadSectionHeader(vgs.ctx.elf, vgs.ctx.elfSize, eh, i, &sh)) {
            continue;
        }
        if (sh.sh_type != 2 && sh.sh_type != 11) {
            continue;
        }
        uint64_t sectionEnd = static_cast<uint64_t>(sh.sh_offset) + sh.sh_size;
        if (!sh.sh_entsize || sectionEnd > vgs.ctx.elfSize) {
            continue;
        }
        if (sh.sh_link >= eh.e_shnum) {
            continue;
        }
        Elf32_Shdr strSh;
        if (!loadSectionHeader(vgs.ctx.elf, vgs.ctx.elfSize, eh, sh.sh_link, &strSh)) {
            continue;
        }
        uint64_t strEnd = static_cast<uint64_t>(strSh.sh_offset) + strSh.sh_size;
        if (!strSh.sh_size || strEnd > vgs.ctx.elfSize) {
            continue;
        }
        const char* strtab = reinterpret_cast<const char*>(&vgs.ctx.elf[strSh.sh_offset]);
        uint32_t symCount = sh.sh_size / sh.sh_entsize;
        for (uint32_t s = 0; s < symCount; ++s) {
            uint64_t symOffset = static_cast<uint64_t>(sh.sh_offset) + static_cast<uint64_t>(s) * sh.sh_entsize;
            if (symOffset + sh.sh_entsize > vgs.ctx.elfSize) {
                break;
            }
            Elf32_Sym sym;
            memset(&sym, 0, sizeof(sym));
            size_t symCopy = std::min<size_t>(sizeof(sym), static_cast<size_t>(sh.sh_entsize));
            memcpy(&sym, &vgs.ctx.elf[symOffset], symCopy);
            sym.st_name = b2h32(sym.st_name);
            sym.st_value = b2h32(sym.st_value);
            sym.st_size = b2h32(sym.st_size);
            sym.st_shndx = b2h16(sym.st_shndx);
            uint8_t type = sym.st_info & 0x0F;
            if ((type != 2 && type != 0) || sym.st_name >= strSh.sh_size) {
                continue;
            }
            const char* name = strtab + sym.st_name;
            if (!name || !*name) {
                continue;
            }
            BacktraceSymbol symbol;
            symbol.address = sym.st_value & 0xFFFFFF;
            symbol.size = sym.st_size;
            symbol.name = name;
            cachedSymbols.push_back(symbol);
        }
    }
    std::sort(cachedSymbols.begin(), cachedSymbols.end(), [](const BacktraceSymbol& a, const BacktraceSymbol& b) {
        return a.address < b.address;
    });

    vgsx.putlog(VGSX::LogLevel::E, "Symbols:");
    for (auto sym : cachedSymbols) {
        vgsx.putlog(VGSX::LogLevel::E, "%06X %s (%d bytes)", sym.address, sym.name, sym.size);
    }
    return cachedSymbols;
}

static const BacktraceSymbol* resolveSymbol(const std::vector<BacktraceSymbol>& symbols, uint32_t address)
{
    if (symbols.empty()) {
        return nullptr;
    }
    size_t left = 0;
    size_t right = symbols.size();
    while (left < right) {
        size_t mid = (left + right) / 2;
        if (address < symbols[mid].address) {
            right = mid;
        } else {
            left = mid + 1;
        }
    }
    if (left == 0) {
        return nullptr;
    }
    const BacktraceSymbol& sym = symbols[left - 1];
    uint64_t end;
    if (sym.size) {
        end = static_cast<uint64_t>(sym.address) + sym.size;
    } else if (left < symbols.size()) {
        end = symbols[left].address;
    } else {
        end = static_cast<uint64_t>(sym.address) + 1;
    }
    if (address < sym.address || address >= end) {
        return nullptr;
    }
    return &sym;
}

static void logStackTrace(VGSX& vgs)
{
    constexpr uint32_t MAX_DEPTH = 16;
    const auto& symbols = getBacktraceSymbols(vgs);
    uint32_t frame = m68k_get_reg(nullptr, M68K_REG_A6) & 0xFFFFFF;
    bool printed = false;
    for (uint32_t depth = 0; depth < MAX_DEPTH; ++depth) {
        uint32_t prevFrame = 0;
        uint32_t returnAddress = 0;
        if (!readRam32(vgs.ctx, frame, prevFrame) || !readRam32(vgs.ctx, frame + 4, returnAddress)) {
            break;
        }
        returnAddress &= 0xFFFFFF;
        if (!returnAddress) {
            break;
        }
        if (!printed) {
            vgs.putlog(VGSX::LogLevel::E, "Stack trace (FP=0x%06X):", frame);
            printed = true;
        }
        if (const BacktraceSymbol* sym = resolveSymbol(symbols, returnAddress)) {
            vgs.putlog(VGSX::LogLevel::E,
                       "#%u: 0x%06X <%s+0x%X>",
                       depth,
                       returnAddress,
                       sym->name,
                       returnAddress - sym->address);
        } else {
            vgs.putlog(VGSX::LogLevel::E, "#%u: 0x%06X", depth, returnAddress);
        }
        prevFrame &= 0xFFFFFF;
        if (prevFrame <= frame || prevFrame < RAM_BASE || prevFrame >= RAM_LIMIT) {
            break;
        }
        frame = prevFrame;
    }
    if (printed) {
        return;
    }

    uint32_t sp = m68k_get_reg(nullptr, M68K_REG_SP) & 0xFFFFFF;
    if (sp < RAM_BASE || sp >= RAM_LIMIT) {
        vgs.putlog(VGSX::LogLevel::E, "Stack trace unavailable (invalid SP: 0x%06X)", sp);
        return;
    }
    uint32_t available = RAM_LIMIT - sp;
    uint32_t depth = std::min<uint32_t>(MAX_DEPTH, available / 4);
    if (!depth) {
        vgs.putlog(VGSX::LogLevel::E, "Stack trace unavailable (empty stack)");
        return;
    }
    vgs.putlog(VGSX::LogLevel::E, "Stack trace (SP=0x%06X):", sp);
    for (uint32_t i = 0; i < depth; ++i) {
        uint32_t addr = 0;
        if (!readRam32(vgs.ctx, sp + i * 4, addr)) {
            break;
        }
        addr &= 0xFFFFFF;
        if (!addr) {
            break;
        }
        if (const BacktraceSymbol* sym = resolveSymbol(symbols, addr)) {
            vgs.putlog(VGSX::LogLevel::E,
                       "#%u: 0x%06X <%s+0x%X>",
                       i,
                       addr,
                       sym->name,
                       addr - sym->address);
        } else {
            vgs.putlog(VGSX::LogLevel::E, "#%u: 0x%06X", i, addr);
        }
    }
}

extern "C" uint32_t m68k_read_memory_8(uint32_t address)
{
    if (address < 0xC00000) {
        return address < vgsx.ctx.programSize ? vgsx.ctx.program[address] : 0xFF;
    } else if (0xF00000 <= address) {
        return vgsx.ctx.ram[address & 0xFFFFF];
    }
    if (address >= VGS_ADDR_YM2612_WRITE && address < VGS_ADDR_YM2612_WRITE + 4) return 0;
    return 0xFF;
}

extern "C" uint32_t m68k_read_memory_16(uint32_t address)
{
    uint16_t result = m68k_read_memory_8(address);
    result <<= 8;
    result |= m68k_read_memory_8(address + 1);
    return result;
}

extern "C" uint32_t m68k_read_memory_32(uint32_t address)
{
    if (0xC00000 <= address && address < 0xE00000) {
        return vgsx.vdp.read(address);
    } else if (0xF00000 <= address || address < 0xC00000) {
        uint32_t result = m68k_read_memory_8(address);
        result <<= 8;
        result |= m68k_read_memory_8(address + 1);
        result <<= 8;
        result |= m68k_read_memory_8(address + 2);
        result <<= 8;
        result |= m68k_read_memory_8(address + 3);
        return result;
    } else if (0xE00000 <= address) {
        return vgsx.inPort(address);
    }
    return 0xFFFFFFFF;
}

extern "C" uint32_t m68k_read_disassembler_8(uint32_t address) { return m68k_read_memory_8(address); }
extern "C" uint32_t m68k_read_disassembler_16(uint32_t address) { return m68k_read_memory_16(address); }
extern "C" uint32_t m68k_read_disassembler_32(uint32_t address) { return m68k_read_memory_32(address); }

extern "C" void m68k_write_memory_8(uint32_t address, uint32_t value)
{
    if (0xF00000 <= address) {
        vgsx.ctx.ram[address & 0xFFFFF] = value & 0xFF;
    }
}

extern "C" void m68k_write_memory_16(uint32_t address, uint32_t value)
{
    m68k_write_memory_8(address, (value & 0xFF00) >> 8);
    m68k_write_memory_8(address + 1, value & 0xFF);
}

extern "C" void m68k_write_memory_32(uint32_t address, uint32_t value)
{
    if (0xF00000 <= address) {
        m68k_write_memory_8(address, (value & 0xFF000000) >> 24);
        m68k_write_memory_8(address + 1, (value & 0xFF0000) >> 16);
        m68k_write_memory_8(address + 2, (value & 0xFF00) >> 8);
        m68k_write_memory_8(address + 3, value & 0xFF);
    } else if (0xE00000 <= address) {
        vgsx.outPort(address, value);
    } else if (0xC00000 <= address) {
        vgsx.vdp.write(address, value);
    }
}

static int illegal_instruction_logger(int opcode)
{
    uint32_t pc = m68k_get_reg(nullptr, M68K_REG_PC);
    uint32_t sp = m68k_get_reg(nullptr, M68K_REG_SP);
    if (g_vgsx_instance) {
        g_vgsx_instance->putlog(VGSX::LogLevel::E,
                                "Illegal opcode 0x%04X at PC=0x%06X (SP=0x%06X)",
                                opcode & 0xFFFF,
                                pc & 0xFFFFFF,
                                sp & 0xFFFFFF);
    }
    return 0; // fall through to normal illegal exception handling
}

VGSX::VGSX()
{
    this->implicitSave = {};
    this->implicitSaveEnabled = false;
    strcpy(this->saveDataDir, "./");
    this->vgmdrv = new VgmDriver(44100, 2);
    ((VgmDriver*)this->vgmdrv)->subscribeLog([&](bool isError, const char* msg) {
        putlog(isError ? LogLevel::E : LogLevel::I, "%s", msg);
    });
    ((VgmDriver*)this->vgmdrv)->useYm2612AnalogSubtlePreset();
    this->subscribedInput = false;
    this->subscribedOutput = false;
    this->gamepadType = GamepadType::Keyboard;
    this->logCallback = {};
    this->consoleCallback = {};
    this->consoleBufferLength = 0;
    this->consoleBuffer[0] = '\0';
    this->bootBios = true;
    this->ignoreReset = false;
    this->mouseEnabledFlag = false;
    this->mouseScrollReverseVFlag = false;
    memset(&this->pendingRomData, 0, sizeof(pendingRomData));
    memset(&this->ctx, 0, sizeof(this->ctx));
    memset(&this->key, 0, sizeof(this->key));
    m68k_set_cpu_type(M68K_CPU_TYPE_68030);
    m68k_init();
    g_vgsx_instance = this;
    m68k_set_illg_instr_callback(illegal_instruction_logger);
    this->vdp.setCpuRam(this->ctx.ram);
    this->reset();
}

VGSX::~VGSX()
{
    this->saveImplicit();
    delete (VgmDriver*)this->vgmdrv;
}

bool VGSX::validSaveRegion(uint32_t address, uint32_t size)
{
    if (address < 0xF00000 || size < 1 || size > sizeof(this->ctx.ram) ||
        static_cast<uint64_t>(address) + size > 0x1000000ULL) {
        putlog(LogLevel::W, "ignored an invalid save/load request (addr=0x%X, size=%u)", address, size);
        return false;
    }
    return true;
}

FILE* VGSX::openSaveData(bool write) const
{
    const char* mode = write ? "wb" : "rb";
    if (this->saveDataPath.empty()) {
        return fopen((std::string(this->saveDataDir) + "save.dat").c_str(), mode);
    }
    const auto& path = this->saveDataPath;
    if (path.find('\0') != std::string::npos) return nullptr;
#ifdef _WIN32
    int length = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, path.c_str(), -1, nullptr, 0);
    if (!length) return nullptr;
    std::vector<wchar_t> widePath(length);
    if (!MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, path.c_str(), -1, widePath.data(), length)) return nullptr;
    return _wfopen(widePath.data(), write ? L"wb" : L"rb");
#else
    return fopen(path.c_str(), mode);
#endif
}

bool VGSX::writeSaveData(uint32_t address, uint32_t size)
{
    const char* name = this->saveDataPath.empty() ? "save.dat" : "SRAM";
    FILE* fp = this->openSaveData(true);
    if (!fp) {
        putlog(LogLevel::E, "%s open failed!", name);
        return false;
    }
    const bool written = size == fwrite(&this->ctx.ram[address & 0xFFFFF], 1, size, fp);
    const bool closed = fclose(fp) == 0;
    if (!written || !closed) {
        putlog(LogLevel::E, "%s write failed!", name);
        return false;
    }
    putlog(LogLevel::N, "%s wrote (%u bytes)", name, size);
    return true;
}

void VGSX::saveImplicit()
{
    if (this->implicitSaveEnabled && this->implicitSave.size) {
        this->writeSaveData(this->implicitSave.address, this->implicitSave.size);
    }
}

void VGSX::setYm2612AnalogEnabled(bool enabled)
{
    ((VgmDriver*)this->vgmdrv)->setYm2612AnalogEnabled(enabled);
}

void VGSX::useYm2612AnalogCleanPreset()
{
    ((VgmDriver*)this->vgmdrv)->useYm2612AnalogCleanPreset();
}

void VGSX::useYm2612AnalogSubtlePreset()
{
    ((VgmDriver*)this->vgmdrv)->useYm2612AnalogSubtlePreset();
}

void VGSX::useYm2612AnalogRealPreset()
{
    ((VgmDriver*)this->vgmdrv)->useYm2612AnalogRealPreset();
}

void VGSX::useYm2612AnalogRe1ePreset()
{
    ((VgmDriver*)this->vgmdrv)->useYm2612AnalogRe1ePreset();
}

void VGSX::useYm2612AnalogWarmPreset()
{
    ((VgmDriver*)this->vgmdrv)->useYm2612AnalogWarmPreset();
}

void VGSX::setLastError(const char* format, ...)
{
    va_list args;
    va_start(args, format);
    vsnprintf(this->lastError, sizeof(this->lastError), format, args);
    va_end(args);
}

void VGSX::putlog(LogLevel level, const char* format, ...)
{
    if (this->logCallback) {
        char buf[1024];
        va_list args;
        va_start(args, format);
        vsnprintf(buf, sizeof(buf), format, args);
        va_end(args);
        this->logCallback(level, buf);
    }
}

bool VGSX::loadPattern(uint16_t index, const void* data, size_t size)
{
    if (!data) {
        this->setLastError("No data.");
        return false;
    }
    if (size < 32 || (size & 0x1F)) {
        this->setLastError("Invalid data size.");
        return false;
    }
    this->vdp.addPattern(index, data, size);
    return true;
}

bool VGSX::loadPalette(const void* data, size_t size)
{
    if (!data) {
        this->setLastError("No data.");
        return false;
    }
    if (size < 4 || VDP_PALETTE_NUM * VDP_PALETTE_COLOR_NUM * 4 < size || (size & 3)) {
        this->setLastError("Invalid data size.");
        return false;
    }
    this->vdp.setPalette(data, size);
    return true;
}

bool VGSX::loadRom(const void* data, size_t size)
{
    if (!data) {
        this->setLastError("No data.");
        return false;
    }
    if (size < 0x2000) {
        this->setLastError("Invalid program size.");
        return false;
    }
    if (this->bootBios) {
        this->pendingRomData.data = (const uint8_t*)data;
        this->pendingRomData.size = (int)size;
        return this->extractRom(bios, (int)sizeof(bios));
    } else {
        return this->extractRom((const uint8_t*)data, (int)size);
    }
}

bool VGSX::extractRom(const uint8_t* program, int programSize)
{
    if (0 != memcmp(program, "VGSX", 4)) {
        this->setLastError("Invalid ROM header.");
        return false;
    }
    const uint8_t* ptr = program + 8;
    programSize -= 8;
    int pindex = 0;
    int bindex = 0;
    int sindex = 0;
    while (0 < programSize) {
        int size;
        if (0 == memcmp(ptr, "ELF", 4)) {
            memcpy(&size, ptr + 4, 4);
            ptr += 8;
            programSize -= 8 + size;
            if (!this->loadProgram(ptr, size)) {
                return false;
            }
            this->putlog(LogLevel::I, "ELF load succeed.");
            ptr += size;
        } else if (0 == memcmp(ptr, "PAL", 4)) {
            memcpy(&size, ptr + 4, 4);
            ptr += 8;
            programSize -= 8 + size;
            if (!vgsx.loadPalette(ptr, size)) {
                return false;
            }
            this->putlog(LogLevel::I, "PAL load succeed.");
            ptr += size;
        } else if (0 == memcmp(ptr, "CHR", 4)) {
            memcpy(&size, ptr + 4, 4);
            ptr += 8;
            programSize -= 8 + size;
            if (!vgsx.loadPattern(pindex, ptr, size)) {
                return false;
            }
            this->putlog(LogLevel::I, "CHR load succeed. (%d patterns)", size / 32);
            pindex += size / 32;
            ptr += size;
        } else if (0 == memcmp(ptr, "VGM", 4)) {
            memcpy(&size, ptr + 4, 4);
            ptr += 8;
            programSize -= 8 + size;
            if (!vgsx.loadVgm(bindex++, ptr, size)) {
                return false;
            }
            this->putlog(LogLevel::I, "VGM load succeed.");
            ptr += size;
        } else if (0 == memcmp(ptr, "WAV", 4)) {
            memcpy(&size, ptr + 4, 4);
            ptr += 8;
            programSize -= 8 + size;
            if (!vgsx.loadWav(sindex++, ptr, size)) {
                return false;
            }
            this->putlog(LogLevel::I, "WAV load succeed.");
            ptr += size;
        } else {
            this->setLastError("Unknown chunk: %c%c%c", ptr[0], ptr[1], ptr[2]);
            return false;
        }
    }
    this->reset();
    return true;
}

bool VGSX::loadProgram(const void* data, size_t size)
{
    if (!data) {
        this->setLastError("No data.");
        return false;
    }
    if (size < 0x2000) {
        this->setLastError("Invalid program size.");
        return false;
    }

    // check ELF header
    Elf32_Ehdr header;
    loadElfHeader(&header, data);

    // validate ident
    if (header.e_ident[0] != 0x7F ||
        header.e_ident[1] != 'E' ||
        header.e_ident[2] != 'L' ||
        header.e_ident[3] != 'F') {
        this->setLastError("Invalid ELF header.");
        return false;
    }

    // Check ELF32
    if (header.e_ident[4] != 1) {
        this->setLastError("Unsupported ELF type.");
        return false;
    }

    // Check Endian (Big)
    if (header.e_ident[5] != 2) {
        this->setLastError("Unsupported endian model.");
        return false;
    }

    // Check EXEC
    if (header.e_type != 2) {
        this->setLastError("Unsupported execution mode (%d)", (int)header.e_type);
        return false;
    }

    // Check MC68000
    if (header.e_machine != 0x0004) {
        this->setLastError("Unsupported machine model (%d)", (int)header.e_machine);
        return false;
    }

    this->ctx.elf = (const uint8_t*)data;
    this->ctx.elfSize = size;
    this->reset();
    return true;
}

bool VGSX::loadVgm(uint16_t index, const void* data, size_t size)
{
    this->ctx.vgmData[index].data = (const uint8_t*)data;
    this->ctx.vgmData[index].size = size;
    return true;
}

bool VGSX::loadWav(uint8_t index, const void* data, size_t size)
{
    const uint8_t* wav = (const uint8_t*)data;
    int n;
    unsigned short s;

    if (0 != memcmp(wav, "RIFF", 4)) {
        this->setLastError("Invalid wav format: RIFF not exist");
        return false;
    }
    wav += 4;
    size -= 4;

    memcpy(&n, wav, 4);
    if (n != size - 4) {
        this->setLastError("Invalid wav format: SIZE");
        return false;
    }
    wav += 4;
    size -= 4;

    if (0 != memcmp(wav, "WAVE", 4)) {
        this->setLastError("Invalid wav format: not WAVE format");
        return false;
    }
    wav += 4;
    size -= 4;

    short ch = 0;
    int rate = 0;
    int bps = 0;
    short bs = 0;
    short bits = 0;

    // parse and check the chunks
    while (1) {
        if (0 == memcmp(wav, "fmt ", 4)) {
            wav += 4;
            size -= 4;
            memcpy(&n, wav, 4);
            if (n != 16) {
                this->setLastError("Invalid wav format: Unsupported format (%d)", n);
                return false;
            }
            wav += 4;
            size -= 4;

            memcpy(&s, wav, 2);
            if (s != 0x0001) {
                this->setLastError("Invalid wav format: Unsupported compress type (%d)", s);
                return false;
            }
            wav += 2;
            size -= 2;

            memcpy(&ch, wav, 2);
            wav += 2;
            size -= 2;

            memcpy(&rate, wav, 4);
            wav += 4;
            size -= 4;

            memcpy(&bps, wav, 4);
            wav += 4;
            size -= 4;

            memcpy(&bs, wav, 2);
            wav += 2;
            size -= 2;

            memcpy(&bits, wav, 2);
            wav += 2;
            size -= 2;
        } else if (0 == memcmp(wav, "LIST", 4)) {
            wav += 4;
            size -= 4;
            memcpy(&n, wav, 4);
            wav += 4 + n;
            size -= 4 + n;
        } else if (0 == memcmp(wav, "data", 4)) {
            wav += 4;
            size -= 4;
            break;
        } else {
            this->setLastError("Invalid wav format: Unsupported chunk: %c%c%c%c", wav[0], wav[1], wav[2], wav[3]);
            return false;
        }
    }

    putlog(LogLevel::I, "- PCM Format: %dHz %dbits %dch (%d bytes/sec, %d bytes/sample)", rate, bits, ch, bps, bs);
    if (0 == rate) {
        this->setLastError("Invalid wav format: fmt chunk not found");
        return false;
    } else if (rate != 44100 || bits != 16 || ch != 2) {
        this->setLastError("Invalid wav format: Unsupported sampling format (44100Hz/16bits/2ch only)");
        return false;
    }

    // validate data chunk size
    memcpy(&n, wav, 4);
    if (n != size - 4) {
        this->setLastError("Invalid wav format: invalid sub chunk size");
        return false;
    }
    wav += 4;
    size -= 4;
    this->ctx.sfxData[index].data = (const int16_t*)wav;
    this->ctx.sfxData[index].count = size / 2;
    return true;
}

void VGSX::reset(void)
{
    if (this->ignoreReset) {
        return;
    }
    this->saveImplicit();
    this->implicitSave = {};
    this->implicitSaveEnabled = false;
    midi.clear();
    this->keyboard = {};
    this->keyboard.readStatus = 1;
    this->ctx.save = {};
    constexpr uint32_t RAM_BASE = 0xF00000;
    const uint32_t ramSize = static_cast<uint32_t>(sizeof(this->ctx.ram));
    const uint64_t ramLimit = static_cast<uint64_t>(RAM_BASE) + ramSize;

    m68k_pulse_reset();
    m68k_set_reg(M68K_REG_SP, RAM_BASE + ramSize - 4);
    this->detectReferVSync = false;
    this->exitFlag = false;
    this->exitCode = 0;
    this->consoleBufferLength = 0;
    this->consoleBuffer[0] = '\0';
    this->ctx.program = NULL;
    this->ctx.programSize = 0;
    this->ctx.randomIndex = 0;
    this->ctx.frameClocks = 0;
    this->ctx.vgmMasterVolume = VGS_MASTER_VOLUME_MAX - 1;
    this->ctx.sfxMasterVolume = VGS_MASTER_VOLUME_MAX - 1;
    this->vdp.reset();
    this->mouseReset();
    this->ctx.vgmPause = false;
    this->ctx.vgmFadeout = 0;
    ((VgmDriver*)this->vgmdrv)->reset();
    for (int i = 0; i < 0x100; i++) {
        this->ctx.sfxData[i].play = false;
    }
    if (!this->ctx.elf) {
        return;
    }

    // Load ELF Header
    Elf32_Ehdr eh;
    loadElfHeader(&eh, this->ctx.elf);
    putlog(LogLevel::I, "M68K_REG_PC = 0x%06X", eh.e_entry);
    m68k_set_reg(M68K_REG_PC, eh.e_entry);
    vdp.setCpuRom(nullptr, 0);

    // Reset RAM
    memset(this->ctx.ram, 0xFF, sizeof(this->ctx.ram));

    // Search an Executable Code and initialize RAM segments
    for (uint32_t i = 0, off = eh.e_phoff; i < eh.e_phnum; i++, off += eh.e_phentsize) {
        Elf32_Phdr ph;
        memcpy(&ph, &this->ctx.elf[off], eh.e_phentsize);
        ph.p_type = b2h32(ph.p_type);
        ph.p_offset = b2h32(ph.p_offset);
        ph.p_vaddr = b2h32(ph.p_vaddr);
        ph.p_paddr = b2h32(ph.p_paddr);
        ph.p_filesz = b2h32(ph.p_filesz);
        ph.p_memsz = b2h32(ph.p_memsz);
        ph.p_flags = b2h32(ph.p_flags);
        ph.p_align = b2h32(ph.p_align);
        putlog(LogLevel::I, ".program:%s offset=%d, va=0x%06X, pa=0x%06X, fs=%d, ms=%d, flg=%d",
               elf32_program_type(ph.p_type).c_str(),
               ph.p_offset,
               ph.p_vaddr,
               ph.p_paddr,
               ph.p_filesz,
               ph.p_memsz,
               ph.p_flags);
        if (ph.p_type == 1 && 0 == ph.p_paddr && (ph.p_flags & 0x01)) {
            this->ctx.program = &this->ctx.elf[ph.p_offset];
            this->ctx.programSize = ph.p_memsz;
            vdp.setCpuRom(this->ctx.program, this->ctx.programSize);
        }
        if (ph.p_type == 1 && ph.p_memsz) {
            uint32_t loadAddress = ph.p_vaddr ? ph.p_vaddr : ph.p_paddr;
            uint64_t segStart = loadAddress;
            uint64_t segEnd = segStart + ph.p_memsz;
            if (segEnd > RAM_BASE && segStart < ramLimit) {
                uint64_t ramSegStart = std::max<uint64_t>(segStart, RAM_BASE);
                uint64_t ramSegEnd = std::min<uint64_t>(segEnd, ramLimit);
                uint32_t memBytes = static_cast<uint32_t>(ramSegEnd - ramSegStart);
                uint32_t ramOffset = static_cast<uint32_t>(ramSegStart - RAM_BASE);
                uint64_t segCopyStart64 = ramSegStart - segStart;
                uint32_t copyBytes = 0;
                if (segCopyStart64 < ph.p_filesz) {
                    uint32_t segCopyStart = static_cast<uint32_t>(segCopyStart64);
                    uint32_t available = ph.p_filesz - segCopyStart;
                    copyBytes = (available < memBytes) ? available : memBytes;
                    if (copyBytes) {
                        memcpy(&this->ctx.ram[ramOffset],
                               &this->ctx.elf[ph.p_offset + segCopyStart],
                               copyBytes);
                    }
                }
                if (memBytes > copyBytes) {
                    memset(&this->ctx.ram[ramOffset + copyBytes], 0, memBytes - copyBytes);
                }
                putlog(LogLevel::I,
                       "- RAM Segment: 0x%06X-0x%06X (copied %u bytes from ELF:0x%X, zeroed %u bytes)",
                       static_cast<uint32_t>(ramSegStart),
                       static_cast<uint32_t>(ramSegEnd - 1),
                       copyBytes,
                       ph.p_offset + static_cast<uint32_t>(segCopyStart64),
                       memBytes - copyBytes);
            }
        }
    }
}

void VGSX::tick(void)
{
    this->detectReferVSync = false;
    this->ctx.frameClocks = 0;

    if (this->bootBios) {
        this->bootBios = false;
        this->ignoreReset = true;
    }

    while (!this->detectReferVSync && !this->exitFlag) {
        m68k_execute(4);
        this->ctx.frameClocks += 4;
        if (LIMIT_CLOCKS < this->ctx.frameClocks) {
            putlog(LogLevel::E, "Detected an over clocks");
            exit(-1);
        }
    }
    this->vdp.render();
    if (this->mouseEnabledFlag && !this->mouseCursorSuppressed && !this->ctx.mouse.hidden) {
        this->vdp.renderMouse(this->ctx.mouse.ptn, this->ctx.mouse.pal, this->ctx.mouse.cx, this->ctx.mouse.cy);
    }

    if (this->exitFlag && this->pendingRomData.data) {
        this->ignoreReset = false;
        this->exitFlag = false;
        this->extractRom(this->pendingRomData.data, this->pendingRomData.size);
        this->pendingRomData.data = nullptr;
        this->pendingRomData.size = 0;
    }
}

bool VGSX::playVgmFromMemory(const uint8_t* data, size_t size)
{
    if (!((VgmDriver*)vgmdrv)->loadMemory(data, size)) return false;
    ctx.vgmPause = false;
    ctx.vgmFadeout = 0;
    return true;
}

void VGSX::stopVgm()
{
    ((VgmDriver*)vgmdrv)->setEnded();
    ctx.vgmPause = false;
    ctx.vgmFadeout = 0;
}

bool VGSX::isVgmPlaying() const
{
    return !ctx.vgmPause && ((VgmDriver*)vgmdrv)->isPlaying();
}

uint32_t VGSX::getVgmPositionSamples() const
{
    return ((VgmDriver*)vgmdrv)->getPositionSamples();
}

void VGSX::tickSound(int16_t* buf, int samples)
{
    memset(buf, 0, samples * 2);
    auto helper = (VgmDriver*)this->vgmdrv;
    if (!this->ctx.vgmPause) {
        helper->render(buf, samples);
    }
    if (this->ctx.vgmMasterVolume < VGS_MASTER_VOLUME_MAX - 1) {
        for (int i = 0; i < samples; i++) {
            int32_t w = buf[i];
            w *= this->ctx.vgmMasterVolume;
            w /= VGS_MASTER_VOLUME_MAX;
            buf[i] = (int16_t)w;
        }
    }
    if (this->ctx.vgmFadeout) {
        for (int i = 0; i < samples; i++) {
            int32_t w = buf[i];
            w *= (FADEOUT_FRAMES - this->ctx.vgmFadeout);
            w /= FADEOUT_FRAMES;
            buf[i] = (int16_t)w;
        }
        this->ctx.vgmFadeout++;
        if (FADEOUT_FRAMES <= this->ctx.vgmFadeout) {
            helper->setEnded();
            this->ctx.vgmFadeout = 0;
            this->ctx.vgmPause = false;
        }
    }
    for (int i = 0; i < 0x100; i++) {
        if (this->ctx.sfxData[i].play) {
            for (int j = 0; j < samples; j++) {
                if (this->ctx.sfxData[i].index < this->ctx.sfxData[i].count) {
                    int w = this->ctx.sfxData[i].data[this->ctx.sfxData[i].index];
                    if (this->ctx.sfxMasterVolume < VGS_MASTER_VOLUME_MAX - 1) {
                        w *= this->ctx.sfxMasterVolume;
                        w /= VGS_MASTER_VOLUME_MAX;
                    }
                    w += buf[j];
                    if (32767 < w) {
                        w = 32767;
                    } else if (w < -32768) {
                        w = -32768;
                    }
                    buf[j] = w;
                    this->ctx.sfxData[i].index++;
                } else {
                    this->ctx.sfxData[i].play = false;
                    break;
                }
            }
        }
    }
}

uint32_t VGSX::inPort(uint32_t address)
{
    switch (address) {
        case VGS_ADDR_VSYNC: // V-SYNC
            this->detectReferVSync = true;
            return 1;
        case VGS_ADDR_RANDOM: { // Random
            auto result = vgs0_rand16[this->ctx.randomIndex];
            this->ctx.randomIndex = (this->ctx.randomIndex + 1) & 0xFFFF;
            return result;
        }
        case VGS_ADDR_RANDOM_SEED: return this->ctx.randomIndex;
        case VGS_ADDR_DMA_EXECUTE: return this->dmaSearch();

        case VGS_ADDR_ANGLE_DEGREE: { // atan2
            auto rad = atan2(this->ctx.angle.y2 - this->ctx.angle.y1, this->ctx.angle.x2 - this->ctx.angle.x1);
            this->ctx.angle.degree = (int32_t)(rad * 180 / M_PI);
            this->ctx.angle.degree %= 360;
            if (this->ctx.angle.degree < 0) {
                this->ctx.angle.degree += 360;
            }
            return this->ctx.angle.degree;
        }
        case VGS_ADDR_ANGLE_SIN: return vgsx_sin[this->ctx.angle.degree];
        case VGS_ADDR_ANGLE_COS: return vgsx_cos[this->ctx.angle.degree];

        case VGS_ADDR_VGM_MASTER: return this->ctx.vgmMasterVolume;
        case VGS_ADDR_VGM_POSITION: return getVgmPositionSamples();
        case VGS_ADDR_SFX_MASTER: return this->ctx.sfxMasterVolume;

        case VGS_ADDR_MIDI_CHECK: return midi.isConnected();
        case VGS_ADDR_MIDI_DATA: return midi.read();
        case VGS_ADDR_KEYBOARD_MODE: return keyboard.enabled;
        case VGS_ADDR_KEYBOARD_READ: return keyboard.readStatus;
        case VGS_ADDR_KEY_UP: return this->key.up | (!keyboard.enabled && keyboardPad.up);
        case VGS_ADDR_KEY_DOWN: return this->key.down | (!keyboard.enabled && keyboardPad.down);
        case VGS_ADDR_KEY_LEFT: return this->key.left | (!keyboard.enabled && keyboardPad.left);
        case VGS_ADDR_KEY_RIGHT: return this->key.right | (!keyboard.enabled && keyboardPad.right);
        case VGS_ADDR_KEY_A: return this->key.a | (!keyboard.enabled && keyboardPad.a);
        case VGS_ADDR_KEY_B: return this->key.b | (!keyboard.enabled && keyboardPad.b);
        case VGS_ADDR_KEY_X: return this->key.x | (!keyboard.enabled && keyboardPad.x);
        case VGS_ADDR_KEY_Y: return this->key.y | (!keyboard.enabled && keyboardPad.y);
        case VGS_ADDR_KEY_START: return this->key.start | (!keyboard.enabled && keyboardPad.start);
        case VGS_ADDR_SW_PUSH0: return this->key.sw_push[0];
        case VGS_ADDR_SW_PUSH1: return this->key.sw_push[1];
        case VGS_ADDR_SW_PUSH2: return this->key.sw_push[2];
        case VGS_ADDR_SW_PUSH3: return this->key.sw_push[3];
        case VGS_ADDR_SW_PUSH4: return this->key.sw_push[4];
        case VGS_ADDR_SW_PUSH5: return this->key.sw_push[5];
        case VGS_ADDR_SW_PUSH6: return this->key.sw_push[6];
        case VGS_ADDR_SW_PUSH7: return this->key.sw_push[7];
        case VGS_ADDR_SW_PUSH8: return this->key.sw_push[8];
        case VGS_ADDR_SW_PUSH9: return this->key.sw_push[9];
        case VGS_ADDR_SAVE_EXECUTE: // Execute Load
        {
            this->ctx.save.address &= 0x00FFFFFF;
            if (this->ctx.save.address < 0xF00000) {
                putlog(LogLevel::W, "ignored an invalid load request (addr=0x%X)", this->ctx.save.address);
                return 0;
            }
            const uint32_t requestedSize = this->ctx.save.size;
            if (requestedSize) {
                if (!this->validSaveRegion(this->ctx.save.address, requestedSize)) {
                    return 0;
                }
                // Remember the full initialized region, including bytes absent from older files.
                this->implicitSave = {this->ctx.save.address, requestedSize};
            }
            FILE* fp = this->openSaveData(false);
            if (!fp) {
                putlog(LogLevel::E, "failed load request (File Not Found!)");
                return 0;
            }
            if (fseek(fp, 0, SEEK_END) < 0) {
                putlog(LogLevel::E, "failed load request (Seek END Failed!)");
                fclose(fp);
                return 0;
            }
            int32_t size = ftell(fp);
            if (size < 1 || 0x100000 < size) {
                putlog(LogLevel::E, "failed load request (Invalid Size: %d)", size);
                fclose(fp);
                return 0;
            }
            if (requestedSize && requestedSize < static_cast<uint32_t>(size)) {
                size = requestedSize;
            }
            const uint64_t end = static_cast<uint64_t>(this->ctx.save.address) + static_cast<uint64_t>(size);
            if (0x1000000ULL < end) {
                putlog(LogLevel::E, "failed load request (Overflow: %X+%d)", this->ctx.save.address, size);
                fclose(fp);
                return 0;
            }
            if (fseek(fp, 0, SEEK_SET) < 0) {
                putlog(LogLevel::E, "failed load request (Seek SET Failed!)");
                fclose(fp);
                return 0;
            }
            if (size != fread(&this->ctx.ram[this->ctx.save.address & 0xFFFFF], 1, size, fp)) {
                putlog(LogLevel::E, "failed load request (Read Failed!)");
                fclose(fp);
                return 0;
            }
            fclose(fp);
            if (!requestedSize) {
                this->implicitSave = {this->ctx.save.address, static_cast<uint32_t>(size)};
            }
            putlog(LogLevel::N, "%s read (%u bytes)", this->saveDataPath.empty() ? "save.dat" : "SRAM", size);
            return size;
        }

        case VGS_ADDR_SAVE_CHECK: // Check SRAM size
        {
            const char* name = this->saveDataPath.empty() ? "save.dat" : "SRAM";
            FILE* fp = this->openSaveData(false);
            if (!fp) {
                putlog(LogLevel::W, "failed check %s size request (File Not Found!)", name);
                return 0;
            }
            if (fseek(fp, 0, SEEK_END) < 0) {
                putlog(LogLevel::W, "failed check %s size request (Seek END Failed!)", name);
                fclose(fp);
                return 0;
            }
            int32_t size = ftell(fp);
            if (size < 1 || 0x100000 < size) {
                putlog(LogLevel::W, "failed check %s size request (Invalid Size: %d)", name, size);
                fclose(fp);
                return 0;
            }
            fclose(fp);
            return size;
        }

        case VGS_ADDR_SEQ_READ:
            if (this->ctx.sqr.size <= this->ctx.sqr.readOffset) {
                return 0xFFFFFFFF;
            }
            return this->ctx.sqr.buffer[this->ctx.sqr.readOffset++];

        case VGS_ADDR_KEY_TYPE:
            switch (this->gamepadType) {
                case GamepadType::Keyboard: return VGS_KEY_ID_KEYBOARD;
                case GamepadType::XBOX: return VGS_KEY_ID_XBOX;
                case GamepadType::NintendoSwitch: return VGS_KEY_ID_SWITCH;
                case GamepadType::PlayStation: return VGS_KEY_ID_PS;
                default: return VGS_KEY_ID_UNKNOWN;
            }
        case VGS_ADDR_BUTTON_ID_A: return static_cast<uint32_t>(this->getButtonIdA());
        case VGS_ADDR_BUTTON_ID_B: return static_cast<uint32_t>(this->getButtonIdB());
        case VGS_ADDR_BUTTON_ID_X: return static_cast<uint32_t>(this->getButtonIdX());
        case VGS_ADDR_BUTTON_ID_Y: return static_cast<uint32_t>(this->getButtonIdY());
        case VGS_ADDR_BUTTON_ID_START: return static_cast<uint32_t>(this->getButtonIdStart());
        case VGS_ADDR_CAL_YEAR: return now()->tm_year + 1900;
        case VGS_ADDR_CAL_MONTH: return now()->tm_mon + 1;
        case VGS_ADDR_CAL_MDAY: return now()->tm_mday;
        case VGS_ADDR_CAL_HOUR: return now()->tm_hour;
        case VGS_ADDR_CAL_MINUTE: return now()->tm_min;
        case VGS_ADDR_CAL_SECOND: return now()->tm_sec;
        case VGS_ADDR_CAL2_YEAR: return now2()->tm_year + 1900;
        case VGS_ADDR_CAL2_MONTH: return now2()->tm_mon + 1;
        case VGS_ADDR_CAL2_MDAY: return now2()->tm_mday;
        case VGS_ADDR_CAL2_HOUR: return now2()->tm_hour;
        case VGS_ADDR_CAL2_MINUTE: return now2()->tm_min;
        case VGS_ADDR_CAL2_SECOND: return now2()->tm_sec;
        case VGS_ADDR_MOUSE_ENABLED: return this->mouseEnabledFlag ? 1 : 0;
        case VGS_ADDR_MOUSE_HIDDEN: return this->ctx.mouse.hidden ? 1 : 0;
        case VGS_ADDR_MOUSE_MOVING: return this->ctx.mouse.moved ? 1 : 0;
        case VGS_ADDR_MOUSE_X: return this->ctx.mouse.cx;
        case VGS_ADDR_MOUSE_Y: return this->ctx.mouse.cy;
        case VGS_ADDR_MOUSE_PATTERN: return this->ctx.mouse.ptn;
        case VGS_ADDR_MOUSE_PALETTE: return this->ctx.mouse.pal;
        case VGS_ADDR_MOUSE_SCROLL_V: return this->ctx.mouse.scrV;
        case VGS_ADDR_MOUSE_SCROLL_H: return this->ctx.mouse.scrH;
        case VGS_ADDR_MOUSE_LEFT: return this->ctx.mouse.left.pushing ? 1 : 0;
        case VGS_ADDR_MOUSE_LEFT_CLICK: return this->ctx.mouse.left.click ? 1 : 0;
        case VGS_ADDR_MOUSE_LEFT_CLICK_X: return this->ctx.mouse.left.pushStartX;
        case VGS_ADDR_MOUSE_LEFT_CLICK_Y: return this->ctx.mouse.left.pushStartY;
        case VGS_ADDR_MOUSE_RIGHT: return this->ctx.mouse.right.pushing ? 1 : 0;
        case VGS_ADDR_MOUSE_RIGHT_CLICK: return this->ctx.mouse.right.click ? 1 : 0;
        case VGS_ADDR_MOUSE_RIGHT_CLICK_X: return this->ctx.mouse.right.pushStartX;
        case VGS_ADDR_MOUSE_RIGHT_CLICK_Y: return this->ctx.mouse.right.pushStartY;
        case VGS_ADDR_YM2612_WRITE: return 0;
        case VGS_ADDR_YM2612_FREQ0: return ((VgmDriver*)this->vgmdrv)->getFrequency(ChipType::YM2612, 0);
        case VGS_ADDR_YM2612_FREQ1: return ((VgmDriver*)this->vgmdrv)->getFrequency(ChipType::YM2612, 1);
        case VGS_ADDR_YM2612_FREQ2: return ((VgmDriver*)this->vgmdrv)->getFrequency(ChipType::YM2612, 2);
        case VGS_ADDR_YM2612_FREQ3: return ((VgmDriver*)this->vgmdrv)->getFrequency(ChipType::YM2612, 3);
        case VGS_ADDR_YM2612_FREQ4: return ((VgmDriver*)this->vgmdrv)->getFrequency(ChipType::YM2612, 4);
        case VGS_ADDR_YM2612_FREQ5: return ((VgmDriver*)this->vgmdrv)->getFrequency(ChipType::YM2612, 5);
        case VGS_ADDR_YM2612_VOL0: return ((VgmDriver*)this->vgmdrv)->getChannelVolume(ChipType::YM2612, 0);
        case VGS_ADDR_YM2612_VOL1: return ((VgmDriver*)this->vgmdrv)->getChannelVolume(ChipType::YM2612, 1);
        case VGS_ADDR_YM2612_VOL2: return ((VgmDriver*)this->vgmdrv)->getChannelVolume(ChipType::YM2612, 2);
        case VGS_ADDR_YM2612_VOL3: return ((VgmDriver*)this->vgmdrv)->getChannelVolume(ChipType::YM2612, 3);
        case VGS_ADDR_YM2612_VOL4: return ((VgmDriver*)this->vgmdrv)->getChannelVolume(ChipType::YM2612, 4);
        case VGS_ADDR_YM2612_VOL5: return ((VgmDriver*)this->vgmdrv)->getChannelVolume(ChipType::YM2612, 5);
        case VGS_ADDR_YM2612_MUTE0: return ((VgmDriver*)this->vgmdrv)->getMute(ChipType::YM2612, 0) ? 1 : 0;
        case VGS_ADDR_YM2612_MUTE1: return ((VgmDriver*)this->vgmdrv)->getMute(ChipType::YM2612, 1) ? 1 : 0;
        case VGS_ADDR_YM2612_MUTE2: return ((VgmDriver*)this->vgmdrv)->getMute(ChipType::YM2612, 2) ? 1 : 0;
        case VGS_ADDR_YM2612_MUTE3: return ((VgmDriver*)this->vgmdrv)->getMute(ChipType::YM2612, 3) ? 1 : 0;
        case VGS_ADDR_YM2612_MUTE4: return ((VgmDriver*)this->vgmdrv)->getMute(ChipType::YM2612, 4) ? 1 : 0;
        case VGS_ADDR_YM2612_MUTE5: return ((VgmDriver*)this->vgmdrv)->getMute(ChipType::YM2612, 5) ? 1 : 0;
    }
    if (VGS_ADDR_USER <= address) {
        if (!this->subscribedInput) {
            putlog(LogLevel::W, "Ignored an user-defined I/O (IN:0x%X)", address);
        } else {
            return this->inputCallback(address);
        }
    }
    return 0xFFFFFFFF;
}

void VGSX::outPort(uint32_t address, uint32_t value)
{
    switch (address) {
        case VGS_ADDR_CONSOLE: // Console Output
            if (this->consoleCallback) {
                if ('\n' == value) {
                    this->consoleCallback(this->consoleBuffer);
                    this->consoleBufferLength = 0;
                    this->consoleBuffer[0] = '\0';
                } else if (this->consoleBufferLength < sizeof(this->consoleBuffer) - 1) {
                    this->consoleBuffer[this->consoleBufferLength++] = static_cast<char>(value);
                    this->consoleBuffer[this->consoleBufferLength] = '\0';
                }
            } else {
                fputc(value, stdout);
            }
            return;
        case VGS_ADDR_RANDOM: // Setup Random
            this->ctx.randomIndex = value & 0xFFFF;
            return;
        case VGS_ADDR_DMA_SOURCE: // DMA (Source)
            this->ctx.dma.source = value;
            return;
        case VGS_ADDR_DMA_DESTINATION: // DMA (Destination)
            this->ctx.dma.destination = value;
            return;
        case VGS_ADDR_DMA_ARGUMENT: // DMA (Argument)
            this->ctx.dma.argument = value;
            return;
        case VGS_ADDR_DMA_EXECUTE: // DMA (Execute)
            switch (value) {
                case 0: this->dmaMemcpy(); break;
                case 1: this->dmaMemset(); break;
                case 2: this->dmaU2S(); break;
            }
            return;

        // Angle
        case VGS_ADDR_ANGLE_X1: this->ctx.angle.x1 = (int32_t)value; return;
        case VGS_ADDR_ANGLE_Y1: this->ctx.angle.y1 = (int32_t)value; return;
        case VGS_ADDR_ANGLE_X2: this->ctx.angle.x2 = (int32_t)value; return;
        case VGS_ADDR_ANGLE_Y2: this->ctx.angle.y2 = (int32_t)value; return;
        case VGS_ADDR_ANGLE_DEGREE:
            this->ctx.angle.degree = (int32_t)value;
            this->ctx.angle.degree %= 360;
            if (this->ctx.angle.degree < 0) {
                this->ctx.angle.degree += 360;
            }
            return;

        case VGS_ADDR_YM2612_WRITE:
            ((VgmDriver*)this->vgmdrv)->queueDirectWrite(value);
            return;
        case VGS_ADDR_VGM_PLAY: // Play VGM
            value &= 0xFFFF;
            if (this->ctx.vgmData[value].data) {
                auto helper = (VgmDriver*)this->vgmdrv;
                if (!helper->load(this->ctx.vgmData[value].data, this->ctx.vgmData[value].size)) {
                    helper->setEnded();
                }
                this->ctx.vgmPause = false;
                this->ctx.vgmFadeout = 0;
            }
            return;

        case VGS_ADDR_VGM_PLAY_OPT:
            switch (value) {
                case VGS_VGM_OPT_STOP:
                    stopVgm();
                    break;
                case VGS_VGM_OPT_PAUSE: this->ctx.vgmPause = true; break;
                case VGS_VGM_OPT_RESUME: this->ctx.vgmPause = false; break;
                case VGS_VGM_OPT_FADEOUT:
                    if (0 == this->ctx.vgmFadeout) {
                        this->ctx.vgmFadeout = 1;
                    }
                    break;
            }
            return;

        case VGS_ADDR_VGM_MASTER:
            this->ctx.vgmMasterVolume = value < VGS_MASTER_VOLUME_MAX ? value : VGS_MASTER_VOLUME_MAX - 1;
            return;

        case VGS_ADDR_SFX_MASTER:
            this->ctx.sfxMasterVolume = value < VGS_MASTER_VOLUME_MAX ? value : VGS_MASTER_VOLUME_MAX - 1;
            return;

        case VGS_ADDR_SFX_PLAY: // Play SFX
            value &= 0xFF;
            if (this->ctx.sfxData[value].data) {
                this->ctx.sfxData[value].index = 0;
                this->ctx.sfxData[value].play = true;
            }
            return;

        case VGS_ADDR_SFX_STOP:
            this->ctx.sfxData[value & 0xFF].play = false;
            return;

        case VGS_ADDR_YM2612_MUTE0: ((VgmDriver*)this->vgmdrv)->setMute(ChipType::YM2612, 0, 0 != value); return;
        case VGS_ADDR_YM2612_MUTE1: ((VgmDriver*)this->vgmdrv)->setMute(ChipType::YM2612, 1, 0 != value); return;
        case VGS_ADDR_YM2612_MUTE2: ((VgmDriver*)this->vgmdrv)->setMute(ChipType::YM2612, 2, 0 != value); return;
        case VGS_ADDR_YM2612_MUTE3: ((VgmDriver*)this->vgmdrv)->setMute(ChipType::YM2612, 3, 0 != value); return;
        case VGS_ADDR_YM2612_MUTE4: ((VgmDriver*)this->vgmdrv)->setMute(ChipType::YM2612, 4, 0 != value); return;
        case VGS_ADDR_YM2612_MUTE5: ((VgmDriver*)this->vgmdrv)->setMute(ChipType::YM2612, 5, 0 != value); return;

        case VGS_ADDR_SAVE_ADDRESS: // Save Data
            this->ctx.save.address = value;
            return;
        case VGS_ADDR_SAVE_EXECUTE: // Execute Save
            this->ctx.save.address &= 0x00FFFFFF;
            if (this->validSaveRegion(this->ctx.save.address, value)) {
                this->implicitSave = {this->ctx.save.address, value};
                this->writeSaveData(this->ctx.save.address, value);
            }
            return;
        case VGS_ADDR_SAVE_LOAD_SIZE:
            this->ctx.save.size = value;
            return;
        case VGS_ADDR_SAVE_IMPLICIT:
            this->implicitSaveEnabled = value != 0;
            return;

        case VGS_ADDR_SEQ_OPEN_W: // Sequencial Open for Write
            this->ctx.sqw.index = value & 0xFF;
            this->ctx.sqw.size = 0;
            return;

        case VGS_ADDR_SEQ_WRITE: // Write Sequencial Data
            if (this->ctx.sqw.size < sizeof(this->ctx.sqw.buffer)) {
                this->ctx.sqw.buffer[this->ctx.sqw.size++] = value & 0xFF;
            }
            return;

        case VGS_ADDR_SEQ_COMMIT: {
            char fname[80];
            snprintf(fname, sizeof(fname), "save%03d.dat", (int)this->ctx.sqw.index);
            std::string path = saveDataDir;
            path += fname;
            FILE* fp = fopen(path.c_str(), "wb");
            if (fp) {
                if (this->ctx.sqw.size != fwrite(this->ctx.sqw.buffer, 1, this->ctx.sqw.size, fp)) {
                    putlog(LogLevel::E, "file write error (%s)", fname);
                } else {
                    putlog(LogLevel::N, "%s wrote (%u bytes)", fname, this->ctx.sqw.size);
                }
                fclose(fp);
            }
            return;
        }

        case VGS_ADDR_SEQ_OPEN_R: {
            this->ctx.sqr.index = value & 0xFF;
            char fname[80];
            snprintf(fname, sizeof(fname), "save%03d.dat", (int)this->ctx.sqr.index);
            std::string path = saveDataDir;
            path += fname;
            FILE* fp = fopen(path.c_str(), "rb");
            if (fp) {
                this->ctx.sqr.size = fread(this->ctx.sqr.buffer, 1, sizeof(this->ctx.sqr.buffer), fp);
                putlog(LogLevel::N, "%s read (%u bytes)", fname, this->ctx.sqr.size);
                fclose(fp);
            } else {
                putlog(LogLevel::E, "File not found (%s)", fname);
                this->ctx.sqr.size = 0;
            }
            this->ctx.sqr.readOffset = 0;
            return;
        }

        case VGS_ADDR_MIDI_DATA: midi.clear(); return;
        case VGS_ADDR_KEYBOARD_MODE:
            keyboard.enabled = value != 0;
            return;
        case VGS_ADDR_KEYBOARD_READ:
            keyboard.readStatus = 1;
            if (keyboard.enabled && value >= RAM_BASE && value <= RAM_LIMIT - sizeof(keyboard.state)) {
                memcpy(&ctx.ram[value - RAM_BASE], keyboard.state, sizeof(keyboard.state));
                keyboard.readStatus = 0;
            }
            return;
        case VGS_ADDR_KEY_TYPE:
            switch (value) {
                case VGS_KEY_ID_KEYBOARD: this->gamepadType = GamepadType::Keyboard; return;
                case VGS_KEY_ID_XBOX: this->gamepadType = GamepadType::XBOX; return;
                case VGS_KEY_ID_SWITCH: this->gamepadType = GamepadType::NintendoSwitch; return;
                case VGS_KEY_ID_PS: this->gamepadType = GamepadType::PlayStation; return;
                default: this->gamepadType = GamepadType::Unknown; return;
            }

        case VGS_ADDR_BUTTON_ID:
            switch (value) {
                case VGS_BUTTON_ID_A: this->ctx.getNameId = ButtonId::A; return;
                case VGS_BUTTON_ID_B: this->ctx.getNameId = ButtonId::B; return;
                case VGS_BUTTON_ID_X: this->ctx.getNameId = ButtonId::X; return;
                case VGS_BUTTON_ID_Y: this->ctx.getNameId = ButtonId::Y; return;
                case VGS_BUTTON_ID_Z: this->ctx.getNameId = ButtonId::Z; return;
                case VGS_BUTTON_ID_S: this->ctx.getNameId = ButtonId::S; return;
                case VGS_BUTTON_ID_CROSS: this->ctx.getNameId = ButtonId::Cross; return;
                case VGS_BUTTON_ID_CIRCLE: this->ctx.getNameId = ButtonId::Circle; return;
                case VGS_BUTTON_ID_TRIANGLE: this->ctx.getNameId = ButtonId::Triangle; return;
                case VGS_BUTTON_ID_SQUARE: this->ctx.getNameId = ButtonId::Square; return;
                case VGS_BUTTON_ID_START: this->ctx.getNameId = ButtonId::Start; return;
                case VGS_BUTTON_ID_SPACE: this->ctx.getNameId = ButtonId::Space; return;
                case VGS_BUTTON_ID_PLUS: this->ctx.getNameId = ButtonId::Plus; return;
                case VGS_BUTTON_ID_OPTIONS: this->ctx.getNameId = ButtonId::Options; return;
                default: this->ctx.getNameId = ButtonId::Unknown; return;
            }
        case VGS_ADDR_BUTTON_NAME: {
            uint32_t addr = value & 0x00FFFFFF;
            if (0xF00000 <= addr && static_cast<uint64_t>(addr) + 16 <= 0x1000000ULL) {
                addr &= 0x0FFFFF;
                auto str = getButtonIdString(this->ctx.getNameId);
                memcpy(&this->ctx.ram[addr], str.c_str(), str.length() + 1);
            }
            return;
        }
        case VGS_ADDR_MOUSE_HIDDEN: {
            if (value) {
                this->mouseHidden();
            } else {
                this->mouseShow();
            }
            break;
        }
        case VGS_ADDR_MOUSE_PATTERN:
            this->mouseSetPattern(value);
            break;
        case VGS_ADDR_MOUSE_PALETTE:
            this->mouseSetPalette(value);
            break;
        case VGS_ADDR_RESET:
            this->reset();
            return;

        case VGS_ADDR_ABORT:
            this->exitFlag = true;
            this->exitCode = (int32_t)value;
            logStackTrace(*this);
            return;

        case VGS_ADDR_EXIT:
            this->saveImplicit();
            this->exitFlag = true;
            this->exitCode = (int32_t)value;
            return;
    }
    if (VGS_ADDR_USER <= address) {
        if (!this->subscribedOutput) {
            putlog(LogLevel::W, "Ignored an user-defined I/O (OUT:0x%X = 0x%X)", address, value);
        } else {
            this->outputCallback(address, value);
        }
    }
}

void VGSX::dmaMemcpy()
{
    const uint32_t size = this->ctx.dma.argument;
    uint32_t destination = this->ctx.dma.destination & 0x00FFFFFF;
    uint32_t source = this->ctx.dma.source & 0x00FFFFFF;

    // putlog(LogLevel::I, "DMA_copy: dest=0x%06X, src=0x%06X, size=%u", destination, source, size);

    // validate size
    if (1 <= size && size <= 0x100000) {
        const uint64_t destinationEnd = static_cast<uint64_t>(destination) + size;
        // validate destination (RAM: 0xF00000..0xFFFFFF, end-exclusive: 0x1000000)
        if (0xF00000 <= destination && destinationEnd <= 0x1000000ULL) {
            // validate source
            if (source < this->ctx.programSize) {
                const uint64_t sourceEnd = static_cast<uint64_t>(source) + size;
                if (sourceEnd <= this->ctx.programSize) {
                    // Execute copy from ROM to RAM
                    memcpy(&this->ctx.ram[destination & 0x0FFFFF],
                           &this->ctx.program[source],
                           size);
                    return;
                }
            } else if (0xF00000 <= source) {
                const uint64_t sourceEnd = static_cast<uint64_t>(source) + size;
                if (sourceEnd <= 0x1000000ULL) {
                    // Execute copy from RAM to RAM
                    memmove(&this->ctx.ram[destination & 0x0FFFFF],
                            &this->ctx.ram[source & 0x0FFFFF],
                            size);
                    return;
                }
            }
        }
    }
    putlog(LogLevel::W, "Ignored an invalid DMA_copy(0x%06X, 0x%06X, %u)", destination, source, size);
}

void VGSX::dmaMemset()
{
    uint32_t destination = this->ctx.dma.destination & 0x00FFFFFF;
    const uint8_t c = this->ctx.dma.source & 0xFF;
    const uint32_t size = this->ctx.dma.argument;

    // putlog(LogLevel::I, "DMA_set: dest=0x%06X, char=0x%02X, size=%u", destination, c, size);

    // validate size
    if (1 <= size && size <= 0x100000) {
        const uint64_t destinationEnd = static_cast<uint64_t>(destination) + size;
        // validate destination (RAM: 0xF00000..0xFFFFFF, end-exclusive: 0x1000000)
        if (0xF00000 <= destination && destinationEnd <= 0x1000000ULL) {
            // Bulk set to RAM
            memset(&this->ctx.ram[destination & 0x0FFFFF], c, size);
            return;
        }
    }
    putlog(LogLevel::W, "Ignored an invalid DMA_set(0x%06X, 0x%02X, %u)", destination, c, size);
}

uint32_t VGSX::dmaSearch()
{
    uint8_t search = this->ctx.dma.argument & 0xFF;
    uint32_t ptr = this->ctx.dma.source & 0x00FFFFFF;
    uint32_t result = 0;

    // putlog(LogLevel::I, "DMA_search(0x%06X, 0x%02X)", ptr, search);

    // validate source
    if (ptr < this->ctx.programSize) {
        // Search from ROM
        for (; ptr < this->ctx.programSize; ptr++, result++) {
            if (this->ctx.program[ptr] == search) {
                return result; // found
            }
        }
        return 0; // not found
    } else if (0xF00000 <= ptr && ptr <= 0xFFFFFF) {
        // Search from RAM
        ptr &= 0x0FFFFF;
        for (; ptr < 0x100000; ptr++, result++) {
            if (this->ctx.ram[ptr] == search) {
                return result; // found
            }
        }
        return 0; // not found
    }
    putlog(LogLevel::W, "Ignored an invalid DMA_search(0x%06X, 0x%02X)", ptr, search);
    return 0;
}

void VGSX::dmaU2S()
{
    uint32_t destination = this->ctx.dma.destination & 0x00FFFFFF;
    uint32_t source = this->ctx.dma.source & 0x00FFFFFF;

    // putlog(LogLevel::I, "DMA_u2s: dest=0x%06X, src=0x%06X", destination, source);

    // validate destination
    if (0xF00000 <= destination && destination <= 0xFFFFFF) {
        // validate source
        if (source < this->ctx.programSize) {
            u2s(&this->ctx.ram[destination & 0x0FFFFF],
                &this->ctx.program[source]);
            return;
        } else if (0xF00000 <= source && source <= 0xFFFFFF) {
            u2s(&this->ctx.ram[destination & 0x0FFFFF],
                &this->ctx.ram[source & 0x0FFFFF]);
            return;
        }
    }
    putlog(LogLevel::W, "Ignored an invalid DMA_u2s(0x%06X, 0x%06X)", destination, source);
}

void VGSX::u2s(uint8_t* dest, const uint8_t* src)
{
    while (*src) {
        if ((0b11000000 & *src) == 0b11000000) {
            // Multi bytes character
            int length;
            if (0 == (*src & 0b00100000)) {
                length = 2;
            } else if (0 == (*src & 0b00010000)) {
                length = 3;
            } else if (0 == (*src & 0b00001000)) {
                length = 4;
            } else {
                length = 1; // do not infinity loop
            }
            uint32_t mbcs = 0;
            for (int i = 0; i < length; i++) {
                mbcs <<= 8;
                mbcs |= src[i];
            }
            uint32_t sjis = utf8_to_sjis(mbcs);
            if (sjis) {
                dest[0] = (sjis & 0xFF00) >> 8;
                dest[1] = sjis & 0xFF;
                dest += 2;
            } else {
                dest[0] = '?'; // not JIS
                dest++;
            }
            src += length;
        } else {
            // Single Byte Character
            *dest = *src;
            dest++;
            src++;
        }
    }
    *dest = 0;
}

VGSX::ButtonId VGSX::getButtonIdA()
{
    switch (this->gamepadType) {
        case GamepadType::Keyboard: return ButtonId::Z;
        case GamepadType::XBOX: return ButtonId::A;
        case GamepadType::NintendoSwitch: return ButtonId::A;
        case GamepadType::PlayStation: return ButtonId::Cross;
        default: return ButtonId::Unknown;
    }
}

VGSX::ButtonId VGSX::getButtonIdB()
{
    switch (this->gamepadType) {
        case GamepadType::Keyboard: return ButtonId::X;
        case GamepadType::XBOX: return ButtonId::B;
        case GamepadType::NintendoSwitch: return ButtonId::B;
        case GamepadType::PlayStation: return ButtonId::Circle;
        default: return ButtonId::Unknown;
    }
}

VGSX::ButtonId VGSX::getButtonIdX()
{
    switch (this->gamepadType) {
        case GamepadType::Keyboard: return ButtonId::A;
        case GamepadType::XBOX: return ButtonId::X;
        case GamepadType::NintendoSwitch: return ButtonId::X;
        case GamepadType::PlayStation: return ButtonId::Square;
        default: return ButtonId::Unknown;
    }
}

VGSX::ButtonId VGSX::getButtonIdY()
{
    switch (this->gamepadType) {
        case GamepadType::Keyboard: return ButtonId::S;
        case GamepadType::XBOX: return ButtonId::Y;
        case GamepadType::NintendoSwitch: return ButtonId::Y;
        case GamepadType::PlayStation: return ButtonId::Triangle;
        default: return ButtonId::Unknown;
    }
}

VGSX::ButtonId VGSX::getButtonIdStart()
{
    switch (this->gamepadType) {
        case GamepadType::Keyboard: return ButtonId::Space;
        case GamepadType::XBOX: return ButtonId::Start;
        case GamepadType::NintendoSwitch: return ButtonId::Plus;
        case GamepadType::PlayStation: return ButtonId::Options;
        default: return ButtonId::Unknown;
    }
}

void VGSX::subscribeInput(std::function<uint32_t(uint32_t port)> callback)
{
    this->subscribedInput = true;
    this->inputCallback = callback;
}

void VGSX::subscribeOutput(std::function<void(uint32_t port, uint32_t value)> callback)
{
    this->subscribedOutput = true;
    this->outputCallback = callback;
}

void VGSX::mouseUpdate(int x, int y, bool left, bool right, int scrV, int scrH)
{
    if (!this->mouseEnabledFlag) {
        return;
    }
    this->ctx.mouse.px = this->ctx.mouse.cx;
    this->ctx.mouse.py = this->ctx.mouse.cy;
    this->ctx.mouse.cx = x;
    this->ctx.mouse.cy = y;
    this->ctx.mouse.scrV = this->mouseScrollReverseVFlag ? -scrV : scrV;
    this->ctx.mouse.scrH = scrH;
    if (0 <= x && x < 320 && 0 <= y && y < 200) {
        if (0 < this->ctx.mouse.px && 0 < this->ctx.mouse.py) {
            this->ctx.mouse.moved = this->ctx.mouse.px != this->ctx.mouse.cx || this->ctx.mouse.py != this->ctx.mouse.cy;
        }
    } else {
        this->ctx.mouse.moved = false; // The outside of the screen (= Not Moved)
    }
    updateMouseButtonStatus(&this->ctx.mouse.left, left, x, y);
    updateMouseButtonStatus(&this->ctx.mouse.right, right, x, y);
}

void VGSX::updateMouseButtonStatus(MouseButtonStatus* button, bool pushing, int x, int y)
{
    button->click = false;
    if (button->pushing) {
        if (pushing) {
            button->keepPushingFrames++;
        } else {
            if (button->keepPushingFrames < 30 && 0 < x && 0 < y && x < 320 && y < 200) {
                button->click = true;
            }
            button->keepPushingFrames = 0;
            button->pushing = false;
        }
    } else {
        if (pushing) {
            button->keepPushingFrames = 0;
            button->pushing = true;
            button->pushStartX = x;
            button->pushStartY = y;
        }
    }
}
