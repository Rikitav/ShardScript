#pragma once
#include <ShardScript.hpp>

namespace shard
{
	class InteractiveConsole
	{
		SyntaxTree& m_tree;
		SemanticModel& m_model;
		PragmaticModel& m_pragmatic;
		DiagnosticsContext& m_diagnostics;
		SourceParser m_parser;

		gmt::vector<SyntaxToken> m_namespaceName;
		gmt::vector<SyntaxToken> m_entryModifiers;
		gmt::vector<UsingDirectiveSyntax*> m_usings;
		gmt::vector<MemberDeclarationSyntax*> m_unitMembers;
		gmt::vector<MemberDeclarationSyntax*> m_classMembers;
		gmt::vector<StatementSyntax*> m_statements;

		TranslationUnitSyntax* m_unit = nullptr;
		StructDeclarationSyntax* m_class = nullptr;
		FunctionDeclarationSyntax* m_entryDeclaration = nullptr;
		StatementsBlockSyntax* m_entryBody = nullptr;
		StructSymbol* m_classSymbol = nullptr;
		MethodSymbol* m_entryPoint = nullptr;

		VirtualProgramImage* m_program = nullptr;
		VirtualMachine* m_runtimer = nullptr;

		void sync_usings();
		void sync_unit_members();
		void sync_class_members();
		void sync_statements();

		bool analyze();
		void report_diagnostics();

		void evaluate_using(LexicalBuffer& buffer);
		MemberDeclarationSyntax* read_member(LexicalBuffer& buffer, SyntaxNode* parent);
		StatementSyntax* read_statement(LexicalBuffer& buffer);

		bool emit_member(MemberDeclarationSyntax* member);
		bool emit_statement(StatementSyntax* statement, std::size_t& offset);
		void remove_declared_member(MemberDeclarationSyntax* member);

		void run_line(const gmt::wstring& line);
		void print_result(ObjectInstance value);

	public:
		explicit InteractiveConsole(CompilationContext& context);

		void Run(ApplicationDomain& domain);
	};
}