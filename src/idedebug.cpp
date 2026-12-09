/* idedebug.cpp */

/*
 * Source level debugger for the VirtualT IDE.
 *
 * Copyright 2026 the VirtualT contributors
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY THE AUTHOR AND CONTRIBUTORS ``AS IS'' AND
 * ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
 * ARE DISCLAIMED.  IN NO EVENT SHALL THE AUTHOR OR CONTRIBUTORS BE LIABLE
 * FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
 * DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS
 * OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION)
 * HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT
 * LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY
 * OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF
 * SUCH DAMAGE.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <limits.h>
#ifdef WIN32
#include <windows.h>
#define strcasecmp _stricmp
#endif

#include "idedebug.h"
#include "m100emu.h"
#include "memory.h"

/* cpu.h defines the 8085 registers as single letter macros (A, B, PC, ...),
   so it comes last and the code below avoids those names */
#include "cpu.h"

#define ADDR_SPACE		65536

/* The emulator's monitor callback is a plain function */
static VT_IdeDebug*	gpDebugger = NULL;

static void debug_monitor_trampoline(int reason)
{
	if (gpDebugger != NULL)
		gpDebugger->Monitor(reason);
}

/*
============================================================================
Construction
============================================================================
*/
VT_IdeDebug::VT_IdeDebug()
{
	m_Loaded = 0;
	m_AddrFile.assign(ADDR_SPACE, -1);
	m_AddrLine.assign(ADDR_SPACE, 0);
	m_LineStart.assign(ADDR_SPACE, 0);
	m_BpAddr.assign(ADDR_SPACE, 0);
	m_Attached = 0;
	m_Mode = STEP_NONE;
	m_StartSP = 0;
	m_TempAddr = -1;
	m_StopReported = 0;
	m_ReportedPC = -1;
	m_StopByUs = 0;
	m_CurLine = 0;
	m_pStopFunc = NULL;
	m_pStopOpaque = NULL;
}

VT_IdeDebug::~VT_IdeDebug()
{
	Detach();
}

/*
============================================================================
Returns an absolute path with links resolved, so the same file always
compares equal however it was named.
============================================================================
*/
std::string VT_IdeDebug::Normalize(const char* path)
{
	if (path == NULL || *path == '\0')
		return std::string();
#ifdef WIN32
	char	full[_MAX_PATH];
	if (_fullpath(full, path, sizeof(full)) != NULL)
	{
		for (char* p = full; *p; p++)
			if (*p == '\\')
				*p = '/';
		return std::string(full);
	}
#else
	char	full[PATH_MAX];
	if (realpath(path, full) != NULL)
		return std::string(full);
#endif
	return std::string(path);
}

