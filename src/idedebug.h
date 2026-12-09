/* idedebug.h */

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

#ifndef IDEDEBUG_H
#define IDEDEBUG_H

#include <string>
#include <vector>
#include <map>
#include <set>

/*
The debugger reads the .dbg file the linker writes when "Generate Debug
Info" is on: the source file and line of every instruction and the address
of every label.  It watches the emulated CPU through the emulator's debug
monitor callback, which runs before each instruction while attached.
*/
class VT_IdeDebug
{
public:
	VT_IdeDebug();
	~VT_IdeDebug();

	enum { STEP_NONE, STEP_INTO, STEP_OVER, STEP_OUT };

	// Debug information
	int					Load(const char* dbgPath);
	void				Unload(void);
	int					Loaded(void) const { return m_Loaded; }
	int					LineForAddress(int addr, std::string& file, int& line) const;
	int					AddressForLine(const std::string& file, int line) const;
	int					NextCodeLine(const std::string& file, int line) const;
	int					SymbolAddress(const std::string& name, int& addr) const;
	std::string			SymbolAt(int addr) const;

	// Breakpoints, by normalized source path and line
	int					ToggleBreakpoint(const char* file, int line);
	void				AddBreakpoint(const char* file, int line);
	int					HasBreakpoint(const char* file, int line) const;
	void				ClearBreakpoints(void);
	int					BreakpointCount(void) const { return (int) m_Breakpoints.size(); }

	// Watch expressions, one per line
	std::string			m_Watch;
	std::string			EvaluateWatch(const std::string& expr) const;

	// Session file: breakpoints and watch expressions
	void				LoadSession(const char* path);
	void				SaveSession(const char* path) const;

	// Running and stepping
	int					Attached(void) const { return m_Attached; }
	int					Stopped(void) const;
	void				Continue(void);
	void				RunTo(int addr);
	void				Break(void);
	void				Step(int mode);
	void				Detach(void);
	int					IsCurrentLine(const char* file, int line) const;
	const std::string&	CurrentFile(void) const { return m_CurFile; }
	int					CurrentLine(void) const { return m_CurLine; }
	std::string			StatusText(void) const;
	std::string			RegisterText(void) const;
	int					StackPointer(void) const;

	// Called on the emulator's thread (the GUI thread) when the CPU stops
	void				(*m_pStopFunc)(void* pOpaque);
	void*				m_pStopOpaque;

	void				Monitor(int reason);
	static std::string	Normalize(const char* path);

private:
	void				Attach(void);
	void				ResolveBreakpoints(void);
	void				Resume(int mode);
	int					ParseAddress(const std::string& term, int& addr) const;

	int					m_Loaded;
	std::vector<std::string>			m_Files;		// normalized source paths
	std::vector<int>					m_AddrFile;		// file index of each address, -1 if none
	std::vector<int>					m_AddrLine;		// line of each address
	std::vector<char>					m_LineStart;	// address is the first byte of a line
	std::map<std::pair<int,int>,int>	m_LineAddr;		// (file, line) -> lowest address
	std::map<std::string,int>			m_Symbols;		// label -> address
	std::map<int,std::string>			m_AddrSymbols;	// address -> label

	std::set<std::pair<std::string,int> >	m_Breakpoints;
	std::vector<char>					m_BpAddr;		// breakpoint at each address

	int					m_Attached;		// monitor callback installed
	int					m_Mode;			// STEP_xxx while running
	int					m_StartSP;		// SP when the step began
	int					m_TempAddr;		// run to cursor address, -1 if none
	long				m_Steps;		// instructions since resuming
	int					m_StopReported;
	int					m_ReportedPC;
	int					m_StopByUs;		// we set gStopped
	std::string			m_StopReason;
	std::string			m_CurFile;
	int					m_CurLine;
};

#endif
