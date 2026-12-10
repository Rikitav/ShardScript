#include <shard/lexical/SyntaxFacts.hpp>
#include <shard/parsing/SourceParser.hpp>

#include <gmt/InlineVector.hpp>

#include <iterator>
#include <unordered_set>

using namespace shard;

namespace detail
{
	template<typename T>
	std::span<T> commit_array(gmt::Arena& arena, const std::pmr::vector<T>& list)
	{
		std::span<T> span = arena.emplace_array<T>(list.size());
		std::copy(list.begin(), list.end(), span.data());
		return span;
	}

	static bool try_consume_generic_closer(SourceProvider& reader, SyntaxToken& closerToken)
	{
		if (!reader.can_consume())
			return false;

		TokenType type = reader.current().get_type();
		if (type == TokenType::GreaterOperator)
		{
			closerToken = reader.current();
			reader.consume();
			return true;
		}

		if (type == TokenType::RightShiftOperator)
		{
			// '>>' closes two levels at once
			SyntaxToken shiftToken = reader.current();
			reader.consume();

			SyntaxToken syntheticGreater(TokenType::GreaterOperator, L">", shiftToken.get_location(), shiftToken.is_missing());
			closerToken = syntheticGreater;
			reader.put_back(syntheticGreater);
			return true;
		}

		return false;
	}

	static bool can_follow_type(TokenType type) noexcept
	{
		switch (type)
		{
			case TokenType::Delimeter:			// member access
			case TokenType::OpenCurl:			// invocation
			case TokenType::NamespaceQualifier:	// error recovery for 'Foo<T>::member'
			case TokenType::CloseCurl:
			case TokenType::CloseSquare:
			case TokenType::CloseBrace:
			case TokenType::Colon:
			case TokenType::Semicolon:
			case TokenType::Comma:
			case TokenType::Question:
			case TokenType::EqualsOperator:
			case TokenType::NotEqualsOperator:
			case TokenType::OrOperator:
			case TokenType::AndOperator:
			case TokenType::PipeOperator:
			case TokenType::AmpersandOperator:
			case TokenType::IsOperator:
			case TokenType::AsOperator:
				return true;

			default:
				return false;
		}
	}
}

SourceParser::RecoveryContext::Guard::Guard(
	SourceParser& parser,
	SyntaxKind kind
) :
	m_parser(parser)
{
	m_parser.m_recovery.parseStack.push_back(kind);
}

SourceParser::RecoveryContext::Guard::~Guard()
{
	m_parser.m_recovery.parseStack.pop_back();
}

void SourceParser::RecoveryContext::Guard::set_state(SyntaxKind state)
{
	m_parser.m_recovery.parseStack.back() = state;
}

SourceParser::DepthGuard::DepthGuard(int& depth)
	: m_depth(depth)
{
	++m_depth;
}

SourceParser::DepthGuard::~DepthGuard()
{
	--m_depth;
}

SourceParser::ProgressGuard::ProgressGuard(SourceProvider& reader)
	: m_reader(reader)
{ }

bool SourceParser::ProgressGuard::progressed()
{
	if (!m_reader.can_consume())
		return true;

	const TextLocation location = m_reader.current().get_location();
	if (location.get_line() == m_line && location.get_offset() == m_offset)
		return ++m_stalled < max_stalled_iterations;

	m_line = location.get_line();
	m_offset = location.get_offset();
	m_stalled = 0;
	return true;
}

SourceParser::AnchorClass SourceParser::anchor_class_of(SyntaxKind kind) noexcept
{
	switch (kind)
	{
		case SyntaxKind::CompilationUnit:
			return AnchorCompilationUnit;

		case SyntaxKind::StructDeclaration:
		case SyntaxKind::InterfaceDeclaration:
			return AnchorMemberList;

		case SyntaxKind::StatementsBlock:
			return AnchorStatementList;

		case SyntaxKind::EnumDeclaration:
		case SyntaxKind::EnumFieldDeclaration:
			return AnchorEnumBody;

		// every list-shaped construct resumes at its own separators
		default:
			return AnchorDelimitedList;
	}
}

bool SourceParser::is_resume_anchor(std::uint32_t anchors, TokenType type) noexcept
{
	// '}' ends whatever construct is being recovered, so every frame stops there
	if (type == TokenType::CloseBrace)
		return true;

	if ((anchors & AnchorCompilationUnit) != 0 && can_start_compilation_unit(type))
		return true;

	if ((anchors & AnchorMemberList) != 0 && can_start_member_declaration(type))
		return true;

	if ((anchors & AnchorStatementList) != 0 && can_start_statement(type))
		return true;

	if ((anchors & AnchorEnumBody) != 0 && (type == TokenType::Comma || type == TokenType::Identifier))
		return true;

	if ((anchors & AnchorDelimitedList) != 0)
	{
		switch (type)
		{
			case TokenType::CloseCurl:
			case TokenType::CloseSquare:
			case TokenType::CloseBrace:
			case TokenType::Comma:
			case TokenType::Semicolon:
			case TokenType::GreaterOperator:
			case TokenType::RightShiftOperator:
			case TokenType::ArrowOperator:
			case TokenType::LambdaOperator:
			case TokenType::PipeOperator:
				return true;

			default:
				break;
		}
	}

	return false;
}

std::uint32_t SourceParser::active_anchor_mask() const
{
	// a frame only widens the resume set of the frames around it, so duplicate
	// classes collapse into one bit
	std::uint32_t mask = 0;
	for (const SyntaxKind& kind : m_recovery.parseStack)
		mask |= static_cast<std::uint32_t>(anchor_class_of(kind));

	if (mask == 0)
		mask = static_cast<std::uint32_t>(AnchorDelimitedList);

	return mask;
}

SourceParser::SourceParser(SyntaxTree& syntaxTree, DiagnosticsContext& diagnostics) :
	m_syntaxTree(syntaxTree),
	m_diagnostics(diagnostics),
	m_recovery()
{ }

SourceParser::~SourceParser() = default;

SyntaxToken SourceParser::expect(SourceProvider& reader, TokenType type, const wchar_t* message)
{
	if (!reader.can_consume())
	{
		if (message != nullptr)
		{
			SyntaxToken eofToken(TokenType::EndOfFile, L"", TextLocation());
			m_diagnostics.report_error(eofToken, message);
		}

		return SyntaxToken(type, L"", TextLocation(), true);
	}

	SyntaxToken current = reader.current();
	if (current.get_type() == type)
	{
		reader.consume();
		return current;
	}

	if (message != nullptr)
		m_diagnostics.report_error(current, message);

	// try to synchronize - skip until we find the expected token or a sync point
	if (skip_towards(reader, { type }, 5))
	{
		current = reader.current();
		reader.consume();
		return current;
	}

	// return missing token
	return SyntaxToken(type, L"", current.get_location(), true);
}

bool SourceParser::matches(SourceProvider& reader, std::initializer_list<TokenType> types)
{
	if (!reader.can_consume())
		return false;

	SyntaxToken current = reader.current();
	for (const TokenType& type : types)
	{
		if (current.get_type() == type)
			return true;
	}

	return false;
}

bool SourceParser::try_match(SourceProvider& reader, std::initializer_list<TokenType> types, const wchar_t* errorMessage, int maxSkips)
{
	if (!reader.can_consume())
		return false;

	if (matches(reader, types))
		return true;

	if (errorMessage != nullptr)
		m_diagnostics.report_error(reader.current(), errorMessage);

	// try to synchronize to one of expected tokens
	return skip_towards(reader, types, maxSkips);
}

bool SourceParser::skip_towards(SourceProvider& reader, std::initializer_list<TokenType> expectedTokens, int maxSkips)
{
	// local recovery tier: skip a bounded run of foreign tokens looking for an
	// expected one; structural recovery is try_synchronize's job
	int skipped = 0;
	while (reader.can_consume() && skipped < maxSkips)
	{
		SyntaxToken current = reader.current();

		for (TokenType expected : expectedTokens)
		{
			if (current.get_type() == expected)
				return true;
		}

		if (is_synchronization_token(current.get_type()))
			return false;

		reader.consume();
		++skipped;
	}

	return false;
}

bool SourceParser::try_match_identifier(SourceProvider& reader, int maxSkips)
{
	if (!reader.can_consume())
		return false;

	SyntaxToken current = reader.current();
	if (is_identifier_like(current.get_type()))
		return true;

	if (is_reserved_identifier(current.get_type()))
	{
		m_diagnostics.report_error(current, L"Identifier cannot be a reserved keyword.");
		return false;
	}

	// skip a bounded run of foreign tokens looking for an identifier
	return skip_towards(reader, { TokenType::Identifier }, maxSkips);
}

void SourceParser::FromSourceProvider(SourceProvider& reader)
{
	auto unit = read_compilation_unit(reader);
	m_syntaxTree.add_unit(unit);
}

StatementSyntax* SourceParser::parse_statement(SourceProvider& reader, SyntaxNode* parent)
{
	return read_statement(reader, parent);
}

MemberDeclarationSyntax* SourceParser::parse_member(SourceProvider& reader, SyntaxNode* parent)
{
	return read_member_declaration(reader, parent);
}

UsingDirectiveSyntax* SourceParser::parse_using(SourceProvider& reader, SyntaxNode* parent)
{
	return read_using_directive(reader, parent);
}

TranslationUnitSyntax* SourceParser::read_compilation_unit(SourceProvider& reader)
{
	gmt::Arena& arena = m_syntaxTree.get_arena();
	auto unit = arena.emplace_obj<TranslationUnitSyntax>();

	gmt::inline_ref_vector<UsingDirectiveSyntax, 10> usings{};
	gmt::inline_ref_vector<MemberDeclarationSyntax, 10> members{};

	RecoveryContext::Guard parseContext(*this, SyntaxKind::CompilationUnit);

	ProgressGuard progress(reader);
	while (reader.can_consume())
	{
		if (!progress.progressed())
		{
			m_diagnostics.report_error(reader.current(), L"Parser made no progress - aborting compilation unit");
			break;
		}

		SyntaxToken token = reader.current();
		switch (token.get_type())
		{
			case TokenType::UsingKeyword:
			{
				if (unit->has_namespace() || unit->get_members().size() != 0)
					m_diagnostics.report_error(token, L"Using directive must be declared at the top of the compilation unit");

				usings.push_back(read_using_directive(reader, unit));
				break;
			}

			case TokenType::NamespaceKeyword:
			{
				if (unit->get_members().size() != 0)
					m_diagnostics.report_error(token, L"Namespace directive must be declared before any member declarations");

				if (unit->has_namespace())
				{
					m_diagnostics.report_error(token, L"Only one namespace declaration is allowed per compilation unit");
					reader.consume();

					while (reader.can_consume() && reader.current().get_type() != TokenType::Semicolon)
						reader.consume();

					if (reader.can_consume())
						reader.consume();

					break;
				}

				auto directive = read_namespace_directive(reader, unit);
				unit->set_namespace(directive);
				break;
			}

			default:
			{
				if (can_start_member_declaration(token.get_type()))
				{
					MemberDeclarationSyntax* member = read_member_declaration(reader, unit);
					if (member != nullptr)
						members.push_back(member);

					break;
				}

				m_diagnostics.report_error(token, L"Unknown token in compilation unit declaration");
				reader.consume();
				try_synchronize(reader);
				break;
			}
		}
	}

	unit->set_usings(usings.commit_array(arena));
	unit->set_members(members.commit_array(arena));
	return unit;
}

UsingDirectiveSyntax* SourceParser::read_using_directive(SourceProvider& reader, SyntaxNode* parent)
{
	gmt::Arena& arena = m_syntaxTree.get_arena();
	auto syntax = arena.emplace_obj<UsingDirectiveSyntax>(parent);
	syntax->set_using_keyword(expect(reader, TokenType::UsingKeyword, L"Expected 'using' keyword"));

	gmt::inline_vector<SyntaxToken, 10> qualifier{};
	while (reader.can_consume())
	{
		if (!try_match_identifier(reader, 3))
		{
			if (try_match(reader, { TokenType::Semicolon }, nullptr, 10))
			{
				syntax->set_semicolon(reader.current());
				reader.consume();
			}

			break;
		}

		qualifier.push_back(reader.current());
		reader.consume();

		if (!try_match(reader, { TokenType::Delimeter, TokenType::Semicolon }, L"Expected separator token '.' or closing token ';'", 3))
			break;

		SyntaxToken separatorToken = reader.current();
		reader.consume();

		if (separatorToken.get_type() == TokenType::Semicolon)
		{
			syntax->set_semicolon(separatorToken);
			break;
		}
	}

	syntax->set_qualifier(qualifier.commit_array(arena));
	return syntax;
}

NamespaceDirectiveSyntax* SourceParser::read_namespace_directive(SourceProvider& reader, SyntaxNode* parent)
{
	gmt::Arena& arena = m_syntaxTree.get_arena();
	auto syntax = arena.emplace_obj<NamespaceDirectiveSyntax>(parent);
	syntax->set_namespace_keyword(expect(reader, TokenType::NamespaceKeyword, L"Expected 'namespace' keyword"));

	gmt::inline_vector<SyntaxToken, 10> qualifier{};

	if (!try_match_identifier(reader, 5))
	{
		// create missing identifier if we couldn't recover
		qualifier.push_back(SyntaxToken(TokenType::Identifier, L"", TextLocation(), true));
	}
	else
	{
		qualifier.push_back(reader.current());
		reader.consume();
	}

	while (reader.can_consume() && reader.current().get_type() == TokenType::Delimeter)
	{
		reader.consume(); // consume '.'
		if (!try_match_identifier(reader, 5))
			break; // error recovery: expected identifier after '.'

		qualifier.push_back(reader.current());
		reader.consume();
	}

	syntax->set_semicolon(expect(reader, TokenType::Semicolon, L"Expected ';' after namespace declaration"));
	syntax->set_qualifier(qualifier.commit_array(arena));
	return syntax;
}

