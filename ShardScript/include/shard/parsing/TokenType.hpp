#pragma once

namespace shard
{
	enum class TokenType
	{
		// Generic
		Unknown,
		EndOfFile,   // End of file
		Trivia,      // any non-visible
		NewKeyword,  // new keyword
		DropKeyword, // drop
		Identifier,	 // member name

		// Generic operators
		AssignOperator,			// =
		DeclareAssignOperator,	// :=
		ArrowOperator,			// ->
		LambdaOperator,			// =>
		NullCoalescingOperator, // ??
		RangeOperator,          // ..
		RangeInclusiveOperator, // ..&

		// Binary arithmetic operators
		AddOperator,		  // +
		SubOperator,		  // -
		MultOperator,		  // *
		DivOperator,		  // /
		ModOperator,		  // %
		PowOperator,	      // ^

		// Assigning binary arithmetic operator
		AddAssignOperator,    // +=
		SubAssignOperator,    // -=
		MultAssignOperator,   // *=
		DivAssignOperator,    // /=
		ModAssignOperator,    // %=
		PowAssignOperator,    // ^=

		// Unary arithmetic operators
		IncrementOperator,   // ++
		DecrementOperator,   // --

		// Binary bitwise operators
		OrOperator,				// or
		AndOperator,			// and
		PipeOperator,			// |
		AmpersandOperator,		// &
		RightShiftOperator,		// >>
		LeftShiftOperator,		// <<

		// Assigning binary bitwise operators
		//OrAssignOperator,			// |=
		//AndAssignOperator,		// &=
		//RightShiftAssignOperator,	// >>=
		//LeftShiftAssignOperator,	// <<=

		// Binary boolean-returning operators
		EqualsOperator,		     // ==
		NotEqualsOperator,	     // !=
		GreaterOperator,		 // >
		GreaterOrEqualsOperator, // >=
		LessOperator,		     // <
		LessOrEqualsOperator,    // <=

		// Type testing operators
		IsOperator,			     // is
		AsOperator,			     // as

		// Unary boolean operators
		NotOperator,         // !

		// Literals
		NullLiteral,          // 'null'
		CharLiteral,		  // single character in ''
		StringLiteral,		  // string in ""
		BooleanLiteral,		  // 'true' or 'false'
		NumberLiteral,	      // number value
		FloatLiteral,		  // floating point number value
		ByteLiteral,		  // unsigned byte 0-255

		// Punctuation
		Colon,				  // :
		NamespaceQualifier,   // ::
		Semicolon,			  // ;
		OpenBrace,			  // {
		CloseBrace,  		  // }
		OpenCurl,			  // (
		CloseCurl,			  // )
		OpenSquare,			  // [
		CloseSquare,		  // ]
		Delimeter,			  // .
		Comma,				  // ,
		Question,			  // ?

		// Member modifier keywords
		PublicKeyword,		  // public
		PrivateKeyword,		  // private
		ProtectedKeyword,	  // protected
		InternalKeyword,	  // internal
		StaticKeyword,		  // static
		AsyncKeyword,		  // async
		WeakKeyword,	      // weak

		// Property accessor keywords
		GetKeyword,			  // get
		SetKeyword,			  // set
		FieldKeyword,		  // field
		IndexerKeyword,		  // indexer

		// Instance reference keywords
		ThisKeyword,		  // this
		SelfKeyword,		  // self

		// Built-in type keywords
		VoidKeyword,		  // void
		VarKeyword,			  // var
		IntegerKeyword,		  // int
		FloatKeyword,		  // double
		ShortKeyword,		  // short
		FlagsKeyword,		  // flags
		ByteKeyword,		  // byte
		NativeIntegerKeyword, // nint
		CharKeyword,		  // char
		StringKeyword,		  // string
		BooleanKeyword,		  // bool
		DelegateKeyword,	  // delegate
		LambdaKeyword,		  // lambda

		// Directive declaration keywords
		UsingKeyword,		  // using
		FromKeyword,		  // from
		ImportKeyword,		  // import
		ConstKeyword,         // const
		ValueKeyword,         // value

		// Type declaration keywords
		MethodKeyword,		  // method
		ClassKeyword,		  // class
		StructKeyword,		  // struct
		InterfaceKeyword,	  // interface
		NamespaceKeyword,	  // namespace
		FunctionKeyword,      // func
		InitKeyword,          // init
		OperatorKeyword,      // operator
		EnumKeyword,          // enum

		// Loops keywords
		ForKeyword,			// for
		WhileKeyword,		// while
		UntilKeyword,		// until
		DoKeyword,			// do
		ForeachKeyword,		// foreach
		InKeyword,          // in

		// Conditional clause keywords
		IfKeyword,			// if
		UnlessKeyword,		// unless
		ElseKeyword,		// else
		SwitchKeyword,		// switch
		CaseKeyword,		// case
		DefaultKeyword,		// default

		// Functional keywords
		ReturnKeyword,		  // return
		ThrowKeyword,		  // throw
		BreakKeyword,		  // break
		ContinueKeyword,	  // continue
		TryKeyword,           // try
		CatchKeyword,         // catch
		DeferKeyword,         // defer
		WhereKeyword,         // where
		AwaitKeyword,         // await

		// Other
		FakeSemicolon,  // U+037E
	};
}