/*
============================================================================
Loads a .dbg file.  Returns the number of source lines found.
============================================================================
*/
int VT_IdeDebug::Load(const char* dbgPath)
{
	FILE*	fd;
	char	lineBuf[1024];
	int		lines = 0;

	Unload();
	if ((fd = fopen(dbgPath, "rb")) == NULL)
		return 0;

	while (fgets(lineBuf, sizeof(lineBuf), fd) != NULL)
	{
		int		addr, fileIdx;
		long	line;
		char	name[512];

		lineBuf[strcspn(lineBuf, "\r\n")] = '\0';
		if (strncmp(lineBuf, "FILE ", 5) == 0)
		{
			char* pPath = strchr(lineBuf + 5, ' ');
			if (sscanf(lineBuf + 5, "%d", &fileIdx) == 1 && pPath != NULL &&
				fileIdx >= 0 && fileIdx < 4096)
			{
				if ((int) m_Files.size() <= fileIdx)
					m_Files.resize(fileIdx + 1);
				m_Files[fileIdx] = Normalize(pPath + 1);
			}
		}
		else if (strncmp(lineBuf, "LINE ", 5) == 0)
		{
			if (sscanf(lineBuf + 5, "%X %d %ld", &addr, &fileIdx, &line) != 3)
				continue;
			addr &= 0xFFFF;
			m_AddrFile[addr] = fileIdx;
			m_AddrLine[addr] = (int) line;
			m_LineStart[addr] = 1;
			std::pair<int,int> key(fileIdx, (int) line);
			std::map<std::pair<int,int>,int>::iterator it = m_LineAddr.find(key);
			if (it == m_LineAddr.end() || addr < it->second)
				m_LineAddr[key] = addr;
			lines++;
		}
		else if (strncmp(lineBuf, "SYM ", 4) == 0)
		{
			if (sscanf(lineBuf + 4, "%X %511s", &addr, name) != 2)
				continue;
			addr &= 0xFFFF;
			m_Symbols[name] = addr;
			if (m_AddrSymbols.find(addr) == m_AddrSymbols.end())
				m_AddrSymbols[addr] = name;
		}
	}
	fclose(fd);

	// The bytes after a line's first byte belong to that line too
	int lastFile = -1, lastLine = 0;
	for (int a = 0; a < ADDR_SPACE; a++)
	{
		if (m_LineStart[a])
		{
			lastFile = m_AddrFile[a];
			lastLine = m_AddrLine[a];
		}
		else if (lastFile >= 0 && a > 0 && m_AddrFile[a - 1] >= 0)
		{
			// Only continue a line through the next few bytes (an instruction
			// is at most 3 bytes); data lines are marked line by line
			int start = a;
			while (start > 0 && !m_LineStart[start])
				start--;
			if (a - start < 3)
			{
				m_AddrFile[a] = lastFile;
				m_AddrLine[a] = lastLine;
			}
		}
	}

	m_Loaded = lines > 0;
	ResolveBreakpoints();
	return lines;
}

void VT_IdeDebug::Unload(void)
{
	m_Loaded = 0;
	m_Files.clear();
	m_AddrFile.assign(ADDR_SPACE, -1);
	m_AddrLine.assign(ADDR_SPACE, 0);
	m_LineStart.assign(ADDR_SPACE, 0);
	m_LineAddr.clear();
	m_Symbols.clear();
	m_AddrSymbols.clear();
	ResolveBreakpoints();
}

/*
============================================================================
Source lookups
============================================================================
*/
int VT_IdeDebug::LineForAddress(int addr, std::string& file, int& line) const
{
	addr &= 0xFFFF;
	int idx = m_AddrFile[addr];
	if (idx < 0 || idx >= (int) m_Files.size())
		return 0;
	file = m_Files[idx];
	line = m_AddrLine[addr];
	return 1;
}

int VT_IdeDebug::AddressForLine(const std::string& file, int line) const
{
	for (int idx = 0; idx < (int) m_Files.size(); idx++)
	{
		if (m_Files[idx] != file)
			continue;
		std::map<std::pair<int,int>,int>::const_iterator it =
			m_LineAddr.find(std::pair<int,int>(idx, line));
		if (it != m_LineAddr.end())
			return it->second;
	}
	return -1;
}

/* The first line at or after line that has code, or -1 */
int VT_IdeDebug::NextCodeLine(const std::string& file, int line) const
{
	int best = -1;
	for (int idx = 0; idx < (int) m_Files.size(); idx++)
	{
		if (m_Files[idx] != file)
			continue;
		std::map<std::pair<int,int>,int>::const_iterator it =
			m_LineAddr.lower_bound(std::pair<int,int>(idx, line));
		if (it != m_LineAddr.end() && it->first.first == idx)
		{
			if (best < 0 || it->first.second < best)
				best = it->first.second;
		}
	}
	return best;
}

int VT_IdeDebug::SymbolAddress(const std::string& name, int& addr) const
{
	std::map<std::string,int>::const_iterator it = m_Symbols.find(name);
	if (it == m_Symbols.end())
	{
		// Try ignoring case
		for (it = m_Symbols.begin(); it != m_Symbols.end(); ++it)
		{
			if (strcasecmp(it->first.c_str(), name.c_str()) == 0)
				break;
		}
		if (it == m_Symbols.end())
			return 0;
	}
	addr = it->second;
	return 1;
}

std::string VT_IdeDebug::SymbolAt(int addr) const
{
	std::map<int,std::string>::const_iterator it = m_AddrSymbols.find(addr & 0xFFFF);
	return it == m_AddrSymbols.end() ? std::string() : it->second;
}