MemberDeclarationSyntax* SourceParser::read_member_declaration(SourceProvider& reader, SyntaxNode* parent)
{
	DepthGuard depthGuard(m_expressionDepth);
	if (m_expressionDepth > max_expression_depth)
	{
		m_diagnostics.report_error(reader.current(), L"Declaration is too deeply nested");

		// skip only to the next boundary of the enclosing construct; consuming the
		// rest of the file here threw away every declaration that followed
		try_synchronize(reader);
		return nullptr;
	}

	gmt::Arena& arena = m_syntaxTree.get_arena();

	AttributesListSyntax* attributes = read_attributes_list(reader, parent);

	gmt::inline_vector<SyntaxToken, 10> modifiers{};
	read_member_modifiers(reader, modifiers.get_vector());

	if (!reader.can_consume())
	{
		SyntaxToken eofToken(TokenType::EndOfFile, L"", TextLocation());
		m_diagnostics.report_error(eofToken, L"Expected member declaration");
		return nullptr;
	}

	SyntaxToken current = reader.current();
	MemberDeclarationSyntax* member = nullptr;

	switch (current.get_type())
	{
		case TokenType::StructKeyword:
		{
			member = read_struct_declaration(reader, parent);
			break;
		}

		case TokenType::InterfaceKeyword:
		{
			member = read_interface_declaration(reader, parent);
			break;
		}

		case TokenType::EnumKeyword:
		{
			member = read_enum_declaration(reader, parent);
			break;
		}

		case TokenType::FunctionKeyword:
		{
			member = read_function_declaration(reader, parent);
			break;
		}

		case TokenType::NewKeyword:
		{
			member = read_constructor_declaration(reader, parent);
			break;
		}

		case TokenType::DropKeyword:
		{
			member = read_drop_declaration(reader, parent);
			break;
		}

		case TokenType::OperatorKeyword:
		{
			member = read_operator_declaration(reader, parent);
			break;
		}

		case TokenType::DelegateKeyword:
		{
			member = read_delegate_declaration(reader, parent);
			break;
		}

		case TokenType::Identifier:
		{
			TokenType nextType = reader.peek(0).get_type();
			if (nextType == TokenType::LessOperator)
			{
				int offset = 0;
				int depth = 0;

				while (offset < max_scan_distance)
				{
					TokenType scanType = reader.peek(offset).get_type();
					switch (scanType)
					{
						case TokenType::LessOperator:
						case TokenType::LeftShiftOperator:
						{
							depth += (scanType == TokenType::LeftShiftOperator) ? 2 : 1;
							break;
						}

						case TokenType::GreaterOperator:
						case TokenType::RightShiftOperator:
						{
							depth -= (scanType == TokenType::RightShiftOperator) ? 2 : 1;
							break;
						}

						default:
							break;
					}

					if (scanType != TokenType::Identifier &&
						scanType != TokenType::Comma &&
						!is_predefined_type(scanType))
					{
						break;
					}

					++offset;
					if (depth <= 0)
						break;
				}

				nextType = reader.peek(offset).get_type();
			}

			if (nextType == TokenType::Colon)
			{
				member = read_field_declaration(reader, parent);
				break;
			}

			if (nextType == TokenType::ArrowOperator)
			{
				member = read_property_declaration(reader, parent);
				break;
			}

			if (nextType == TokenType::OpenSquare)
			{
				member = read_indexator_declaration(reader, parent);
				break;
			}

			m_diagnostics.report_error(current, L"Expected member declaration");

			if (reader.can_consume())
				reader.consume();

			try_synchronize(reader);
			return nullptr;
		}

		default:
		{
			m_diagnostics.report_error(current, L"Expected member declaration");

			if (reader.can_consume())
				reader.consume();

			try_synchronize(reader);
			return nullptr;
		}
	}

	member->set_attributes(attributes);
	member->set_modifiers(modifiers.commit_array(arena));
	return member;
}

StructDeclarationSyntax* SourceParser::read_struct_declaration(SourceProvider& reader, SyntaxNode* parent)
{
	gmt::Arena& arena = m_syntaxTree.get_arena();
	auto syntax = arena.emplace_obj<StructDeclarationSyntax>(parent);
	RecoveryContext::Guard parseContext(*this, SyntaxKind::StructDeclaration);
	syntax->set_declare_token(expect(reader, TokenType::StructKeyword, L"Expected 'struct' keyword"));

	if (try_match_identifier(reader, 5))
	{
		syntax->set_identifier(reader.current());
		reader.consume();
	}
	else
	{
		syntax->set_identifier(SyntaxToken(TokenType::Identifier, L"", TextLocation(), true));
	}

	if (reader.can_consume() && reader.current().get_type() == TokenType::LessOperator)
		syntax->set_type_parameters(read_generic_type_parameters(reader, syntax));

	if (reader.can_consume() && reader.current().get_type() == TokenType::WhereKeyword)
		syntax->set_where_clauses(read_where_clauses(reader, syntax));

	if (reader.can_consume() && reader.current().get_type() == TokenType::Colon)
	{
		syntax->set_base_type_colon(reader.current());
		reader.consume();
		syntax->set_base_types(read_base_types(reader, syntax));
	}

	if (try_match(reader, { TokenType::OpenBrace, TokenType::Semicolon }, L"Expected struct body '{' or semicolon ';'", 5))
	{
		if (reader.current().get_type() == TokenType::OpenBrace)
		{
			syntax->set_open_bracket(reader.current());
			reader.consume();

			gmt::inline_ref_vector<MemberDeclarationSyntax, 10> members{};

			ProgressGuard progress(reader);
			while (reader.can_consume())
			{
				if (!progress.progressed())
				{
					m_diagnostics.report_error(reader.current(), L"Parser made no progress - aborting struct body");
					break;
				}

				if (reader.current().get_type() == TokenType::CloseBrace)
					break;

				if (!can_start_member_declaration(reader.current().get_type()))
				{
					m_diagnostics.report_error(reader.current(), L"Unexpected token in struct body");
					reader.consume();
					try_synchronize(reader);
					continue;
				}

				MemberDeclarationSyntax* member = read_member_declaration(reader, syntax);
				if (member != nullptr)
					members.push_back(member);
			}

			syntax->set_close_bracket(expect(reader, TokenType::CloseBrace, L"Expected '}'"));
			syntax->set_members(members.commit_array(arena));
		}
		else
		{
			syntax->set_semicolon(reader.current());
			reader.consume();
		}
	}

	return syntax;
}

InterfaceDeclarationSyntax* SourceParser::read_interface_declaration(SourceProvider& reader, SyntaxNode* parent)
{
	gmt::Arena& arena = m_syntaxTree.get_arena();
	auto syntax = arena.emplace_obj<InterfaceDeclarationSyntax>(parent);
	RecoveryContext::Guard parseContext(*this, SyntaxKind::InterfaceDeclaration);
	syntax->set_declare_token(expect(reader, TokenType::InterfaceKeyword, L"Expected 'interface' keyword"));

	if (try_match_identifier(reader, 5))
	{
		syntax->set_identifier(reader.current());
		reader.consume();
	}
	else
	{
		syntax->set_identifier(SyntaxToken(TokenType::Identifier, L"", TextLocation(), true));
	}

	if (reader.can_consume() && reader.current().get_type() == TokenType::LessOperator)
		syntax->set_type_parameters(read_generic_type_parameters(reader, syntax));

	if (reader.can_consume() && reader.current().get_type() == TokenType::WhereKeyword)
		syntax->set_where_clauses(read_where_clauses(reader, syntax));

	if (try_match(reader, { TokenType::OpenBrace, TokenType::Semicolon }, L"Expected interface body '{' or semicolon ';'", 5))
	{
		if (reader.current().get_type() == TokenType::OpenBrace)
		{
			syntax->set_open_bracket(reader.current());
			reader.consume();

			gmt::inline_ref_vector<MemberDeclarationSyntax, 10> members{};

			ProgressGuard progress(reader);
			while (reader.can_consume())
			{
				if (!progress.progressed())
				{
					m_diagnostics.report_error(reader.current(), L"Parser made no progress - aborting interface body");
					break;
				}

				if (reader.current().get_type() == TokenType::CloseBrace)
					break;

				if (!can_start_member_declaration(reader.current().get_type()))
				{
					m_diagnostics.report_error(reader.current(), L"Unexpected token in interface body");
					reader.consume();
					try_synchronize(reader);
					continue;
				}

				MemberDeclarationSyntax* member = read_member_declaration(reader, syntax);
				if (member != nullptr)
					members.push_back(member);
			}

			syntax->set_close_bracket(expect(reader, TokenType::CloseBrace, L"Expected '}'"));
			syntax->set_members(members.commit_array(arena));
		}
		else
		{
			syntax->set_semicolon(reader.current());
			reader.consume();
		}
	}

	return syntax;
}

EnumDeclarationSyntax* SourceParser::read_enum_declaration(SourceProvider& reader, SyntaxNode* parent)
{
	gmt::Arena& arena = m_syntaxTree.get_arena();
	auto syntax = arena.emplace_obj<EnumDeclarationSyntax>(parent);
	RecoveryContext::Guard parseContext(*this, SyntaxKind::EnumDeclaration);
	syntax->set_declare_token(expect(reader, TokenType::EnumKeyword, L"Expected 'enum' keyword"));

	if (try_match_identifier(reader, 5))
	{
		syntax->set_identifier(reader.current());
		reader.consume();
	}
	else
	{
		syntax->set_identifier(SyntaxToken(TokenType::Identifier, L"", TextLocation(), true));
	}

	reject_generic_type_parameters(reader, L"Enums cannot declare generic type parameters");

	if (reader.can_consume() && reader.current().get_type() == TokenType::Colon)
	{
		syntax->set_colon(reader.current());
		reader.consume();

		SyntaxToken next = reader.current();
		if (next.get_type() == TokenType::FlagsKeyword)
		{
			syntax->set_is_flags(true);
			syntax->set_underlying_type(next);
			reader.consume();
		}
		else if (next.get_type() == TokenType::IntegerKeyword)
		{
			syntax->set_underlying_type(next);
			reader.consume();
		}
		else
		{
			m_diagnostics.report_error(next, L"Expected 'flags' or 'int' after ':' in enum declaration");
		}
	}

	if (try_match(reader, { TokenType::OpenBrace, TokenType::Semicolon }, L"Expected enum body '{' or semicolon ';'", 5))
	{
		if (reader.current().get_type() == TokenType::OpenBrace)
		{
			syntax->set_open_bracket(reader.current());
			reader.consume();

			gmt::inline_ref_vector<EnumFieldDeclarationSyntax, 10> fields{};

			ProgressGuard progress(reader);
			while (reader.can_consume())
			{
				if (!progress.progressed())
				{
					m_diagnostics.report_error(reader.current(), L"Parser made no progress - aborting enum body");
					break;
				}

				SyntaxToken current = reader.current();
				if (current.get_type() == TokenType::CloseBrace)
					break;

				if (current.get_type() == TokenType::EndOfFile)
				{
					m_diagnostics.report_error(current, L"Unexpected end of file in enum body - expected '}'");
					break;
				}

				if (current.get_type() == TokenType::Identifier)
				{
					EnumFieldDeclarationSyntax* field = read_enum_field_declaration(reader, syntax);
					if (field != nullptr)
						fields.push_back(field);
				}
				else
				{
					m_diagnostics.report_error(current, L"Expected enum field identifier");
					reader.consume();
					try_synchronize(reader);
				}

				current = reader.current();
				if (current.get_type() == TokenType::Comma)
				{
					reader.consume();
					continue;
				}
				else if (current.get_type() == TokenType::CloseBrace)
				{
					break;
				}
				else if (current.get_type() == TokenType::EndOfFile)
				{
					m_diagnostics.report_error(current, L"Unexpected end of file in enum body - expected '}'");
					break;
				}
				else
				{
					m_diagnostics.report_error(current, L"Expected ',' or '}' after enum field");
					break;
				}
			}

			syntax->set_close_bracket(expect(reader, TokenType::CloseBrace, L"Expected '}'"));
			syntax->set_fields(fields.commit_array(arena));
		}
		else
		{
			syntax->set_semicolon(reader.current());
			reader.consume();
		}
	}

	return syntax;
}

EnumFieldDeclarationSyntax* SourceParser::read_enum_field_declaration(SourceProvider& reader, SyntaxNode* parent)
{
	gmt::Arena& arena = m_syntaxTree.get_arena();
	auto syntax = arena.emplace_obj<EnumFieldDeclarationSyntax>(parent);
	RecoveryContext::Guard parseContext(*this, SyntaxKind::EnumFieldDeclaration);

	if (reader.can_consume() && reader.current().get_type() == TokenType::Identifier)
	{
		syntax->set_identifier(reader.current());
		reader.consume();
	}
	else
	{
		syntax->set_identifier(SyntaxToken(TokenType::Identifier, L"", TextLocation(), true));
	}

	if (reader.can_consume() && reader.current().get_type() == TokenType::AssignOperator)
	{
		syntax->set_assign_token(reader.current());
		reader.consume();
		syntax->set_expression(read_expression(reader, syntax, 0));
	}

	return syntax;
}

