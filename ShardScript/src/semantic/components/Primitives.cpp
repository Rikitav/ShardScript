#include <shard/semantic/SymbolTable.hpp>

using namespace shard;

void SymbolTable::resolve_primitives()
{
	m_void = m_arena.emplace_obj<StructSymbol>(L"void", SyntaxKind::StructDeclaration, m_rootNamespace);
	m_boolean = m_arena.emplace_obj<StructSymbol>(L"bool", SyntaxKind::StructDeclaration, m_rootNamespace);
	m_integer = m_arena.emplace_obj<StructSymbol>(L"int", SyntaxKind::StructDeclaration, m_rootNamespace);
	m_float = m_arena.emplace_obj<StructSymbol>(L"float", SyntaxKind::StructDeclaration, m_rootNamespace);
	m_char = m_arena.emplace_obj<StructSymbol>(L"char", SyntaxKind::StructDeclaration, m_rootNamespace);
	m_string = m_arena.emplace_obj<StructSymbol>(L"string", SyntaxKind::StructDeclaration, m_rootNamespace);
	m_array = m_arena.emplace_obj<StructSymbol>(L"Array", SyntaxKind::StructDeclaration, m_rootNamespace);
	m_nativeInteger = m_arena.emplace_obj<StructSymbol>(L"nint", SyntaxKind::StructDeclaration, m_rootNamespace);
	m_byte = m_arena.emplace_obj<StructSymbol>(L"byte", SyntaxKind::StructDeclaration, m_rootNamespace);
	m_null = m_arena.emplace_obj<StructSymbol>(L"null", SyntaxKind::StructDeclaration, m_rootNamespace);
}