/*
============================================================================
Breakpoints
============================================================================
*/
/* Toggles a breakpoint.  A line without code moves the breakpoint to the
   next line that has code, as long as debug info is loaded.  Returns the
   line the breakpoint is on, or 0 if it was removed. */
int VT_IdeDebug::ToggleBreakpoint(const char* file, int line)
{
	std::string path = Normalize(file);
	std::pair<std::string,int> key(path, line);

	if (m_Breakpoints.find(key) != m_Breakpoints.end())
	{
		m_Breakpoints.erase(key);
		ResolveBreakpoints();
		return 0;
	}

	if (m_Loaded && AddressForLine(path, line) < 0)
	{
		int next = NextCodeLine(path, line);
		if (next > 0)
		{
			line = next;
			key.second = line;
			if (m_Breakpoints.find(key) != m_Breakpoints.end())
			{
				m_Breakpoints.erase(key);
				ResolveBreakpoints();
				return 0;
			}
		}
	}
	m_Breakpoints.insert(key);
	ResolveBreakpoints();
	return line;
}

void VT_IdeDebug::AddBreakpoint(const char* file, int line)
{
	m_Breakpoints.insert(std::pair<std::string,int>(Normalize(file), line));
	ResolveBreakpoints();
}

int VT_IdeDebug::HasBreakpoint(const char* file, int line) const
{
	return m_Breakpoints.find(std::pair<std::string,int>(Normalize(file), line)) !=
		m_Breakpoints.end();
}

void VT_IdeDebug::ClearBreakpoints(void)
{
	m_Breakpoints.clear();
	ResolveBreakpoints();
}

void VT_IdeDebug::ResolveBreakpoints(void)
{
	m_BpAddr.assign(ADDR_SPACE, 0);
	std::set<std::pair<std::string,int> >::const_iterator it;
	for (it = m_Breakpoints.begin(); it != m_Breakpoints.end(); ++it)
	{
		int addr = AddressForLine(it->first, it->second);
		if (addr >= 0)
			m_BpAddr[addr] = 1;
	}
}

/*
============================================================================
Session file: "BP <line> <path>" and "WATCH <expression>" lines
============================================================================
*/
void VT_IdeDebug::LoadSession(const char* path)
{
	FILE*	fd;
	char	lineBuf[1024];
	int		line;

	m_Breakpoints.clear();
	m_Watch.clear();
	if ((fd = fopen(path, "rb")) != NULL)
	{
		while (fgets(lineBuf, sizeof(lineBuf), fd) != NULL)
		{
			lineBuf[strcspn(lineBuf, "\r\n")] = '\0';
			if (strncmp(lineBuf, "BP ", 3) == 0)
			{
				char* pPath = strchr(lineBuf + 3, ' ');
				if (sscanf(lineBuf + 3, "%d", &line) == 1 && pPath != NULL)
					m_Breakpoints.insert(std::pair<std::string,int>(pPath + 1, line));
			}
			else if (strncmp(lineBuf, "WATCH ", 6) == 0)
			{
				m_Watch += lineBuf + 6;
				m_Watch += "\n";
			}
		}
		fclose(fd);
	}
	ResolveBreakpoints();
}

void VT_IdeDebug::SaveSession(const char* path) const
{
	FILE* fd;

	// Watch expressions, skipping blank lines and ; comments
	std::vector<std::string> watches;
	size_t start = 0;
	while (start < m_Watch.size())
	{
		size_t end = m_Watch.find('\n', start);
		if (end == std::string::npos)
			end = m_Watch.size();
		std::string expr = m_Watch.substr(start, end - start);
		size_t first = expr.find_first_not_of(" \t\r");
		if (first != std::string::npos && expr[first] != ';')
			watches.push_back(expr);
		start = end + 1;
	}

	if (m_Breakpoints.empty() && watches.empty())
	{
		remove(path);
		return;
	}
	if ((fd = fopen(path, "wb")) == NULL)
		return;
	fprintf(fd, "; VirtualT IDE debug session: breakpoints and watch expressions\n");
	std::set<std::pair<std::string,int> >::const_iterator it;
	for (it = m_Breakpoints.begin(); it != m_Breakpoints.end(); ++it)
		fprintf(fd, "BP %d %s\n", it->second, it->first.c_str());
	for (size_t i = 0; i < watches.size(); i++)
		fprintf(fd, "WATCH %s\n", watches[i].c_str());
	fclose(fd);
}