void SourceParser::reject_generic_type_parameters(SourceProvider& reader, const wchar_t* message)
{
	if (!reader.can_consume() || reader.current().get_type() != TokenType::LessOperator)
		return;

	m_diagnostics.report_error(reader.current(), message);
	reader.consume(); // consume '<'

	int depth = 1;
	int loopGuard = 0;
	while (reader.can_consume() && ++loopGuard <= max_scan_distance)
	{
		TokenType type = reader.current().get_type();

		if (type == TokenType::GreaterOperator || type == TokenType::RightShiftOperator)
		{
			// '>>' closes two levels at once
			depth -= (type == TokenType::RightShiftOperator) ? 2 : 1;
			reader.consume();

			if (depth <= 0)
				break;

			continue;
		}

		if (type == TokenType::LessOperator || type == TokenType::LeftShiftOperator)
		{
			depth += (type == TokenType::LeftShiftOperator) ? 2 : 1;
			reader.consume();
			continue;
		}

		if (type == TokenType::Identifier || type == TokenType::Comma || is_predefined_type(type))
		{
			reader.consume();
			continue;
		}

		break;
	}
}

bool SourceParser::try_synchronize(SourceProvider& reader)
{
	if (!reader.can_consume())
		return false;

	// one bounded forward pass over the token stream: the frames only decide which
	// token kinds count as a resume point, so a junk run costs a single scan
	const std::uint32_t anchors = active_anchor_mask();

	int offset = 0;
	while (offset < max_recovery_skip)
	{
		const TokenType type = offset == 0
			? reader.current().get_type()
			: reader.peek(offset - 1).get_type();

		if (type == TokenType::EndOfFile)
			break;

		if (is_resume_anchor(anchors, type))
		{
			for (int i = 0; i < offset; ++i)
				reader.consume();

			return true;
		}

		++offset;
	}

	// nothing to resume at: consume what was scanned so every recovery advances
	for (int i = 0; i < offset && reader.can_consume(); ++i)
		reader.consume();

	return false;
}

FieldDeclarationSyntax* SourceParser::read_field_declaration(SourceProvider& reader, SyntaxNode* parent)
{
	gmt::Arena& arena = m_syntaxTree.get_arena();
	auto syntax = arena.emplace_obj<FieldDeclarationSyntax>(parent);

	// name: Type; / name: Type = expression;
	syntax->set_identifier(reader.current());
	reader.consume();

	reject_generic_type_parameters(reader, L"Fields cannot declare generic type parameters");

	syntax->set_colon(expect(reader, TokenType::Colon, L"Expected ':'"));
	syntax->set_type(read_type(reader, syntax));

	if (reader.can_consume() && reader.current().get_type() == TokenType::AssignOperator)
	{
		syntax->set_assign_token(reader.current());
		reader.consume();
		syntax->set_expression(read_expression(reader, syntax, 0));
	}

	syntax->set_semicolon(expect(reader, TokenType::Semicolon, L"Expected ';'"));
	return syntax;
}

PropertyDeclarationSyntax* SourceParser::read_property_declaration(SourceProvider& reader, SyntaxNode* parent)
{
	gmt::Arena& arena = m_syntaxTree.get_arena();
	auto syntax = arena.emplace_obj<PropertyDeclarationSyntax>(parent);

	// name -> Type { get; set; } [= expression;]
	syntax->set_identifier(reader.current());
	reader.consume();

	reject_generic_type_parameters(reader, L"Properties cannot declare generic type parameters");

	syntax->set_arrow(expect(reader, TokenType::ArrowOperator, L"Expected '->'"));
	syntax->set_type(read_type(reader, syntax));

	syntax->set_open_bracket(expect(reader, TokenType::OpenBrace, L"Expected '{' for property accessors"));

	ProgressGuard progress(reader);
	while (reader.can_consume())
	{
		if (!progress.progressed())
		{
			m_diagnostics.report_error(reader.current(), L"Parser made no progress - aborting property accessors");
			break;
		}

		TokenType type = reader.current().get_type();
		if (type == TokenType::CloseBrace)
		{
			syntax->set_close_bracket(reader.current());
			reader.consume();
			break;
		}

		if (type == TokenType::GetKeyword || type == TokenType::SetKeyword)
		{
			AccessorDeclarationSyntax* accessor = read_accessor_declaration(reader, syntax);
			if (type == TokenType::GetKeyword)
			{
				if (!(syntax->get_getter() == nullptr))
				{
					m_diagnostics.report_error(reader.current(), L"Duplicate 'get' accessor");
					continue;
				}

				syntax->set_getter(accessor);
			}
			else
			{
				if (!(syntax->get_setter() == nullptr))
				{
					m_diagnostics.report_error(reader.current(), L"Duplicate 'set' accessor");
					continue;
				}

				syntax->set_setter(accessor);
			}

			continue;
		}

		m_diagnostics.report_error(reader.current(), L"Expected 'get', 'set' or '}' in property accessors");
		reader.consume(); // error recovery: guarantee progress
		try_synchronize(reader);
	}

	if ((syntax->get_getter() == nullptr) && (syntax->get_setter() == nullptr))
		m_diagnostics.report_error(syntax->get_identifier(), L"Property must have at least one accessor (get or set)");

	if (reader.can_consume() && reader.current().get_type() == TokenType::AssignOperator)
	{
		syntax->set_assign_token(reader.current());
		reader.consume();
		syntax->set_expression(read_expression(reader, syntax, 0));
		syntax->set_semicolon(expect(reader, TokenType::Semicolon, L"Expected ';'"));
	}

	return syntax;
}

IndexatorDeclarationSyntax* SourceParser::read_indexator_declaration(SourceProvider& reader, SyntaxNode* parent)
{
	gmt::Arena& arena = m_syntaxTree.get_arena();
	auto syntax = arena.emplace_obj<IndexatorDeclarationSyntax>(parent);

	// name[params] -> Type { get; set; }
	syntax->set_identifier(reader.current());
	reader.consume();

	reject_generic_type_parameters(reader, L"Indexers cannot declare generic type parameters");

	syntax->set_parameters_list(read_indexer_parameters(reader, syntax));

	syntax->set_arrow(expect(reader, TokenType::ArrowOperator, L"Expected '->'"));
	syntax->set_type(read_type(reader, syntax));

	syntax->set_open_bracket(expect(reader, TokenType::OpenBrace, L"Expected '{' for indexer accessors"));

	ProgressGuard progress(reader);
	while (reader.can_consume())
	{
		if (!progress.progressed())
		{
			m_diagnostics.report_error(reader.current(), L"Parser made no progress - aborting indexer accessors");
			break;
		}

		TokenType type = reader.current().get_type();
		if (type == TokenType::CloseBrace)
		{
			syntax->set_close_bracket(reader.current());
			reader.consume();
			break;
		}

		if (type == TokenType::GetKeyword || type == TokenType::SetKeyword)
		{
			AccessorDeclarationSyntax* accessor = read_accessor_declaration(reader, syntax);
			if (type == TokenType::GetKeyword)
			{
				if (!(syntax->get_getter() == nullptr))
				{
					m_diagnostics.report_error(reader.current(), L"Duplicate 'get' accessor");
					continue;
				}

				syntax->set_getter(accessor);
			}
			else
			{
				if (!(syntax->get_setter() == nullptr))
				{
					m_diagnostics.report_error(reader.current(), L"Duplicate 'set' accessor");
					continue;
				}

				syntax->set_setter(accessor);
			}

			continue;
		}

		m_diagnostics.report_error(reader.current(), L"Expected 'get', 'set' or '}' in indexer accessors");
		reader.consume(); // error recovery: guarantee progress
		try_synchronize(reader);
	}

	if ((syntax->get_getter() == nullptr) && (syntax->get_setter() == nullptr))
		m_diagnostics.report_error(syntax->get_identifier(), L"Indexer must have at least one accessor (get or set)");

	return syntax;
}

AccessorDeclarationSyntax* SourceParser::read_accessor_declaration(SourceProvider& reader, SyntaxNode* parent)
{
	gmt::Arena& arena = m_syntaxTree.get_arena();
	auto syntax = arena.emplace_obj<AccessorDeclarationSyntax>(parent);

	// get; | get { ... } | get => expression;
	TokenType type = reader.current().get_type();
	if (type != TokenType::GetKeyword && type != TokenType::SetKeyword)
	{
		m_diagnostics.report_error(reader.current(), L"Expected 'get' or 'set' accessor");
		return syntax;
	}

	syntax->set_keyword(reader.current());
	reader.consume();

	reject_generic_type_parameters(reader, L"Accessors cannot declare generic type parameters");

	if (!reader.can_consume())
	{
		m_diagnostics.report_error(syntax->get_keyword(), L"Expected ';', '{' or '=>' after accessor keyword");
		return syntax;
	}

	if (reader.current().get_type() == TokenType::Semicolon)
	{
		syntax->set_semicolon(reader.current());
		reader.consume();
		return syntax;
	}

	if (reader.current().get_type() != TokenType::OpenBrace && reader.current().get_type() != TokenType::LambdaOperator)
	{
		m_diagnostics.report_error(reader.current(), L"Expected ';', '{' or '=>' after accessor keyword");
		return syntax;
	}

	syntax->set_body(read_body(reader, syntax));

	// expression-bodied accessors require a trailing semicolon
	if (!(syntax->get_body() == nullptr) && syntax->get_body()->get_kind() == SyntaxKind::ArrowClause)
		syntax->set_semicolon(expect(reader, TokenType::Semicolon, L"Expected ';'"));

	return syntax;
}

FunctionDeclarationSyntax* SourceParser::read_drop_declaration(SourceProvider& reader, SyntaxNode* parent)
{
	gmt::Arena& arena = m_syntaxTree.get_arena();
	auto syntax = arena.emplace_obj<FunctionDeclarationSyntax>(parent);

	// drop { } / drop => expression;  -- no parameters and no return type
	syntax->set_declare_token(expect(reader, TokenType::DropKeyword, L"Expected 'drop' keyword"));
	syntax->set_identifier(syntax->get_declare_token());

	if (!reader.can_consume())
	{
		m_diagnostics.report_error(syntax->get_declare_token(), L"Expected drop body");
		return syntax;
	}

	if (reader.current().get_type() == TokenType::OpenCurl)
	{
		m_diagnostics.report_error(reader.current(), L"'drop' takes no parameters");
		syntax->set_parameters_list(read_method_parameters(reader, syntax));
	}

	if (reader.current().get_type() == TokenType::ArrowOperator)
	{
		m_diagnostics.report_error(reader.current(), L"'drop' declares no return type");
		reader.consume();

		if (reader.can_consume() && reader.current().get_type() != TokenType::OpenBrace && reader.current().get_type() != TokenType::Semicolon)
			read_type(reader, syntax);
	}

	if (reader.can_consume() && reader.current().get_type() == TokenType::Semicolon)
	{
		m_diagnostics.report_error(reader.current(), L"'drop' needs a body");
		syntax->set_semicolon(reader.current());
		reader.consume();
		return syntax;
	}

	syntax->set_body(read_body(reader, syntax));
	if (!(syntax->get_body() == nullptr) && syntax->get_body()->get_kind() == SyntaxKind::ArrowClause)
		syntax->set_semicolon(expect(reader, TokenType::Semicolon, L"Missing ';' token"));

	return syntax;
}

ConstructorDeclarationSyntax* SourceParser::read_constructor_declaration(SourceProvider& reader, SyntaxNode* parent)
{
	gmt::Arena& arena = m_syntaxTree.get_arena();
	auto syntax = arena.emplace_obj<ConstructorDeclarationSyntax>(parent);

	// new(params); / new(params) { } / new(params) => expression;
	syntax->set_declare_token(expect(reader, TokenType::NewKeyword, L"Expected 'new' keyword"));
	syntax->set_identifier(syntax->get_declare_token());

	reject_generic_type_parameters(reader, L"Constructors cannot declare generic type parameters");

	syntax->set_parameters_list(read_method_parameters(reader, syntax));

	if (reader.can_consume() && reader.current().get_type() == TokenType::ArrowOperator)
	{
		m_diagnostics.report_error(reader.current(), L"Constructors cannot declare a return type");
		reader.consume(); // consume '->'

		if (reader.can_consume() && reader.current().get_type() != TokenType::OpenBrace && reader.current().get_type() != TokenType::Semicolon)
			read_type(reader, syntax);
	}

	if (!reader.can_consume())
	{
		m_diagnostics.report_error(syntax->get_declare_token(), L"Expected constructor body or ';'");
		return syntax;
	}

	if (reader.current().get_type() == TokenType::Semicolon)
	{
		// no body
		syntax->set_semicolon(reader.current());
		reader.consume();
		return syntax;
	}

	syntax->set_body(read_body(reader, syntax));

	// expression-bodied constructors require a trailing semicolon
	if (!(syntax->get_body() == nullptr) && syntax->get_body()->get_kind() == SyntaxKind::ArrowClause)
		syntax->set_semicolon(expect(reader, TokenType::Semicolon, L"Expected ';'"));

	return syntax;
}

