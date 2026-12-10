#pragma once
#include <shard/Definitions.hpp>

#include <shard/parsing/TextLocation.hpp>
#include <shard/parsing/SyntaxToken.hpp>

#include <gmt/Containers.hpp>

#include <vector>
#include <string>
#include <span>
#include <fstream>
#include <unordered_map>

namespace shard
{
	// whole-file line cache: reading up to a diagnostic's line from the stream
	// made printing N diagnostics on an L-line file cost O(N * L)
	using SourceFileCache = gmt::unordered_map<std::wstring_view, gmt::vector<gmt::wstring>>;

	enum class DiagnosticSeverity
	{
		Info,
		Warning,
		Error
	};

	struct SHARD_API Diagnostic
	{
	private:
		DiagnosticSeverity m_severity;
		gmt::wstring m_description;
		SyntaxToken m_blameToken;
		TextLocation m_location;

	public:
		Diagnostic(const SyntaxToken& token, DiagnosticSeverity severity, const gmt::wstring& description);
		Diagnostic(TextLocation location, DiagnosticSeverity severity, const gmt::wstring& description);
		Diagnostic(TextLocation location, const SyntaxToken& token, DiagnosticSeverity severity, const gmt::wstring& description);

		inline DiagnosticSeverity get_severity() const	{ return m_severity; }
		inline const wchar_t* get_description() const			{ return m_description.c_str(); }
		inline SyntaxToken get_blame_token() const		{ return m_blameToken; }
		inline TextLocation get_location() const		{ return m_location; }
	};

	class SHARD_API DiagnosticsContext
	{
		gmt::vector<Diagnostic> m_diagnostics;
		bool m_anyError = false;
		bool m_anyWarns = false;

		void write_diagnostic_pretty(std::wostream& out, const Diagnostic& diagnostic, SourceFileCache& sourceFiles) const;

	public:
		DiagnosticsContext() = default;

		void report_error(const SyntaxToken& token, const gmt::wstring& description);
		void report_error(const SyntaxToken& token, const wchar_t* description);
		void report_error(const TextLocation& location, const gmt::wstring& description);
		void report_error(const TextLocation& location, const wchar_t* description);

		void report_warning(const SyntaxToken& token, const gmt::wstring& description);
		void report_warning(const SyntaxToken& token, const wchar_t* description);
		void report_warning(const TextLocation& location, const gmt::wstring& description);
		void report_warning(const TextLocation& location, const wchar_t* description);
		
		void report_info(const SyntaxToken& token, const gmt::wstring& description);
		void report_info(const SyntaxToken& token, const wchar_t* description);
		void report_info(const TextLocation& location, const gmt::wstring& description);
		void report_info(const TextLocation& location, const wchar_t* description);
		
		std::span<const Diagnostic> get_diagnostics() const;

		bool has_errors() const;
		bool has_warns() const;

		void write_diagnostics(std::wostream& out) const;
		void write_diagnostics_pretty(std::wostream& out) const;
		void write_diagnostic_pretty(std::wostream& out, const Diagnostic& diagnostic) const;
		void reset();
	};

	SHARD_API const wchar_t* severity_to_wstring(const DiagnosticSeverity severity);
}