/*
============================================================================
Running and stepping.  While attached, Monitor() runs before every
instruction.  Setting gStopped makes the emulator wait (processing GUI
events) until it is cleared again.
============================================================================
*/
void VT_IdeDebug::Attach(void)
{
	if (m_Attached)
		return;
	gpDebugger = this;
	if (debug_set_monitor_callback(debug_monitor_trampoline) >= 0)
	{
		gDebugActive++;
		m_Attached = 1;
	}
	m_StopReported = 0;
	m_ReportedPC = -1;
}

void VT_IdeDebug::Detach(void)
{
	if (!m_Attached)
		return;
	debug_clear_monitor_callback(debug_monitor_trampoline);
	gDebugActive--;
	m_Attached = 0;
	m_Mode = STEP_NONE;
	m_TempAddr = -1;
	m_CurFile.clear();
	m_CurLine = 0;
	m_StopReason.clear();

	// Let the program run on if we stopped it
	if (m_StopByUs && gStopped)
		gStopped = 0;
	m_StopByUs = 0;
}

int VT_IdeDebug::Stopped(void) const
{
	return m_Attached && gStopped;
}

void VT_IdeDebug::Resume(int mode)
{
	Attach();
	m_Mode = mode;
	m_TempAddr = -1;
	m_StartSP = SP;
	m_StopReported = 0;
	m_ReportedPC = -1;
	m_CurFile.clear();
	m_CurLine = 0;
	m_StopReason.clear();
	m_StopByUs = 0;
	gStopped = 0;
}

void VT_IdeDebug::Continue(void)
{
	Resume(STEP_NONE);
}

void VT_IdeDebug::RunTo(int addr)
{
	Resume(STEP_NONE);
	m_TempAddr = addr & 0xFFFF;
}

void VT_IdeDebug::Step(int mode)
{
	Resume(mode);
}

void VT_IdeDebug::Break(void)
{
	Attach();
	m_StopReason = "Paused";
	m_StopByUs = 1;
	m_StopReported = 0;
	gStopped = 1;
}

void VT_IdeDebug::Monitor(int reason)
{
	if (reason != DEBUG_PC_CHANGED)
		return;

	int pc = PC;
	if (!gStopped)
	{
		// Fast path, taken for nearly every instruction: no breakpoint, not
		// the run to cursor address, and not the start of a line to step to
		if (!m_BpAddr[pc] && pc != m_TempAddr && (m_Mode == STEP_NONE || !m_LineStart[pc]))
			return;

		int stop = 0;

		// The emulator calls us before each instruction and never twice for
		// the instruction it stopped on, so every call is a new instruction
		if (m_BpAddr[pc])
		{
			stop = 1;
			m_StopReason = "Breakpoint";
		}
		else if (pc == m_TempAddr)
		{
			stop = 1;
			m_StopReason = "Run to cursor";
		}
		else if (m_LineStart[pc])
		{
			int sp = SP;
			if (m_Mode == STEP_INTO ||
				(m_Mode == STEP_OVER && sp >= m_StartSP) ||
				(m_Mode == STEP_OUT && sp > m_StartSP))
			{
				stop = 1;
				m_StopReason = "Step";
			}
		}
		if (!stop)
			return;
		m_Mode = STEP_NONE;
		m_TempAddr = -1;
		m_StopByUs = 1;
		gStopped = 1;
	}

	// Report a stop (ours, or the CPU Registers window's) once per location
	if (!m_StopReported || pc != m_ReportedPC)
	{
		m_StopReported = 1;
		m_ReportedPC = pc;
		if (m_StopReason.empty())
			m_StopReason = "Stopped";
		if (!LineForAddress(pc, m_CurFile, m_CurLine))
		{
			m_CurFile.clear();
			m_CurLine = 0;
		}
		if (m_pStopFunc != NULL)
			m_pStopFunc(m_pStopOpaque);
	}
}