OperatorDeclarationSyntax* SourceParser::read_operator_declaration(SourceProvider& reader, SyntaxNode* parent)
{
	gmt::Arena& arena = m_syntaxTree.get_arena();
	auto syntax = arena.emplace_obj<OperatorDeclarationSyntax>(parent);

	// operator +(other: Vector) -> Vector [; | { } | => expression;]
	syntax->set_declare_token(expect(reader, TokenType::OperatorKeyword, L"Expected 'operator' keyword"));

	SyntaxToken operatorToken = reader.current();
	if (!is_overloadable_operator(operatorToken.get_type()))
	{
		m_diagnostics.report_error(operatorToken, L"Expected overloadable operator token");
		operatorToken = SyntaxToken(TokenType::Unknown, L"", TextLocation(), true);
	}
	else
	{
		reader.consume();
	}

	syntax->set_operator_token(operatorToken);
	syntax->set_identifier(operatorToken);

	reject_generic_type_parameters(reader, L"Operators cannot declare generic type parameters");

	syntax->set_parameters_list(read_method_parameters(reader, syntax));

	if (reader.can_consume() && reader.current().get_type() == TokenType::ArrowOperator)
	{
		reader.consume(); // consume '->'
		syntax->set_return_type(read_type(reader, syntax));
	}
	else
	{
		m_diagnostics.report_error(reader.current(), L"Operator must have a return type");
	}

	if (!reader.can_consume())
	{
		m_diagnostics.report_error(syntax->get_operator_token(), L"Expected operator body or ';'");
		return syntax;
	}

	if (reader.current().get_type() == TokenType::Semicolon)
	{
		// no body
		syntax->set_semicolon(reader.current());
		reader.consume();
		return syntax;
	}

	syntax->set_body(read_body(reader, syntax));

	// expression-bodied operators require a trailing semicolon
	if (!(syntax->get_body() == nullptr) && syntax->get_body()->get_kind() == SyntaxKind::ArrowClause)
		syntax->set_semicolon(expect(reader, TokenType::Semicolon, L"Expected ';'"));

	return syntax;
}

DelegateDeclarationSyntax* SourceParser::read_delegate_declaration(SourceProvider& reader, SyntaxNode* parent)
{
	gmt::Arena& arena = m_syntaxTree.get_arena();
	auto syntax = arena.emplace_obj<DelegateDeclarationSyntax>(parent);
	syntax->set_declare_token(expect(reader, TokenType::DelegateKeyword, L"Expected 'delegate' keyword"));

	if (try_match_identifier(reader, 5))
	{
		syntax->set_identifier(reader.current());
		reader.consume();
	}
	else
	{
		syntax->set_identifier(SyntaxToken(TokenType::Identifier, L"", TextLocation(), true));
	}

	if (reader.can_consume() && reader.current().get_type() == TokenType::LessOperator)
		syntax->set_type_parameters(read_generic_type_parameters(reader, syntax));

	syntax->set_parameters_list(read_method_parameters(reader, syntax));

	if (reader.can_consume() && reader.current().get_type() == TokenType::ArrowOperator)
	{
		reader.consume(); // consume '->'
		syntax->set_return_type(read_type(reader, syntax));
	}
	else
	{
		m_diagnostics.report_error(reader.current(), L"Delegate must have a return type");
	}

	if (reader.can_consume() && reader.current().get_type() == TokenType::WhereKeyword)
		syntax->set_where_clauses(read_where_clauses(reader, syntax));

	syntax->set_semicolon(expect(reader, TokenType::Semicolon, L"Expected ';'"));
	return syntax;
}

FunctionDeclarationSyntax* SourceParser::read_function_declaration(SourceProvider& reader, SyntaxNode* parent)
{
	gmt::Arena& arena = m_syntaxTree.get_arena();
	auto syntax = arena.emplace_obj<FunctionDeclarationSyntax>(parent);
	syntax->set_declare_token(expect(reader, TokenType::FunctionKeyword, L"Expected 'func' keyword"));

	if (try_match_identifier(reader, 5))
	{
		syntax->set_identifier(reader.current());
		reader.consume();
	}
	else
	{
		syntax->set_identifier(SyntaxToken(TokenType::Identifier, L"", TextLocation(), true));
	}

	if (reader.can_consume() && reader.current().get_type() == TokenType::LessOperator)
		syntax->set_type_parameters(read_generic_type_parameters(reader, syntax));

	syntax->set_parameters_list(read_method_parameters(reader, syntax));

	if (reader.can_consume() && reader.current().get_type() == TokenType::ArrowOperator)
	{
		reader.consume(); // consume '->'
		syntax->set_return_type(read_type(reader, syntax));

		if ((syntax->get_return_type() == nullptr))
			m_diagnostics.report_error(reader.current(), L"Expected type after '->'");
	}

	if (reader.can_consume() && reader.current().get_type() == TokenType::WhereKeyword)
		syntax->set_where_clauses(read_where_clauses(reader, syntax));

	if (reader.can_consume() && reader.current().get_type() == TokenType::Semicolon)
	{
		syntax->set_semicolon(reader.current());
		reader.consume();
		return syntax;
	}

	syntax->set_body(read_body(reader, syntax));
	if (!(syntax->get_body() == nullptr) && syntax->get_body()->get_kind() == SyntaxKind::ArrowClause)
		syntax->set_semicolon(expect(reader, TokenType::Semicolon, L"Missing ';' token"));

	return syntax;
}

TypeSyntax* SourceParser::read_type(SourceProvider& reader, SyntaxNode* parent)
{
	DepthGuard depthGuard(m_expressionDepth);
	if (m_expressionDepth > max_expression_depth)
	{
		m_diagnostics.report_error(reader.current(), L"Type is too deeply nested");
		return nullptr;
	}

	if (!reader.can_consume())
		return nullptr;

	TypeSyntax* base = nullptr;
	SyntaxToken current = reader.current();

	if (is_predefined_type(current.get_type()))
	{
		gmt::Arena& arena = m_syntaxTree.get_arena();
		auto predefined = arena.emplace_obj<PredefinedTypeSyntax>(parent);
		predefined->set_type_token(current);

		reader.consume();
		base = predefined;
	}
	else if (current.get_type() == TokenType::Identifier || current.get_type() == TokenType::SelfKeyword)
	{
		base = read_identifier_name_type(reader, parent);

		// type context: '<' after a name is always a generic argument list
		if (reader.can_consume() && reader.current().get_type() == TokenType::LessOperator)
			base = read_generic_type(reader, parent, base);
	}
	else
	{
		m_diagnostics.report_error(current, L"Unexpected token in type syntax");
		return nullptr;
	}

	// array and nullable suffixes
	int suffixCount = 0;
	while (reader.can_consume())
	{
		if (++suffixCount > max_expression_chain)
		{
			m_diagnostics.report_error(reader.current(), L"Type is too long");
			break;
		}

		gmt::Arena& arena = m_syntaxTree.get_arena();

		if (reader.current().get_type() == TokenType::OpenSquare && reader.peek().get_type() == TokenType::CloseSquare)
		{
			auto arrayType = arena.emplace_obj<ArrayTypeSyntax>(parent);
			arrayType->set_underlaying_type(base);
			arrayType->set_open_bracket(reader.current());

			reader.consume();
			arrayType->set_close_bracket(reader.current());

			reader.consume();
			base = arrayType;
		}
		else if (reader.current().get_type() == TokenType::Question)
		{
			auto nullableType = arena.emplace_obj<NullableTypeSyntax>(parent);
			nullableType->set_underlaying_type(base);
			nullableType->set_question_token(reader.current());

			reader.consume();
			base = nullableType;
		}
		else
		{
			break;
		}
	}

	return base;
}

TypeSyntax* SourceParser::read_identifier_name_type(SourceProvider& reader, SyntaxNode* parent)
{
	gmt::Arena& arena = m_syntaxTree.get_arena();

	// current is expected to be the identifier token
	auto name = arena.emplace_obj<IdentifierNameTypeSyntax>(parent);
	name->set_identifier(reader.current());
	reader.consume();

	TypeSyntax* identifier = name;

	// namespace-qualified name: Foo::Bar::Baz
	int qualifierCount = 0;
	while (reader.can_consume() && reader.current().get_type() == TokenType::NamespaceQualifier)
	{
		if (++qualifierCount > max_expression_chain)
		{
			m_diagnostics.report_error(reader.current(), L"Type is too long");
			break;
		}

		auto qualified = arena.emplace_obj<QualifiedNameTypeSyntax>(parent);
		qualified->set_qualifier_token(reader.current());
		qualified->set_left(identifier);
		reader.consume();

		if (try_match_identifier(reader, 3))
		{
			qualified->set_identifier(reader.current());
			reader.consume();
		}
		else
		{
			qualified->set_identifier(SyntaxToken(TokenType::Identifier, L"", TextLocation(), true));
		}

		identifier = qualified;
	}

	return identifier;
}

GenericTypeSyntax* SourceParser::read_generic_type(SourceProvider& reader, SyntaxNode* parent, TypeSyntax* underlayingType)
{
	gmt::Arena& arena = m_syntaxTree.get_arena();
	auto generic = arena.emplace_obj<GenericTypeSyntax>(parent);
	
	generic->set_underlaying_type(underlayingType);
	generic->set_type_arguments(read_type_arguments_list(reader, generic));
	return generic;
}

int SourceParser::scan_type_argument_list_end(SourceProvider& reader)
{
	// current token is the opening '<'; returns the reader.peek offset of the
	// token right after the matching '>', or -1 when the tokens ahead do not
	// form a type argument list
	int depth = 1;
	int offset = 1;

	// this scan runs for every '<' in expression context, so its bound is tight:
	// a real type argument list is nowhere near this long
	while (offset < max_type_argument_scan)
	{
		SyntaxToken token = reader.peek(offset - 1);
		TokenType type = token.get_type();

		if (type == TokenType::LessOperator)
		{
			++depth;
			++offset;
			continue;
		}

		if (type == TokenType::GreaterOperator || type == TokenType::RightShiftOperator)
		{
			// '>>' closes two levels at once
			depth -= (type == TokenType::RightShiftOperator) ? 2 : 1;
			if (depth <= 0)
				return offset;

			++offset;
			continue;
		}

		if (is_valid_generic_type_token(type) || is_predefined_type(type))
		{
			// valid inside a type argument list
			++offset;
			continue;
		}

		return -1;
	}

	return -1;
}

bool SourceParser::scan_generic_type_arguments(SourceProvider& reader)
{
	int end = scan_type_argument_list_end(reader);
	return end > 0 && detail::can_follow_type(reader.peek(end).get_type());
}

bool SourceParser::scan_generic_invokation(SourceProvider& reader)
{
	int end = scan_type_argument_list_end(reader);
	return end > 0 && reader.peek(end).get_type() == TokenType::OpenCurl;
}

ParameterSyntax* SourceParser::read_parameter(SourceProvider& reader, SyntaxNode* parent)
{
	gmt::Arena& arena = m_syntaxTree.get_arena();
	auto syntax = arena.emplace_obj<ParameterSyntax>(parent);

	if (try_match_identifier(reader, 3))
	{
		syntax->set_identifier(reader.current());
		reader.consume();
	}
	else
	{
		syntax->set_identifier(SyntaxToken(TokenType::Identifier, L"", TextLocation(), true));
	}

	if (!try_match(reader, { TokenType::Colon }, L"Expected ':' after parameter name", 3))
		return syntax;

	reader.consume(); // consume ':'
	syntax->set_type(read_type(reader, syntax));

	if ((syntax->get_type() == nullptr))
		m_diagnostics.report_error(reader.current(), L"Expected type after ':'");

	return syntax;
}

ParametersListSyntax* SourceParser::read_method_parameters(SourceProvider& reader, SyntaxNode* parent)
{
	RecoveryContext::Guard parseContext(*this, SyntaxKind::ParametersList);
	gmt::Arena& arena = m_syntaxTree.get_arena();
	auto syntax = arena.emplace_obj<ParametersListSyntax>(parent);
	syntax->set_open_token(expect(reader, TokenType::OpenCurl, L"Expected '(' token"));

	gmt::inline_ref_vector<ParameterSyntax, 4> parameters{};

	if (reader.can_consume() && reader.current().get_type() == TokenType::CloseCurl)
	{
		syntax->set_close_token(reader.current());
		reader.consume();
	}
	else
	{
		while (reader.can_consume())
		{
			ParameterSyntax* parameter = read_parameter(reader, syntax);
			if (parameter != nullptr)
				parameters.push_back(parameter);

			if (!try_match(reader, { TokenType::Comma, TokenType::CloseCurl }, L"Expected ',' or ')'", 3))
				break;

			SyntaxToken separatorToken = reader.current();
			reader.consume();

			if (separatorToken.get_type() == TokenType::CloseCurl)
			{
				syntax->set_close_token(separatorToken);
				break;
			}
		}
	}

	syntax->set_parameters(parameters.commit_array(arena));
	return syntax;
}

ParametersListSyntax* SourceParser::read_indexer_parameters(SourceProvider& reader, SyntaxNode* parent)
{
	RecoveryContext::Guard parseContext(*this, SyntaxKind::ParametersList);
	gmt::Arena& arena = m_syntaxTree.get_arena();
	auto syntax = arena.emplace_obj<ParametersListSyntax>(parent);
	syntax->set_open_token(expect(reader, TokenType::OpenSquare, L"Expected '[' token"));

	gmt::inline_ref_vector<ParameterSyntax, 4> parameters{};

	if (reader.can_consume() && reader.current().get_type() == TokenType::CloseSquare)
	{
		syntax->set_close_token(reader.current());
		reader.consume();
	}
	else
	{
		while (reader.can_consume())
		{
			ParameterSyntax* parameter = read_parameter(reader, syntax);
			if (parameter != nullptr)
				parameters.push_back(parameter);

			if (!try_match(reader, { TokenType::Comma, TokenType::CloseSquare }, L"Expected ',' or ']'", 3))
				break;

			SyntaxToken separatorToken = reader.current();
			reader.consume();

			if (separatorToken.get_type() == TokenType::CloseSquare)
			{
				syntax->set_close_token(separatorToken);
				break;
			}
		}
	}

	syntax->set_parameters(parameters.commit_array(arena));
	return syntax;
}

ParameterSyntax* SourceParser::read_lambda_parameter(SourceProvider& reader, SyntaxNode* parent)
{
	gmt::Arena& arena = m_syntaxTree.get_arena();
	auto syntax = arena.emplace_obj<ParameterSyntax>(parent);

	if (try_match_identifier(reader, 3))
	{
		syntax->set_identifier(reader.current());
		reader.consume();
	}
	else
	{
		syntax->set_identifier(SyntaxToken(TokenType::Identifier, L"", TextLocation(), true));
	}

	// lambda parameters may omit the type clause: the expression binder
	// infers it from the delegate type the lambda is bound against
	if (!reader.can_consume() || reader.current().get_type() != TokenType::Colon)
		return syntax;

	reader.consume(); // consume ':'
	syntax->set_type(read_type(reader, syntax));

	if ((syntax->get_type() == nullptr))
		m_diagnostics.report_error(reader.current(), L"Expected type after ':'");

	return syntax;
}

ParametersListSyntax* SourceParser::read_lambda_parameters(SourceProvider& reader, SyntaxNode* parent)
{
	RecoveryContext::Guard parseContext(*this, SyntaxKind::ParametersList);
	gmt::Arena& arena = m_syntaxTree.get_arena();
	auto syntax = arena.emplace_obj<ParametersListSyntax>(parent);
	SyntaxToken openToken = expect(reader, TokenType::PipeOperator, L"Expected '|' token");
	syntax->set_open_token(openToken);

	gmt::inline_ref_vector<ParameterSyntax, 4> parameters{};

	if (reader.can_consume() && reader.current().get_type() == TokenType::PipeOperator)
	{
		syntax->set_close_token(reader.current());
		reader.consume();
	}
	else
	{
		while (reader.can_consume())
		{
			ParameterSyntax* parameter = read_lambda_parameter(reader, syntax);
			if (parameter != nullptr)
				parameters.push_back(parameter);

			if (!try_match(reader, { TokenType::Comma, TokenType::PipeOperator }, L"Expected ',' or '|'", 3))
				break;

			SyntaxToken separatorToken = reader.current();
			reader.consume();

			if (separatorToken.get_type() == TokenType::PipeOperator)
			{
				syntax->set_close_token(separatorToken);
				break;
			}
		}
	}

	syntax->set_parameters(parameters.commit_array(arena));
	return syntax;
}

TypeParameterSyntax* SourceParser::read_type_parameter(SourceProvider& reader, SyntaxNode* parent)
{
	gmt::Arena& arena = m_syntaxTree.get_arena();
	auto syntax = arena.emplace_obj<TypeParameterSyntax>(parent);

	if (try_match_identifier(reader, 3))
	{
		syntax->set_identifier(reader.current());
		reader.consume();
	}
	else
	{
		syntax->set_identifier(SyntaxToken(TokenType::Identifier, L"", TextLocation(), true));
	}

	return syntax;
}

TypeParametersListSyntax* SourceParser::read_generic_type_parameters(SourceProvider& reader, SyntaxNode* parent)
{
	RecoveryContext::Guard parseContext(*this, SyntaxKind::TypeParametersList);
	gmt::Arena& arena = m_syntaxTree.get_arena();
	auto syntax = arena.emplace_obj<TypeParametersListSyntax>(parent);
	syntax->set_open_token(expect(reader, TokenType::LessOperator, L"Expected '<' token"));

	gmt::inline_ref_vector<TypeParameterSyntax, 4> typeParameters{};

	if (reader.can_consume() && reader.current().get_type() == TokenType::GreaterOperator)
	{
		syntax->set_close_token(reader.current());
		reader.consume();
	}
	else
	{
		while (reader.can_consume())
		{
			TypeParameterSyntax* typeParameter = read_type_parameter(reader, syntax);
			if (typeParameter != nullptr)
				typeParameters.push_back(typeParameter);

			if (!try_match(reader, { TokenType::Comma, TokenType::GreaterOperator }, L"Expected ',' or '>'", 3))
				break;

			SyntaxToken separatorToken = reader.current();
			reader.consume();

			if (separatorToken.get_type() == TokenType::GreaterOperator)
			{
				syntax->set_close_token(separatorToken);
				break;
			}
		}
	}

	syntax->set_parameters(typeParameters.commit_array(arena));
	return syntax;
}

ArgumentSyntax* SourceParser::read_argument(SourceProvider& reader, SyntaxNode* parent)
{
	gmt::Arena& arena = m_syntaxTree.get_arena();
	auto syntax = arena.emplace_obj<ArgumentSyntax>(parent);

	syntax->set_expression(read_expression(reader, syntax));
	if ((syntax->get_expression() == nullptr))
		m_diagnostics.report_error(reader.current(), L"Expected argument expression");

	return syntax;
}

ArgumentsListSyntax* SourceParser::read_arguments_list(SourceProvider& reader, SyntaxNode* parent)
{
	RecoveryContext::Guard parseContext(*this, SyntaxKind::ArgumentsList);
	gmt::Arena& arena = m_syntaxTree.get_arena();
	auto syntax = arena.emplace_obj<ArgumentsListSyntax>(parent);
	syntax->set_open_token(expect(reader, TokenType::OpenCurl, L"Expected '(' token"));

	gmt::inline_ref_vector<ArgumentSyntax, 4> arguments{};

	if (reader.can_consume() && reader.current().get_type() == TokenType::CloseCurl)
	{
		syntax->set_close_token(reader.current());
		reader.consume();
	}
	else
	{
		while (reader.can_consume())
		{
			ArgumentSyntax* argument = read_argument(reader, syntax);
			if (argument != nullptr)
				arguments.push_back(argument);

			if (!try_match(reader, { TokenType::Comma, TokenType::CloseCurl }, L"Expected ',' or ')'", 3))
				break;

			SyntaxToken separatorToken = reader.current();
			reader.consume();

			if (separatorToken.get_type() == TokenType::CloseCurl)
			{
				syntax->set_close_token(separatorToken);
				break;
			}
		}
	}

	syntax->set_arguments(arguments.commit_array(arena));
	return syntax;
}

TypeArgumentsListSyntax* SourceParser::read_type_arguments_list(SourceProvider& reader, SyntaxNode* parent)
{
	RecoveryContext::Guard parseContext(*this, SyntaxKind::TypeArgumentsList);
	gmt::Arena& arena = m_syntaxTree.get_arena();
	auto syntax = arena.emplace_obj<TypeArgumentsListSyntax>(parent);
	syntax->set_open_token(expect(reader, TokenType::LessOperator, L"Expected '<' token"));

	gmt::inline_ref_vector<TypeSyntax, 4> types{};

	if (reader.can_consume() && reader.current().get_type() == TokenType::GreaterOperator)
	{
		syntax->set_close_token(reader.current());
		reader.consume();
	}
	else
	{
		while (reader.can_consume())
		{
			TypeSyntax* type = read_type(reader, syntax);
			if (type != nullptr)
				types.push_back(type);

			SyntaxToken closerToken{};
			if (detail::try_consume_generic_closer(reader, closerToken))
			{
				syntax->set_close_token(closerToken);
				break;
			}

			if (!try_match(reader, { TokenType::Comma }, L"Expected ',' or '>'", 3))
				break;

			reader.consume(); // consume ','
		}
	}

	syntax->set_types(types.commit_array(arena));
	return syntax;
}

BaseTypesListSyntax* SourceParser::read_base_types(SourceProvider& reader, SyntaxNode* parent)
{
	RecoveryContext::Guard parseContext(*this, SyntaxKind::BaseTypesList);
	gmt::Arena& arena = m_syntaxTree.get_arena();
	auto syntax = arena.emplace_obj<BaseTypesListSyntax>(parent);

	gmt::inline_ref_vector<TypeSyntax, 4> baseTypes{};
	while (reader.can_consume())
	{
		TokenType currentType = reader.current().get_type();
		if (currentType != TokenType::Identifier && !is_predefined_type(currentType))
			break;

		TypeSyntax* baseType = read_type(reader, syntax);
		if (baseType == nullptr)
			break;

		baseTypes.push_back(baseType);
		if (reader.can_consume() && reader.current().get_type() != TokenType::Comma)
			break;

		reader.consume();
	}

	syntax->set_types(baseTypes.commit_array(arena));
	return syntax;
}

WhereClauseSyntax* SourceParser::read_where_clause(SourceProvider& reader, SyntaxNode* parent)
{
	gmt::Arena& arena = m_syntaxTree.get_arena();
	auto syntax = arena.emplace_obj<WhereClauseSyntax>(parent);
	syntax->set_where_keyword(expect(reader, TokenType::WhereKeyword, L"Expected 'where' keyword"));

	if (try_match_identifier(reader, 3))
	{
		syntax->set_identifier(reader.current());
		reader.consume();
	}
	else
	{
		syntax->set_identifier(SyntaxToken(TokenType::Identifier, L"", TextLocation(), true));
	}

	syntax->set_colon(expect(reader, TokenType::Colon, L"Expected ':' after type parameter"));

	gmt::inline_ref_vector<TypeSyntax, 4> constraintTypes{};
	while (reader.can_consume())
	{
		TokenType currentType = reader.current().get_type();
		if (currentType != TokenType::Identifier && !is_predefined_type(currentType))
			break;

		TypeSyntax* constraintType = read_type(reader, syntax);
		if (constraintType == nullptr)
			break;

		constraintTypes.push_back(constraintType);
		if (reader.can_consume() && reader.current().get_type() != TokenType::Comma)
			break;

		reader.consume();
	}

	syntax->set_constraint_types(constraintTypes.commit_array(arena));
	return syntax;
}

WhereClausesListSyntax* SourceParser::read_where_clauses(SourceProvider& reader, SyntaxNode* parent)
{
	RecoveryContext::Guard parseContext(*this, SyntaxKind::WhereClausesList);
	gmt::Arena& arena = m_syntaxTree.get_arena();
	auto syntax = arena.emplace_obj<WhereClausesListSyntax>(parent);

	gmt::inline_ref_vector<WhereClauseSyntax, 2> clauses{};
	while (reader.can_consume() && reader.current().get_type() == TokenType::WhereKeyword)
		clauses.push_back(read_where_clause(reader, syntax));

	syntax->set_clauses(clauses.commit_array(arena));
	return syntax;
}

BlockSyntax* SourceParser::read_body(SourceProvider& reader, SyntaxNode* parent)
{
	if (!reader.can_consume())
	{
		SyntaxToken eofToken(TokenType::EndOfFile, L"", TextLocation());
		m_diagnostics.report_error(eofToken, L"Expected method body");
		return nullptr;
	}

	TokenType type = reader.current().get_type();
	if (type == TokenType::OpenBrace)
		return read_statements_block(reader, parent);

	if (type == TokenType::LambdaOperator)
		return read_arrow_clause(reader, parent);

	m_diagnostics.report_error(reader.current(), L"Expected method body");
	return nullptr;
}

StatementsBlockSyntax* SourceParser::read_statements_block(SourceProvider& reader, SyntaxNode* parent)
{
	RecoveryContext::Guard parseContext(*this, SyntaxKind::StatementsBlock);
	gmt::Arena& arena = m_syntaxTree.get_arena();
	auto syntax = arena.emplace_obj<StatementsBlockSyntax>(parent);

	++m_blockDepth;
	if (m_blockDepth > max_block_depth)
	{
		m_diagnostics.report_error(reader.current(), L"Statement nesting is too deep");

		// skip the rest of this block to avoid stack overflow
		syntax->set_open_bracket(expect(reader, TokenType::OpenBrace, L"Expected '{'"));
		while (reader.can_consume() && reader.current().get_type() != TokenType::CloseBrace)
			reader.consume();

		if (reader.can_consume())
			reader.consume();

		--m_blockDepth;
		return syntax;
	}

	syntax->set_open_bracket(expect(reader, TokenType::OpenBrace, L"Expected '{'"));

	gmt::inline_ref_vector<StatementSyntax, 10> statements{};

	ProgressGuard progress(reader);
	while (reader.can_consume())
	{
		if (!progress.progressed())
		{
			m_diagnostics.report_error(reader.current(), L"Parser made no progress - aborting statement block");
			break;
		}

		if (reader.current().get_type() == TokenType::CloseBrace)
			break;

		// a statement can only begin with a statement-starting token, so anything
		// else is junk the block skips in one pass instead of one error per token
		if (!can_start_statement(reader.current().get_type()))
		{
			m_diagnostics.report_error(reader.current(), L"Unexpected token in statement block");
			reader.consume();
			try_synchronize(reader);
			continue;
		}

		StatementSyntax* statement = read_statement(reader, syntax);
		if (statement != nullptr)
			statements.push_back(statement);
		else
			try_synchronize(reader); // the block itself resyncs at '}'
	}

	syntax->set_close_bracket(expect(reader, TokenType::CloseBrace, L"Expected '}'"));
	syntax->set_statements(statements.commit_array(arena));
	--m_blockDepth;
	return syntax;
}