int VT_IdeDebug::IsCurrentLine(const char* file, int line) const
{
	if (!Stopped() || m_CurFile.empty() || line != m_CurLine)
		return 0;
	return Normalize(file) == m_CurFile;
}

/*
============================================================================
Text for the Debug tab
============================================================================
*/
std::string VT_IdeDebug::StatusText(void) const
{
	char	str[512];

	if (!m_Attached)
		return m_Loaded ? "Not debugging.  Debug > Start / Continue (F5) to start."
			: "No debug information.  Turn on Generate Debug Info in Project Settings "
			  "(Assembler and Linker) and build the project.";
	if (!gStopped)
		return "Running...";

	int pc = PC;
	std::string where;
	if (!m_CurFile.empty())
	{
		const char* pName = strrchr(m_CurFile.c_str(), '/');
		snprintf(str, sizeof(str), "  %s line %d", pName ? pName + 1 : m_CurFile.c_str(),
			m_CurLine);
		where = str;
	}
	else
		where = "  (no source for this address)";

	// The nearest label at or before PC
	std::string label;
	std::map<int,std::string>::const_iterator it = m_AddrSymbols.upper_bound(pc);
	if (it != m_AddrSymbols.begin())
	{
		--it;
		if (pc - it->first < 256 && !m_CurFile.empty())
		{
			if (pc == it->first)
				snprintf(str, sizeof(str), "  (%s)", it->second.c_str());
			else
				snprintf(str, sizeof(str), "  (%s+%d)", it->second.c_str(), pc - it->first);
			label = str;
		}
	}

	snprintf(str, sizeof(str), "%s at %04X", m_StopReason.c_str(), pc);
	return std::string(str) + where + label;
}

int VT_IdeDebug::StackPointer(void) const
{
	return SP;
}

std::string VT_IdeDebug::RegisterText(void) const
{
	char	str[256];
	int		flags = cpu[0];

	snprintf(str, sizeof(str),
		"A=%02X  BC=%04X  DE=%04X  HL=%04X  SP=%04X  PC=%04X  "
		"Flags=%02X [%s %s %s %s %s]  (HL)=%02X",
		cpu[1], BC, DE, HL, SP, PC, flags,
		flags & 0x80 ? "S" : "-", flags & 0x40 ? "Z" : "-", flags & 0x10 ? "AC" : "-",
		flags & 0x04 ? "P" : "-", flags & 0x01 ? "CY" : "-",
		get_memory8((unsigned short) HL));
	return std::string(str);
}

/*
============================================================================
Watch expressions:

	NAME[+n|-n][,fmt]

NAME is a label or equate, a register (A B C D E H L BC DE HL SP PC), or
an address such as 0E000H, $E000, 0xE000 or 57344.  fmt is b (byte, the
default), w (16-bit word), s (string, up to a zero byte) or a number N
(N bytes in hex).
============================================================================
*/
int VT_IdeDebug::ParseAddress(const std::string& term, int& addr) const
{
	const char*	s = term.c_str();
	char*		end;
	size_t		len = term.size();

	if (len == 0)
		return 0;
	if (SymbolAddress(term, addr))
		return 1;
	if (s[0] == '$')
	{
		addr = (int) strtol(s + 1, &end, 16);
		return *end == '\0' && end != s + 1;
	}
	if (len > 2 && s[0] == '0' && (s[1] == 'x' || s[1] == 'X'))
	{
		addr = (int) strtol(s + 2, &end, 16);
		return *end == '\0';
	}
	if (len > 1 && (s[len - 1] == 'h' || s[len - 1] == 'H') && isdigit((unsigned char) s[0]))
	{
		std::string hex = term.substr(0, len - 1);
		addr = (int) strtol(hex.c_str(), &end, 16);
		return *end == '\0';
	}
	if (isdigit((unsigned char) s[0]))
	{
		addr = (int) strtol(s, &end, 10);
		return *end == '\0';
	}
	return 0;
}