ArrowClauseSyntax* SourceParser::read_arrow_clause(SourceProvider& reader, SyntaxNode* parent)
{
	gmt::Arena& arena = m_syntaxTree.get_arena();
	auto syntax = arena.emplace_obj<ArrowClauseSyntax>(parent);

	syntax->set_arrow_token(reader.current());
	reader.consume(); // consume '=>'

	syntax->set_expression(read_expression(reader, syntax));
	return syntax;
}

StatementSyntax* SourceParser::read_statement(SourceProvider& reader, SyntaxNode* parent)
{
	if (!reader.can_consume())
		return nullptr;

	// keyword statement kinds are dispatched here
	switch (reader.current().get_type())
	{
		case TokenType::Semicolon:
		{
			// empty statement
			gmt::Arena& arena = m_syntaxTree.get_arena();
			auto syntax = arena.emplace_obj<ExpressionStatementSyntax>(parent);
			syntax->set_semicolon(reader.current());
			reader.consume();
			return syntax;
		}

		case TokenType::TryKeyword:
		{
			if (reader.can_peek() && reader.peek(0).get_type() == TokenType::OpenBrace)
				return read_try_statement(reader, parent);

			// fall through to an expression statement when 'try' is not followed by a block,
			// so try expression statements can be written as 'try expr;'
			break;
		}

		case TokenType::DeferKeyword:
			return read_defer(reader, parent);

		case TokenType::ReturnKeyword:
			return read_return_statement(reader, parent);

		case TokenType::BreakKeyword:
			return read_break_statement(reader, parent);

		case TokenType::ContinueKeyword:
			return read_continue_statement(reader, parent);

		case TokenType::IfKeyword:
		case TokenType::UnlessKeyword:
			return read_conditional_clause(reader, parent);

		case TokenType::ThrowKeyword:
			return read_throw_statement(reader, parent);

		case TokenType::WhileKeyword:
			return read_while_statement(reader, parent);

		case TokenType::UntilKeyword:
			return read_until_statement(reader, parent);

		case TokenType::ForKeyword:
			return read_for_in_statement(reader, parent);

		default:
			break;
	}

	// variable declarations 'name: Type = expr' / 'name := expr' - two-token lookahead
	if (is_identifier_like(reader.current().get_type()) && reader.can_peek())
	{
		TokenType peekType = reader.peek().get_type();
		if (peekType == TokenType::Colon || peekType == TokenType::DeclareAssignOperator)
			return read_variable_statement(reader, parent);
	}

	// fall through to an expression statement when no other statement kind matched
	return read_expression_statement(reader, parent);
}

VariableStatementSyntax* SourceParser::read_variable_statement(SourceProvider& reader, SyntaxNode* parent)
{
	gmt::Arena& arena = m_syntaxTree.get_arena();
	auto syntax = arena.emplace_obj<VariableStatementSyntax>(parent);

	// current is the variable name, the caller confirmed ':' or ':=' via peek
	syntax->set_identifier(reader.current());
	reader.consume();

	if (reader.current().get_type() == TokenType::Colon)
	{
		reader.consume(); // consume ':'
		syntax->set_type(read_type(reader, syntax));

		if ((syntax->get_type() == nullptr))
			m_diagnostics.report_error(reader.current(), L"Expected type after ':'");
	}
	else
	{
		// ':=' - the type is inferred by semantic analysis
		syntax->set_assign_token(reader.current());
		reader.consume();
	}

	if (syntax->get_assign_token().is_missing()
		&& reader.can_consume()
		&& reader.current().get_type() == TokenType::AssignOperator)
	{
		syntax->set_assign_token(reader.current());
		reader.consume();
	}

	if (reader.can_consume() && reader.current().get_type() != TokenType::Semicolon)
	{
		syntax->set_expression(read_expression(reader, syntax, 0));
	}
	else
	{
		m_diagnostics.report_error(reader.current(), L"Variable declaration is missing an initializer");
	}

	syntax->set_semicolon(expect(reader, TokenType::Semicolon, L"Expected ';'"));
	return syntax;
}

StatementSyntax* SourceParser::read_defer(SourceProvider& reader, SyntaxNode* parent)
{
	// current is 'defer'; classify the deferred body by looking past the keyword
	TokenType nextType = reader.peek().get_type();

	if (nextType == TokenType::OpenBrace)
		return read_defer_block(reader, parent);

	if (is_identifier_like(nextType))
	{
		TokenType afterName = reader.peek(1).get_type();
		if (afterName == TokenType::Colon || afterName == TokenType::DeclareAssignOperator)
			return read_defer_variable(reader, parent);
	}

	return read_defer_statement(reader, parent);
}

DeferStatementSyntax* SourceParser::read_defer_statement(SourceProvider& reader, SyntaxNode* parent)
{
	gmt::Arena& arena = m_syntaxTree.get_arena();
	auto syntax = arena.emplace_obj<DeferStatementSyntax>(parent);

	// defer expression;
	syntax->set_defer_keyword(expect(reader, TokenType::DeferKeyword, L"Expected 'defer' keyword"));
	syntax->set_expression(read_expression(reader, syntax, 0));
	syntax->set_semicolon(expect(reader, TokenType::Semicolon, L"Expected ';'"));

	return syntax;
}

DeferBlockSyntax* SourceParser::read_defer_block(SourceProvider& reader, SyntaxNode* parent)
{
	gmt::Arena& arena = m_syntaxTree.get_arena();
	auto syntax = arena.emplace_obj<DeferBlockSyntax>(parent);

	// defer { statement1; statement2; }
	syntax->set_defer_keyword(expect(reader, TokenType::DeferKeyword, L"Expected 'defer' keyword"));
	syntax->set_block(read_statements_block(reader, syntax));

	return syntax;
}

DeferVariableSyntax* SourceParser::read_defer_variable(SourceProvider& reader, SyntaxNode* parent)
{
	gmt::Arena& arena = m_syntaxTree.get_arena();
	auto syntax = arena.emplace_obj<DeferVariableSyntax>(parent);

	// defer disposable: DisposableService = GetDisposable(); / defer disposable := GetDisposable();
	syntax->set_defer_keyword(expect(reader, TokenType::DeferKeyword, L"Expected 'defer' keyword"));
	syntax->set_variable(read_variable_statement(reader, syntax));

	return syntax;
}

ReturnStatementSyntax* SourceParser::read_return_statement(SourceProvider& reader, SyntaxNode* parent)
{
	gmt::Arena& arena = m_syntaxTree.get_arena();
	auto syntax = arena.emplace_obj<ReturnStatementSyntax>(parent);

	// return expr; / return;
	syntax->set_return_keyword(expect(reader, TokenType::ReturnKeyword, L"Expected 'return' keyword"));

	if (reader.can_consume() && reader.current().get_type() != TokenType::Semicolon)
		syntax->set_expression(read_expression(reader, syntax, 0));

	syntax->set_semicolon(expect(reader, TokenType::Semicolon, L"Expected ';'"));
	return syntax;
}

BreakStatementSyntax* SourceParser::read_break_statement(SourceProvider& reader, SyntaxNode* parent)
{
	gmt::Arena& arena = m_syntaxTree.get_arena();
	auto syntax = arena.emplace_obj<BreakStatementSyntax>(parent);

	// break; / break tag;
	syntax->set_break_keyword(expect(reader, TokenType::BreakKeyword, L"Expected 'break' keyword"));

	if (reader.can_consume() && is_identifier_like(reader.current().get_type()))
	{
		syntax->set_tag(reader.current());
		reader.consume();
	}

	syntax->set_semicolon(expect(reader, TokenType::Semicolon, L"Expected ';'"));
	return syntax;
}

ContinueStatementSyntax* SourceParser::read_continue_statement(SourceProvider& reader, SyntaxNode* parent)
{
	gmt::Arena& arena = m_syntaxTree.get_arena();
	auto syntax = arena.emplace_obj<ContinueStatementSyntax>(parent);

	// continue; / continue tag;
	syntax->set_continue_keyword(expect(reader, TokenType::ContinueKeyword, L"Expected 'continue' keyword"));

	if (reader.can_consume() && is_identifier_like(reader.current().get_type()))
	{
		syntax->set_tag(reader.current());
		reader.consume();
	}

	syntax->set_semicolon(expect(reader, TokenType::Semicolon, L"Expected ';'"));
	return syntax;
}

ConditionalClauseBaseSyntax* SourceParser::read_conditional_clause(SourceProvider& reader, SyntaxNode* parent)
{
	DepthGuard depthGuard(m_expressionDepth);
	if (m_expressionDepth > max_expression_depth)
	{
		m_diagnostics.report_error(reader.current(), L"Conditional chain is too deeply nested");

		// skip only to the next boundary of the enclosing construct; consuming the
		// rest of the file here threw away every declaration that followed
		try_synchronize(reader);
		return nullptr;
	}

	gmt::Arena& arena = m_syntaxTree.get_arena();

	if (!reader.can_consume())
		return nullptr;

	TokenType type = reader.current().get_type();

	// if condition { } / unless condition { }
	if (type == TokenType::IfKeyword || type == TokenType::UnlessKeyword)
	{
		ConditionalClauseSyntax* clause = nullptr;

		if (type == TokenType::IfKeyword)
		{
			auto syntax = arena.emplace_obj<IfStatementSyntax>(parent);
			syntax->set_if_keyword(reader.current());
			clause = syntax;
		}
		else
		{
			auto syntax = arena.emplace_obj<UnlessStatementSyntax>(parent);
			syntax->set_unless_keyword(reader.current());
			clause = syntax;
		}
		reader.consume();

		clause->set_condition(read_expression(reader, clause, 0));
		clause->set_block(read_statements_block(reader, clause));

		if (reader.can_consume() && reader.current().get_type() == TokenType::ElseKeyword)
			clause->set_next(read_conditional_clause(reader, clause));

		return clause;
	}

	// else { } / else if condition { } / else unless condition { }
	if (type == TokenType::ElseKeyword)
	{
		SyntaxToken elseKeyword = reader.current();
		reader.consume(); // consume 'else'

		if (reader.current().get_type() == TokenType::IfKeyword || reader.current().get_type() == TokenType::UnlessKeyword)
			return read_conditional_clause(reader, parent);

		auto syntax = arena.emplace_obj<ElseStatementSyntax>(parent);
		syntax->set_else_keyword(elseKeyword);
		syntax->set_block(read_statements_block(reader, syntax));
		return syntax;
	}

	m_diagnostics.report_error(reader.current(), L"Expected 'if', 'unless' or 'else' keyword");
	return nullptr;
}

ThrowStatementSyntax* SourceParser::read_throw_statement(SourceProvider& reader, SyntaxNode* parent)
{
	gmt::Arena& arena = m_syntaxTree.get_arena();
	auto syntax = arena.emplace_obj<ThrowStatementSyntax>(parent);

	// throw expression; / throw;
	syntax->set_throw_keyword(expect(reader, TokenType::ThrowKeyword, L"Expected 'throw' keyword"));

	if (reader.can_consume() && reader.current().get_type() != TokenType::Semicolon)
		syntax->set_expression(read_expression(reader, syntax, 0));

	syntax->set_semicolon(expect(reader, TokenType::Semicolon, L"Expected ';'"));
	return syntax;
}

TryStatementSyntax* SourceParser::read_try_statement(SourceProvider& reader, SyntaxNode* parent)
{
	gmt::Arena& arena = m_syntaxTree.get_arena();
	auto syntax = arena.emplace_obj<TryStatementSyntax>(parent);

	// try { } catch ex: Type { } catch Type { } catch { }
	syntax->set_try_keyword(expect(reader, TokenType::TryKeyword, L"Expected 'try' keyword"));
	syntax->set_try_block(read_statements_block(reader, syntax));

	gmt::inline_ref_vector<CatchClauseSyntax, 2> clauses{};

	while (reader.can_consume() && reader.current().get_type() == TokenType::CatchKeyword)
	{
		CatchClauseSyntax* clause = read_catch_clause(reader, syntax);
		if (clause != nullptr)
			clauses.push_back(clause);
		else
			reader.consume(); // error recovery: guarantee progress
	}

	syntax->set_catch_clauses(clauses.commit_array(arena));

	if (clauses.get_vector().empty())
		m_diagnostics.report_error(syntax->get_try_keyword(), L"'try' statement must have at least one 'catch' clause");

	return syntax;
}

CatchClauseSyntax* SourceParser::read_catch_clause(SourceProvider& reader, SyntaxNode* parent)
{
	gmt::Arena& arena = m_syntaxTree.get_arena();
	auto syntax = arena.emplace_obj<CatchClauseSyntax>(parent);

	// catch identifier: Type { } / catch Type { } / catch { }
	syntax->set_catch_keyword(expect(reader, TokenType::CatchKeyword, L"Expected 'catch' keyword"));

	bool declaresVariable = is_identifier_like(reader.current().get_type()) && reader.peek(0).get_type() == TokenType::Colon;
	if (declaresVariable)
	{
		syntax->set_identifier(reader.current());
		reader.consume();

		syntax->set_colon(reader.current());
		reader.consume(); // consume ':'

		syntax->set_exception_type(read_type(reader, syntax));
	}
	else if (reader.current().get_type() == TokenType::Identifier || is_predefined_type(reader.current().get_type()))
	{
		syntax->set_exception_type(read_type(reader, syntax));
	}
	else if (reader.current().get_type() != TokenType::OpenBrace)
	{
		m_diagnostics.report_error(reader.current(), L"Catch clause must declare an exception variable or type");
	}

	syntax->set_body(read_statements_block(reader, syntax));
	return syntax;
}

WhileStatementSyntax* SourceParser::read_while_statement(SourceProvider& reader, SyntaxNode* parent)
{
	gmt::Arena& arena = m_syntaxTree.get_arena();
	auto syntax = arena.emplace_obj<WhileStatementSyntax>(parent);

	// while condition { }
	syntax->set_while_keyword(expect(reader, TokenType::WhileKeyword, L"Expected 'while' keyword"));
	syntax->set_condition(read_expression(reader, syntax, 0));
	syntax->set_block(read_statements_block(reader, syntax));

	return syntax;
}

UntilStatementSyntax* SourceParser::read_until_statement(SourceProvider& reader, SyntaxNode* parent)
{
	gmt::Arena& arena = m_syntaxTree.get_arena();
	auto syntax = arena.emplace_obj<UntilStatementSyntax>(parent);

	// until condition { }
	syntax->set_until_keyword(expect(reader, TokenType::UntilKeyword, L"Expected 'until' keyword"));
	syntax->set_condition(read_expression(reader, syntax, 0));
	syntax->set_block(read_statements_block(reader, syntax));

	return syntax;
}

ForInStatementSyntax* SourceParser::read_for_in_statement(SourceProvider& reader, SyntaxNode* parent)
{
	gmt::Arena& arena = m_syntaxTree.get_arena();
	auto syntax = arena.emplace_obj<ForInStatementSyntax>(parent);

	// for identifier in expression { }
	syntax->set_for_keyword(expect(reader, TokenType::ForKeyword, L"Expected 'for' keyword"));

	if (is_identifier_like(reader.current().get_type()))
	{
		syntax->set_identifier(reader.current());
		reader.consume();
	}
	else
	{
		m_diagnostics.report_error(reader.current(), L"Expected identifier after 'for'");
	}

	syntax->set_in_keyword(expect(reader, TokenType::InKeyword, L"Expected 'in' keyword"));
	syntax->set_range_expression(read_expression(reader, syntax, 0));

	syntax->set_block(read_statements_block(reader, syntax));
	return syntax;
}

ExpressionStatementSyntax* SourceParser::read_expression_statement(SourceProvider& reader, SyntaxNode* parent)
{
	gmt::Arena& arena = m_syntaxTree.get_arena();
	auto syntax = arena.emplace_obj<ExpressionStatementSyntax>(parent);

	syntax->set_expression(read_expression(reader, syntax));
	if ((syntax->get_expression() == nullptr))
	{
		// error already reported by read_expression; skip the offending token to guarantee progress
		if (reader.can_consume())
			reader.consume();

		return syntax;
	}

	syntax->set_semicolon(expect(reader, TokenType::Semicolon, L"Expected ';'"));
	return syntax;
}

ExpressionSyntax* SourceParser::read_expression(SourceProvider& reader, SyntaxNode* parent, int parentPrecedence)
{
	gmt::Arena& arena = m_syntaxTree.get_arena();

	DepthGuard depthGuard(m_expressionDepth);
	if (m_expressionDepth > max_expression_depth)
	{
		m_diagnostics.report_error(reader.current(), L"Expression is too deeply nested");
		return nullptr;
	}

	ExpressionSyntax* left = read_operand(reader, parent);

	int chainLength = 0;
	while (left != nullptr && reader.can_consume())
	{
		SyntaxToken operation = reader.current();
		TokenType operationType = operation.get_type();

		if (is_operator(operationType) && ++chainLength > max_expression_chain)
		{
			m_diagnostics.report_error(operation, L"Expression is too long");
			break;
		}

		// type-testing operators take a type on the right
		if (operationType == TokenType::IsOperator || operationType == TokenType::AsOperator)
		{
			int precedence = get_operator_precendence(operationType);
			if (precedence <= parentPrecedence)
				break;

			reader.consume();

			TypeSyntax* targetType = read_type(reader, parent);
			if (targetType == nullptr)
				break;

			if (operationType == TokenType::AsOperator)
			{
				auto cast = arena.emplace_obj<CastExpressionSyntax>(parent);
				cast->set_operator_token(operation);
				cast->set_expression(left);
				cast->set_target_type(targetType);
				left = cast;
			}
			else
			{
				auto isExpression = arena.emplace_obj<IsExpressionSyntax>(parent);
				isExpression->set_operator_token(operation);
				isExpression->set_expression(left);
				isExpression->set_target_type(targetType);
				left = isExpression;
			}

			continue;
		}

		// assignment operators bind the loosest and are right-associative
		if (is_operator(operationType) && get_operator_precendence(operationType) == 1)
		{
			reader.consume();

			ExpressionSyntax* right = read_expression(reader, parent, 0);
			if (right == nullptr)
				break;

			auto assignment = arena.emplace_obj<BinaryExpressionSyntax>(parent);
			assignment->set_left(left);
			assignment->set_operator_token(operation);
			assignment->set_right(right);
			left = assignment;
			continue;
		}

		if (!is_binary_operator(operationType))
			break;

		int precedence = get_operator_precendence(operationType);
		if (precedence <= parentPrecedence)
			break;

		reader.consume();

		ExpressionSyntax* right = read_expression(reader, parent, precedence);
		if (right == nullptr)
			break;

		if (operationType == TokenType::RangeOperator || operationType == TokenType::RangeInclusiveOperator)
		{
			auto range = arena.emplace_obj<RangeExpressionSyntax>(parent);
			range->set_operator_token(operation);
			range->set_left(left);
			range->set_right(right);

			left = range;
			continue;
		}

		auto binary = arena.emplace_obj<BinaryExpressionSyntax>(parent);
		binary->set_left(left);
		binary->set_operator_token(operation);
		binary->set_right(right);
		left = binary;
	}

	return left;
}

ExpressionSyntax* SourceParser::read_operand(SourceProvider& reader, SyntaxNode* parent)
{
	DepthGuard depthGuard(m_expressionDepth);
	if (m_expressionDepth > max_expression_depth)
	{
		m_diagnostics.report_error(reader.current(), L"Expression is too deeply nested");
		return nullptr;
	}

	if (!reader.can_consume())
	{
		SyntaxToken eofToken(TokenType::EndOfFile, L"", TextLocation());
		m_diagnostics.report_error(eofToken, L"Expected expression");
		return nullptr;
	}

	SyntaxToken current = reader.current();

	// prefix unary operators bind the tightest: '-a * b' is '(-a) * b'
	if (is_left_unary_operator(current.get_type()))
		return read_unary_expression(reader, parent);

	switch (current.get_type())
	{
		case TokenType::NullLiteral:
		case TokenType::CharLiteral:
		case TokenType::StringLiteral:
		case TokenType::BooleanLiteral:
		case TokenType::NumberLiteral:
		case TokenType::FloatLiteral:
		case TokenType::ByteLiteral:
			return read_linked_expression(reader, parent, read_literal_expression(reader, parent));

		case TokenType::DefaultKeyword:
			return read_linked_expression(reader, parent, read_default_expression(reader, parent));

		case TokenType::OpenCurl: // parenthesized grouping
		{
			reader.consume();
			ExpressionSyntax* inner = read_expression(reader, parent, 0);
			expect(reader, TokenType::CloseCurl, L"Expected ')'");
			return read_linked_expression(reader, parent, inner);
		}

		case TokenType::AwaitKeyword:
			return read_await_expression(reader, parent);

		case TokenType::IfKeyword: // ternary if-expression 'if cond a else b'
			return read_if_expression(reader, parent);

		case TokenType::OpenSquare: // collection expression '[1, 2, 3]'
			return read_linked_expression(reader, parent, read_collection_expression(reader, parent));

		case TokenType::NewKeyword: // object creation 'new T(args)'
			return read_linked_expression(reader, parent, read_object_expression(reader, parent));

		case TokenType::PipeOperator: // lambda '|args| => expr' / '|args| { }' - at operand position '|' can only be a lambda parameter list
			return read_lambda_expression(reader, parent);

		default:
			break;
	}

	if (is_identifier_like(current.get_type()))
	{
		// identifier-led operand: name, namespace-qualified name, generic instantiation, then the member access / invocation chain
		TypeSyntax* name = read_identifier_name_type(reader, parent);

		// in expression context '<' is generic only when the scan confirms it
		if (reader.can_consume() && reader.current().get_type() == TokenType::LessOperator && scan_generic_type_arguments(reader))
			name = read_generic_type(reader, parent, name);

		return read_linked_expression(reader, parent, name);
	}

	m_diagnostics.report_error(current, L"Expected expression");
	return nullptr;
}

InvokationExpressionSyntax* SourceParser::read_invokation_expression(SourceProvider& reader, SyntaxNode* parent, ExpressionSyntax* previous, const SyntaxToken& identifier, const SyntaxToken& delimeter, TypeArgumentsListSyntax* typeArguments)
{
	gmt::Arena& arena = m_syntaxTree.get_arena();
	auto invocation = arena.emplace_obj<InvokationExpressionSyntax>(parent);

	invocation->set_previous(previous);
	invocation->set_identifier(identifier);
	invocation->set_delimeter_token(delimeter);
	invocation->set_type_arguments(typeArguments);
	invocation->set_arguments(read_arguments_list(reader, invocation));
	return invocation;
}

LiteralExpressionSyntax* SourceParser::read_literal_expression(SourceProvider& reader, SyntaxNode* parent)
{
	gmt::Arena& arena = m_syntaxTree.get_arena();
	auto syntax = arena.emplace_obj<LiteralExpressionSyntax>(parent);

	syntax->set_literal(reader.current());
	reader.consume();

	return syntax;
}

DefaultExpressionSyntax* SourceParser::read_default_expression(SourceProvider& reader, SyntaxNode* parent)
{
	gmt::Arena& arena = m_syntaxTree.get_arena();
	auto syntax = arena.emplace_obj<DefaultExpressionSyntax>(parent);

	syntax->set_default_keyword(reader.current());
	reader.consume();

	if (reader.can_consume() && reader.current().get_type() == TokenType::OpenCurl)
	{
		reader.consume();
		syntax->set_type(read_type(reader, syntax));
		expect(reader, TokenType::CloseCurl, L"Expected ')'");
	}

	return syntax;
}

UnaryExpressionSyntax* SourceParser::read_unary_expression(SourceProvider& reader, SyntaxNode* parent)
{
	gmt::Arena& arena = m_syntaxTree.get_arena();
	auto syntax = arena.emplace_obj<UnaryExpressionSyntax>(parent);

	syntax->set_operator_token(reader.current());
	reader.consume();

	// operand binds the tightest: '-a * b' is '(-a) * b', '-a[i]' is '-(a[i])'
	syntax->set_operand(read_operand(reader, parent));
	return syntax;
}

AwaitExpressionSyntax* SourceParser::read_await_expression(SourceProvider& reader, SyntaxNode* parent)
{
	gmt::Arena& arena = m_syntaxTree.get_arena();
	auto syntax = arena.emplace_obj<AwaitExpressionSyntax>(parent);

	syntax->set_await_keyword(reader.current());
	reader.consume();

	// operand binds the tightest: 'await x + y' is '(await x) + y'
	syntax->set_expression(read_operand(reader, parent));
	return syntax;
}

IfExpressionSyntax* SourceParser::read_if_expression(SourceProvider& reader, SyntaxNode* parent)
{
	gmt::Arena& arena = m_syntaxTree.get_arena();
	auto syntax = arena.emplace_obj<IfExpressionSyntax>(parent);

	syntax->set_if_keyword(reader.current());
	reader.consume(); // consume 'if'

	syntax->set_condition(read_expression(reader, syntax, 0));
	syntax->set_then_expression(read_expression(reader, syntax, 0));

	if (reader.can_consume() && reader.current().get_type() == TokenType::ElseKeyword)
	{
		syntax->set_else_keyword(reader.current());
		reader.consume();

		syntax->set_else_expression(read_expression(reader, syntax, 0));
	}

	return syntax;
}