std::string VT_IdeDebug::EvaluateWatch(const std::string& exprIn) const
{
	char		str[512];
	std::string	expr, fmt;
	int			addr, offset = 0;

	// Trim and split off the format
	size_t first = exprIn.find_first_not_of(" \t\r");
	if (first == std::string::npos)
		return "";
	expr = exprIn.substr(first);
	expr = expr.substr(0, expr.find_last_not_of(" \t\r") + 1);
	if (expr[0] == ';')
		return "";
	size_t comma = expr.find(',');
	if (comma != std::string::npos)
	{
		fmt = expr.substr(comma + 1);
		expr = expr.substr(0, comma);
		fmt.erase(0, fmt.find_first_not_of(" \t"));
		expr = expr.substr(0, expr.find_last_not_of(" \t") + 1);
	}

	// Registers
	std::string upper = expr;
	for (size_t i = 0; i < upper.size(); i++)
		upper[i] = toupper((unsigned char) upper[i]);
	int symAddr;
	if (!SymbolAddress(expr, symAddr))
	{
		static const char* regs8[] = { "A", "B", "C", "D", "E", "H", "L" };
		int vals8[] = { cpu[1], (BC >> 8) & 0xFF, BC & 0xFF, (DE >> 8) & 0xFF, DE & 0xFF,
						(HL >> 8) & 0xFF, HL & 0xFF };
		for (int r = 0; r < 7; r++)
		{
			if (upper == regs8[r])
			{
				snprintf(str, sizeof(str), "%02X  (%d)", vals8[r], vals8[r]);
				return str;
			}
		}
		static const char* regs16[] = { "BC", "DE", "HL", "SP", "PC" };
		int vals16[] = { BC, DE, HL, SP, PC };
		for (int r = 0; r < 5; r++)
		{
			if (upper == regs16[r])
			{
				snprintf(str, sizeof(str), "%04X  (%d)", vals16[r], vals16[r]);
				return str;
			}
		}
	}

	// NAME+n / NAME-n
	size_t op = expr.find_last_of("+-");
	if (op != std::string::npos && op > 0)
	{
		std::string base = expr.substr(0, op);
		std::string off = expr.substr(op + 1);
		base = base.substr(0, base.find_last_not_of(" \t") + 1);
		off.erase(0, off.find_first_not_of(" \t"));
		int offVal;
		if (ParseAddress(off, offVal) && ParseAddress(base, addr))
		{
			offset = expr[op] == '+' ? offVal : -offVal;
			expr = base;
		}
	}
	if (offset == 0 && !ParseAddress(expr, addr))
		return "?  (unknown name)";
	addr = (addr + offset) & 0xFFFF;

	std::string out;
	snprintf(str, sizeof(str), "[%04X]  ", addr);
	out = str;

	if (fmt.empty() || fmt == "b" || fmt == "B")
	{
		int v = get_memory8((unsigned short) addr);
		snprintf(str, sizeof(str), "%02X  (%d)", v, v);
		out += str;
	}
	else if (fmt == "w" || fmt == "W")
	{
		int v = get_memory16((unsigned short) addr);
		snprintf(str, sizeof(str), "%04X  (%d)", v, v);
		out += str;
	}
	else if (fmt == "s" || fmt == "S")
	{
		out += "\"";
		for (int i = 0; i < 64; i++)
		{
			int ch = get_memory8((unsigned short) (addr + i));
			if (ch == 0)
				break;
			if (ch >= 32 && ch < 127)
				out += (char) ch;
			else
			{
				snprintf(str, sizeof(str), "\\x%02X", ch);
				out += str;
			}
		}
		out += "\"";
	}
	else
	{
		int count = atoi(fmt.c_str());
		if (count <= 0)
			return "?  (format is b, w, s or a byte count)";
		if (count > 64)
			count = 64;
		for (int i = 0; i < count; i++)
		{
			snprintf(str, sizeof(str), "%02X ", get_memory8((unsigned short) (addr + i)));
			out += str;
		}
	}
	return out;
}