CollectionExpressionSyntax* SourceParser::read_collection_expression(SourceProvider& reader, SyntaxNode* parent)
{
	gmt::Arena& arena = m_syntaxTree.get_arena();
	auto syntax = arena.emplace_obj<CollectionExpressionSyntax>(parent);
	syntax->set_open_bracket(expect(reader, TokenType::OpenSquare, L"Expected '['"));

	gmt::inline_ref_vector<ExpressionSyntax, 8> values{};

	if (reader.can_consume() && reader.current().get_type() == TokenType::CloseSquare)
	{
		syntax->set_close_bracket(reader.current());
		reader.consume();
	}
	else
	{
		while (reader.can_consume())
		{
			ExpressionSyntax* value = read_expression(reader, syntax, 0);
			if (value != nullptr)
				values.push_back(value);

			if (!try_match(reader, { TokenType::Comma, TokenType::CloseSquare }, L"Expected ',' or ']'", 3))
				break;

			SyntaxToken separatorToken = reader.current();
			reader.consume();

			if (separatorToken.get_type() == TokenType::CloseSquare)
			{
				syntax->set_close_bracket(separatorToken);
				break;
			}
		}
	}

	syntax->set_values(values.commit_array(arena));
	return syntax;
}

ObjectExpressionSyntax* SourceParser::read_object_expression(SourceProvider& reader, SyntaxNode* parent)
{
	gmt::Arena& arena = m_syntaxTree.get_arena();
	auto syntax = arena.emplace_obj<ObjectExpressionSyntax>(parent);

	syntax->set_new_token(expect(reader, TokenType::NewKeyword, L"Expected 'new' keyword"));
	syntax->set_type(read_type(reader, syntax));

	if ((syntax->get_type() == nullptr))
	{
		m_diagnostics.report_error(reader.current(), L"Expected type after 'new'");
		return syntax;
	}

	if (reader.can_consume() && reader.current().get_type() == TokenType::OpenSquare)
	{
		// fixed-size array creation 'new Type[x]'
		reader.consume(); // consume '['
		syntax->set_array_size(read_expression(reader, syntax, 0));
		expect(reader, TokenType::CloseSquare, L"Expected ']'");
	}
	else
	{
		syntax->set_arguments(read_arguments_list(reader, syntax));
	}

	return syntax;
}

LambdaExpressionSyntax* SourceParser::read_lambda_expression(SourceProvider& reader, SyntaxNode* parent)
{
	gmt::Arena& arena = m_syntaxTree.get_arena();
	auto syntax = arena.emplace_obj<LambdaExpressionSyntax>(parent);

	syntax->set_parameters(read_lambda_parameters(reader, syntax));

	if (reader.can_consume() && reader.current().get_type() == TokenType::LambdaOperator)
	{
		syntax->set_body(read_arrow_clause(reader, syntax));
	}
	else if (reader.can_consume() && reader.current().get_type() == TokenType::OpenBrace)
	{
		syntax->set_body(read_statements_block(reader, syntax));
	}
	else
	{
		m_diagnostics.report_error(reader.current(), L"Expected '=>' or '{' after lambda parameters");
	}

	return syntax;
}

ExpressionSyntax* SourceParser::read_linked_expression(SourceProvider& reader, SyntaxNode* parent, ExpressionSyntax* previous)
{
	if (previous == nullptr)
		return nullptr;

	gmt::Arena& arena = m_syntaxTree.get_arena();
	ExpressionSyntax* expression = previous;

	int chainLength = 0;
	while (reader.can_consume())
	{
		if (++chainLength > max_expression_chain)
		{
			m_diagnostics.report_error(reader.current(), L"Expression is too long");
			return expression;
		}

		switch (reader.current().get_type())
		{
			case TokenType::NamespaceQualifier: // '::' used where '.' member access is expected
			case TokenType::Delimeter: // member access '.'
			{
				SyntaxToken delimeter = reader.current();
				const bool isNamespaceQualifier = delimeter.get_type() == TokenType::NamespaceQualifier;
				if (isNamespaceQualifier)
					m_diagnostics.report_error(delimeter, L"Cannot use '::' for member access; use '.' instead ('::' is only for namespace qualification)");

				reader.consume();

				if (!reader.can_consume())
				{
					m_diagnostics.report_error(delimeter, isNamespaceQualifier ? L"Expected member name after '::'" : L"Expected member name after '.'");
					return expression;
				}

				SyntaxToken memberName = reader.current();
				TokenType memberNameType = memberName.get_type();
				if (!is_identifier_like(memberNameType))
				{
					m_diagnostics.report_error(memberName, isNamespaceQualifier ? L"Expected member name after '::'" : L"Expected member name after '.'");
					return expression;
				}

				reader.consume();

				if (reader.can_consume() && reader.current().get_type() == TokenType::LessOperator && scan_generic_invokation(reader))
				{
					// 'a.b<T>(...)' - explicit type arguments on the invocation
					TypeArgumentsListSyntax* typeArguments = read_type_arguments_list(reader, parent);
					expression = read_invokation_expression(reader, parent, expression, memberName, delimeter, typeArguments);
					break;
				}

				if (reader.can_consume() && reader.current().get_type() == TokenType::OpenCurl)
				{
					// 'a.b(...)' - the invocation absorbs the member name
					expression = read_invokation_expression(reader, parent, expression, memberName, delimeter);
				}
				else
				{
					auto memberAccess = arena.emplace_obj<MemberAccessExpressionSyntax>(parent);
					memberAccess->set_previous(expression);
					memberAccess->set_delimeter_token(delimeter);
					memberAccess->set_identifier(memberName);
					expression = memberAccess;
				}

				break;
			}

			case TokenType::OpenCurl: // invocation 'f(...)' or on a call result 'g()(...)'
			{
				SyntaxToken identifier(TokenType::Identifier, L"", TextLocation(), true);
				ExpressionSyntax* receiver = expression;
				TypeArgumentsListSyntax* typeArguments = nullptr;

				ExpressionSyntax* raw = expression;
				if (raw->get_kind() == SyntaxKind::IdentifierNameType)
				{
					identifier = static_cast<IdentifierNameTypeSyntax*>(raw)->get_identifier();
					receiver = nullptr;
				}
				else if (raw->get_kind() == SyntaxKind::QualifiedNameType)
				{
					identifier = static_cast<QualifiedNameTypeSyntax*>(raw)->get_identifier();
				}
				else if (raw->get_kind() == SyntaxKind::GenericType)
				{
					// 'foo<T>(...)' / 'ns::foo<T>(...)' - the operand scanned as a
					// generic type; reinterpret it as an invocation with explicit
					// type arguments
					GenericTypeSyntax* generic = static_cast<GenericTypeSyntax*>(raw);
					typeArguments = const_cast<TypeArgumentsListSyntax*>(generic->get_type_arguments());

					const TypeSyntax* underlaying = generic->get_underlaying_type();
					if (underlaying->get_kind() == SyntaxKind::IdentifierNameType)
					{
						identifier = static_cast<const IdentifierNameTypeSyntax*>(underlaying)->get_identifier();
						receiver = nullptr;
					}
					else if (underlaying->get_kind() == SyntaxKind::QualifiedNameType)
					{
						identifier = static_cast<const QualifiedNameTypeSyntax*>(underlaying)->get_identifier();
						receiver = reinterpret_cast<ExpressionSyntax*>(const_cast<TypeSyntax*>(generic->get_underlaying_type()));
					}
				}

				expression = read_invokation_expression(reader, parent, receiver, identifier, SyntaxToken(), typeArguments);
				break;
			}

			case TokenType::OpenSquare: // indexer access 'a[i]'
			{
				auto indexator = arena.emplace_obj<IndexatorExpressionSyntax>(parent);
				indexator->set_previous(expression);
				indexator->set_delimeter_token(reader.current());
				indexator->set_arguments(read_indexer_arguments_list(reader, indexator));
				
				expression = indexator;
				break;
			}

			case TokenType::IncrementOperator:
			case TokenType::DecrementOperator: // postfix 'a++' / 'a--'
			{
				auto unary = arena.emplace_obj<UnaryExpressionSyntax>(parent);
				unary->set_operand(expression);
				unary->set_operator_token(reader.current());
				unary->set_is_postfix(true);

				expression = unary;
				reader.consume();
				break;
			}

			default:
				return expression;
		}
	}

	return expression;
}

ArgumentsListSyntax* SourceParser::read_indexer_arguments_list(SourceProvider& reader, SyntaxNode* parent)
{
	RecoveryContext::Guard parseContext(*this, SyntaxKind::ArgumentsList);
	gmt::Arena& arena = m_syntaxTree.get_arena();
	auto syntax = arena.emplace_obj<ArgumentsListSyntax>(parent);
	syntax->set_open_token(expect(reader, TokenType::OpenSquare, L"Expected '[' token"));

	gmt::inline_ref_vector<ArgumentSyntax, 4> arguments{};

	if (reader.can_consume() && reader.current().get_type() == TokenType::CloseSquare)
	{
		syntax->set_close_token(reader.current());
		reader.consume();
	}
	else
	{
		while (reader.can_consume())
		{
			ArgumentSyntax* argument = read_argument(reader, syntax);
			if (argument != nullptr)
				arguments.push_back(argument);

			if (!try_match(reader, { TokenType::Comma, TokenType::CloseSquare }, L"Expected ',' or ']'", 3))
				break;

			SyntaxToken separatorToken = reader.current();
			reader.consume();

			if (separatorToken.get_type() == TokenType::CloseSquare)
			{
				syntax->set_close_token(separatorToken);
				break;
			}
		}
	}

	syntax->set_arguments(arguments.commit_array(arena));
	return syntax;
}

AttributeSyntax* SourceParser::read_attribute(SourceProvider& reader, SyntaxNode* parent)
{
	gmt::Arena& arena = m_syntaxTree.get_arena();
	auto syntax = arena.emplace_obj<AttributeSyntax>(parent);
	syntax->set_open_bracket(expect(reader, TokenType::OpenSquare, L"Expected '['"));
	syntax->set_name(expect(reader, TokenType::Identifier, L"Expected attribute name"));

	if (reader.can_consume() && reader.current().get_type() == TokenType::OpenCurl)
	{
		syntax->set_open_curl(reader.current());
		reader.consume(); // consume '('

		alignas(SyntaxToken) std::byte inlineArguments[2 * sizeof(SyntaxToken)];
		std::pmr::monotonic_buffer_resource argumentsPool(inlineArguments, sizeof(inlineArguments));
		std::pmr::vector<SyntaxToken> arguments(&argumentsPool);

		while (reader.can_consume() && reader.current().get_type() != TokenType::CloseCurl)
		{
			SyntaxToken argument = reader.current();
			if (argument.get_type() == TokenType::StringLiteral)
			{
				arguments.push_back(argument);
				reader.consume();
			}
			else
			{
				m_diagnostics.report_error(argument, L"Expected string literal in attribute arguments");
				reader.consume();
			}

			if (reader.current().get_type() == TokenType::Comma)
			{
				reader.consume(); // consume ','
			}
			else if (reader.current().get_type() != TokenType::CloseCurl)
			{
				m_diagnostics.report_error(reader.current(), L"Expected ',' or ')' in attribute arguments");
				break;
			}
		}

		syntax->set_close_curl(expect(reader, TokenType::CloseCurl, L"Expected ')'"));
		syntax->set_arguments(detail::commit_array(arena, arguments));
	}

	syntax->set_close_bracket(expect(reader, TokenType::CloseSquare, L"Expected ']'"));
	return syntax;
}

AttributesListSyntax* SourceParser::read_attributes_list(SourceProvider& reader, SyntaxNode* parent)
{
	if (!reader.can_consume() || reader.current().get_type() != TokenType::OpenSquare)
		return nullptr;

	gmt::Arena& arena = m_syntaxTree.get_arena();
	auto syntax = arena.emplace_obj<AttributesListSyntax>(parent);

	gmt::inline_ref_vector<AttributeSyntax, 5> attributes{};
	while (reader.can_consume() && reader.current().get_type() == TokenType::OpenSquare)
		attributes.push_back(read_attribute(reader, syntax));

	syntax->set_attributes(attributes.commit_array(arena));
	return syntax;
}

static std::pair<int, uint32_t> get_modifier_meta(TokenType type) noexcept
{
	switch (type)
	{
		case TokenType::PublicKeyword:    return { 1, 1u << 0 };
		case TokenType::PrivateKeyword:   return { 1, 1u << 1 };
		case TokenType::ProtectedKeyword: return { 1, 1u << 2 };
		case TokenType::InternalKeyword:  return { 1, 1u << 3 };
		case TokenType::StaticKeyword:    return { 2, 1u << 4 };
		case TokenType::AsyncKeyword:     return { 3, 1u << 5 };
		case TokenType::WeakKeyword:      return { 4, 1u << 6 };
		default:                          return { 0, 0 };
	}
};

void SourceParser::read_member_modifiers(SourceProvider& reader, std::pmr::vector<SyntaxToken>& modifiers)
{
	// expected order: access -> static -> async/extern
	uint32_t seenMask = 0;
	int currentGroupOrder = 0;

	while (reader.can_consume())
	{
		SyntaxToken current = reader.current();
		const auto [groupOrder, maskBit] = get_modifier_meta(current.get_type());

		if (groupOrder == 0)
			break;

		reader.consume();
		if (seenMask & maskBit)
		{
			m_diagnostics.report_error(current, L"Duplicate modifier");
			continue;
		}

		seenMask |= maskBit;
		if (groupOrder < currentGroupOrder)
		{
			m_diagnostics.report_error(current, L"Modifier out of order");
			continue;
		}

		currentGroupOrder = groupOrder;
		modifiers.push_back(current);
	}
}