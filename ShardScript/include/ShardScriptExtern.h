#pragma once

// ============================================================================
// ShardScript flat C API - C dialect
// ============================================================================
// Generated bindings for every public C++ entity in the ShardScript headers.
// Every entry point uses C linkage, validates its arguments and shields the
// ABI boundary from C++ exceptions.
// ============================================================================

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <wchar.h>

#ifndef SHARD_API
	#if defined(SHARDSCRIPT_STATIC)
		#define SHARD_API
	#elif defined(_WIN32) || defined(__CYGWIN__)
		#ifdef SHARD_API_EXPORT
			#define SHARD_API __declspec(dllexport)
		#else
			#define SHARD_API __declspec(dllimport)
		#endif
	#elif defined(__GNUC__)
		#define SHARD_API __attribute__((visibility("default")))
	#else
		#define SHARD_API
	#endif
#endif

#ifdef __cplusplus
extern "C"
{
#endif
	// ========================================================================
	// Status codes
	// ========================================================================
	// Anonymous on purpose: these status codes project no C++ enum, so the
	// enumerators are spelled SHARD_STATUS_* rather than being derived from a tag.
	typedef enum
	{
		SHARD_STATUS_OK                        = 0,
		SHARD_STATUS_ERROR_INVALID_ARGUMENT    = 1,
		SHARD_STATUS_ERROR_NULL_POINTER        = 2,
		SHARD_STATUS_ERROR_OUT_OF_MEMORY       = 3,
		SHARD_STATUS_ERROR_INDEX_OUT_OF_BOUNDS = 4,
		SHARD_STATUS_ERROR_TYPE_MISMATCH       = 5,
		SHARD_STATUS_ERROR_EXECUTION_FAILED    = 6,
		SHARD_STATUS_ERROR_UNHANDLED_EXCEPTION = 7,
		SHARD_STATUS_ERROR_LENGTH_EXCEEDED     = 8,
		SHARD_STATUS_ERROR_SYMBOL_NOT_FOUND    = 9,
		SHARD_STATUS_ERROR_UNSUPPORTED         = 10,
		SHARD_STATUS_ERROR_DELETED_OPERATION   = 11
	} shard_status_t;

	// ========================================================================
	// Enumerations
	// ========================================================================
	typedef enum shard_SyntaxKind
	{
		shard_SyntaxKind_Unknown = 0,
		shard_SyntaxKind_CompilationUnit = 1,
		shard_SyntaxKind_UsingDirective = 2,
		shard_SyntaxKind_NamespaceDirective = 3,
		shard_SyntaxKind_StructDeclaration = 4,
		shard_SyntaxKind_InterfaceDeclaration = 5,
		shard_SyntaxKind_DelegateDeclaration = 6,
		shard_SyntaxKind_EnumDeclaration = 7,
		shard_SyntaxKind_EnumFieldDeclaration = 8,
		shard_SyntaxKind_FieldDeclaration = 9,
		shard_SyntaxKind_FunctionDeclaration = 10,
		shard_SyntaxKind_OperatorDeclaration = 11,
		shard_SyntaxKind_ConstructorDeclaration = 12,
		shard_SyntaxKind_PropertyDeclaration = 13,
		shard_SyntaxKind_AccessorDeclaration = 14,
		shard_SyntaxKind_IndexatorDeclaration = 15,
		shard_SyntaxKind_Parameter = 16,
		shard_SyntaxKind_ParametersList = 17,
		shard_SyntaxKind_TypeParameter = 18,
		shard_SyntaxKind_Argument = 19,
		shard_SyntaxKind_ArgumentsList = 20,
		shard_SyntaxKind_TypeArgumentsList = 21,
		shard_SyntaxKind_TypeParametersList = 22,
		shard_SyntaxKind_BaseTypesList = 23,
		shard_SyntaxKind_StatementsBlock = 24,
		shard_SyntaxKind_ArrowClause = 25,
		shard_SyntaxKind_WhereClause = 26,
		shard_SyntaxKind_WhereClausesList = 27,
		shard_SyntaxKind_ExpressionStatement = 28,
		shard_SyntaxKind_VariableStatement = 29,
		shard_SyntaxKind_ForStatement = 30,
		shard_SyntaxKind_ForEachStatement = 31,
		shard_SyntaxKind_ForInStatement = 32,
		shard_SyntaxKind_WhileStatement = 33,
		shard_SyntaxKind_UntilStatement = 34,
		shard_SyntaxKind_ThrowStatement = 35,
		shard_SyntaxKind_BreakStatement = 36,
		shard_SyntaxKind_ContinueStatement = 37,
		shard_SyntaxKind_ReturnStatement = 38,
		shard_SyntaxKind_IfStatement = 39,
		shard_SyntaxKind_UnlessStatement = 40,
		shard_SyntaxKind_ElseStatement = 41,
		shard_SyntaxKind_TryStatement = 42,
		shard_SyntaxKind_CatchClause = 43,
		shard_SyntaxKind_DeferStatement = 44,
		shard_SyntaxKind_DeferBlock = 45,
		shard_SyntaxKind_DeferVariable = 46,
		shard_SyntaxKind_SwitchStatement = 47,
		shard_SyntaxKind_SwitchCaseClause = 48,
		shard_SyntaxKind_ObjectExpression = 49,
		shard_SyntaxKind_LiteralExpression = 50,
		shard_SyntaxKind_DefaultExpression = 51,
		shard_SyntaxKind_BinaryExpression = 52,
		shard_SyntaxKind_UnaryExpression = 53,
		shard_SyntaxKind_TernaryExpression = 54,
		shard_SyntaxKind_CollectionExpression = 55,
		shard_SyntaxKind_RangeExpression = 56,
		shard_SyntaxKind_IfExpression = 57,
		shard_SyntaxKind_SwitchExpression = 58,
		shard_SyntaxKind_PostfixIfExpression = 59,
		shard_SyntaxKind_CastExpression = 60,
		shard_SyntaxKind_IsExpression = 61,
		shard_SyntaxKind_LinkedExpression = 62,
		shard_SyntaxKind_MemberAccessExpression = 63,
		shard_SyntaxKind_AwaitExpression = 64,
		shard_SyntaxKind_InvokationExpression = 65,
		shard_SyntaxKind_IndexatorExpression = 66,
		shard_SyntaxKind_LambdaExpression = 67,
		shard_SyntaxKind_TypeExpression = 68,
		shard_SyntaxKind_Attribute = 69,
		shard_SyntaxKind_AttributesList = 70,
		shard_SyntaxKind_PredefinedType = 71,
		shard_SyntaxKind_IdentifierNameType = 72,
		shard_SyntaxKind_QualifiedNameType = 73,
		shard_SyntaxKind_ArrayType = 74,
		shard_SyntaxKind_NullableType = 75,
		shard_SyntaxKind_GenericType = 76,
		shard_SyntaxKind_DelegateType = 77
	} shard_SyntaxKind_t;

	typedef enum shard_TokenType
	{
		shard_TokenType_Unknown = 0,
		shard_TokenType_EndOfFile = 1,
		shard_TokenType_Trivia = 2,
		shard_TokenType_NewKeyword = 3,
		shard_TokenType_DropKeyword = 4,
		shard_TokenType_Identifier = 5,
		shard_TokenType_AssignOperator = 6,
		shard_TokenType_DeclareAssignOperator = 7,
		shard_TokenType_ArrowOperator = 8,
		shard_TokenType_LambdaOperator = 9,
		shard_TokenType_NullCoalescingOperator = 10,
		shard_TokenType_RangeOperator = 11,
		shard_TokenType_RangeInclusiveOperator = 12,
		shard_TokenType_AddOperator = 13,
		shard_TokenType_SubOperator = 14,
		shard_TokenType_MultOperator = 15,
		shard_TokenType_DivOperator = 16,
		shard_TokenType_ModOperator = 17,
		shard_TokenType_PowOperator = 18,
		shard_TokenType_AddAssignOperator = 19,
		shard_TokenType_SubAssignOperator = 20,
		shard_TokenType_MultAssignOperator = 21,
		shard_TokenType_DivAssignOperator = 22,
		shard_TokenType_ModAssignOperator = 23,
		shard_TokenType_PowAssignOperator = 24,
		shard_TokenType_IncrementOperator = 25,
		shard_TokenType_DecrementOperator = 26,
		shard_TokenType_OrOperator = 27,
		shard_TokenType_AndOperator = 28,
		shard_TokenType_PipeOperator = 29,
		shard_TokenType_AmpersandOperator = 30,
		shard_TokenType_RightShiftOperator = 31,
		shard_TokenType_LeftShiftOperator = 32,
		shard_TokenType_EqualsOperator = 33,
		shard_TokenType_NotEqualsOperator = 34,
		shard_TokenType_GreaterOperator = 35,
		shard_TokenType_GreaterOrEqualsOperator = 36,
		shard_TokenType_LessOperator = 37,
		shard_TokenType_LessOrEqualsOperator = 38,
		shard_TokenType_IsOperator = 39,
		shard_TokenType_AsOperator = 40,
		shard_TokenType_NotOperator = 41,
		shard_TokenType_NullLiteral = 42,
		shard_TokenType_CharLiteral = 43,
		shard_TokenType_StringLiteral = 44,
		shard_TokenType_BooleanLiteral = 45,
		shard_TokenType_NumberLiteral = 46,
		shard_TokenType_FloatLiteral = 47,
		shard_TokenType_ByteLiteral = 48,
		shard_TokenType_Colon = 49,
		shard_TokenType_NamespaceQualifier = 50,
		shard_TokenType_Semicolon = 51,
		shard_TokenType_OpenBrace = 52,
		shard_TokenType_CloseBrace = 53,
		shard_TokenType_OpenCurl = 54,
		shard_TokenType_CloseCurl = 55,
		shard_TokenType_OpenSquare = 56,
		shard_TokenType_CloseSquare = 57,
		shard_TokenType_Delimeter = 58,
		shard_TokenType_Comma = 59,
		shard_TokenType_Question = 60,
		shard_TokenType_PublicKeyword = 61,
		shard_TokenType_PrivateKeyword = 62,
		shard_TokenType_ProtectedKeyword = 63,
		shard_TokenType_InternalKeyword = 64,
		shard_TokenType_StaticKeyword = 65,
		shard_TokenType_AsyncKeyword = 66,
		shard_TokenType_WeakKeyword = 67,
		shard_TokenType_GetKeyword = 68,
		shard_TokenType_SetKeyword = 69,
		shard_TokenType_FieldKeyword = 70,
		shard_TokenType_IndexerKeyword = 71,
		shard_TokenType_ThisKeyword = 72,
		shard_TokenType_SelfKeyword = 73,
		shard_TokenType_VoidKeyword = 74,
		shard_TokenType_VarKeyword = 75,
		shard_TokenType_IntegerKeyword = 76,
		shard_TokenType_FloatKeyword = 77,
		shard_TokenType_ShortKeyword = 78,
		shard_TokenType_FlagsKeyword = 79,
		shard_TokenType_ByteKeyword = 80,
		shard_TokenType_NativeIntegerKeyword = 81,
		shard_TokenType_CharKeyword = 82,
		shard_TokenType_StringKeyword = 83,
		shard_TokenType_BooleanKeyword = 84,
		shard_TokenType_DelegateKeyword = 85,
		shard_TokenType_LambdaKeyword = 86,
		shard_TokenType_UsingKeyword = 87,
		shard_TokenType_FromKeyword = 88,
		shard_TokenType_ImportKeyword = 89,
		shard_TokenType_ConstKeyword = 90,
		shard_TokenType_ValueKeyword = 91,
		shard_TokenType_MethodKeyword = 92,
		shard_TokenType_ClassKeyword = 93,
		shard_TokenType_StructKeyword = 94,
		shard_TokenType_InterfaceKeyword = 95,
		shard_TokenType_NamespaceKeyword = 96,
		shard_TokenType_FunctionKeyword = 97,
		shard_TokenType_InitKeyword = 98,
		shard_TokenType_OperatorKeyword = 99,
		shard_TokenType_EnumKeyword = 100,
		shard_TokenType_ForKeyword = 101,
		shard_TokenType_WhileKeyword = 102,
		shard_TokenType_UntilKeyword = 103,
		shard_TokenType_DoKeyword = 104,
		shard_TokenType_ForeachKeyword = 105,
		shard_TokenType_InKeyword = 106,
		shard_TokenType_IfKeyword = 107,
		shard_TokenType_UnlessKeyword = 108,
		shard_TokenType_ElseKeyword = 109,
		shard_TokenType_SwitchKeyword = 110,
		shard_TokenType_CaseKeyword = 111,
		shard_TokenType_DefaultKeyword = 112,
		shard_TokenType_ReturnKeyword = 113,
		shard_TokenType_ThrowKeyword = 114,
		shard_TokenType_BreakKeyword = 115,
		shard_TokenType_ContinueKeyword = 116,
		shard_TokenType_TryKeyword = 117,
		shard_TokenType_CatchKeyword = 118,
		shard_TokenType_DeferKeyword = 119,
		shard_TokenType_WhereKeyword = 120,
		shard_TokenType_AwaitKeyword = 121,
		shard_TokenType_FakeSemicolon = 122
	} shard_TokenType_t;

	typedef enum shard_DiagnosticSeverity
	{
		shard_DiagnosticSeverity_Info = 0,
		shard_DiagnosticSeverity_Warning = 1,
		shard_DiagnosticSeverity_Error = 2
	} shard_DiagnosticSeverity_t;

	typedef enum shard_StandardTypes
	{
		shard_StandardTypes_IAsyncState = 0,
		shard_StandardTypes_IAsyncState_MoveNext = 1,
		shard_StandardTypes_IAwaitable = 2,
		shard_StandardTypes_IAwaitable_GetAwaiter = 3,
		shard_StandardTypes_IAwaiter = 4,
		shard_StandardTypes_IAwaiter_IsCompleted = 5,
		shard_StandardTypes_IAwaiter_OnCompleted = 6,
		shard_StandardTypes_IAwaiter_GetResult = 7,
		shard_StandardTypes_Task = 8,
		shard_StandardTypes_Task_T = 9,
		shard_StandardTypes_Task_StateField = 10,
		shard_StandardTypes_TaskT_StateField = 11,
		shard_StandardTypes_Task_Delay = 12,
		shard_StandardTypes_Task_ContinueWith = 13,
		shard_StandardTypes_TaskT_ContinueWith = 14,
		shard_StandardTypes_TaskState = 15,
		shard_StandardTypes_TaskState_T = 16,
		shard_StandardTypes_TaskState_StatusField = 17,
		shard_StandardTypes_TaskState_ExceptionField = 18,
		shard_StandardTypes_TaskState_ResultField = 19,
		shard_StandardTypes_TaskCompletionSource_T = 20,
		shard_StandardTypes_TaskCompletionSource_StateField = 21,
		shard_StandardTypes_TaskCompletionSource_Constructor = 22,
		shard_StandardTypes_TaskCompletionSource_SetResult = 23,
		shard_StandardTypes_TaskCompletionSource_SetException = 24,
		shard_StandardTypes_TaskCompletionSource_Task_get = 25,
		shard_StandardTypes_AsyncAction = 26,
		shard_StandardTypes_Task_ContinuationField = 27,
		shard_StandardTypes_Task_ExceptionField = 28,
		shard_StandardTypes_Task_MoveNext = 29,
		shard_StandardTypes_Task_IsCompleted = 30,
		shard_StandardTypes_Task_GetAwaiter = 31,
		shard_StandardTypes_Task_GetResult = 32,
		shard_StandardTypes_Task_OnCompleted = 33,
		shard_StandardTypes_Task_Complete = 34,
		shard_StandardTypes_Task_SetException = 35,
		shard_StandardTypes_Task_InternalRoot = 36,
		shard_StandardTypes_Task_Shoot = 37,
		shard_StandardTypes_Task_ShootGeneric = 38,
		shard_StandardTypes_Task_Wait = 39,
		shard_StandardTypes_ValueTask = 40,
		shard_StandardTypes_ValueTask_T = 41,
		shard_StandardTypes_ValueTask_StateField = 42,
		shard_StandardTypes_ValueTask_ResultField = 43,
		shard_StandardTypes_ValueTask_ContinuationField = 44,
		shard_StandardTypes_ValueTask_ExceptionField = 45,
		shard_StandardTypes_ValueTask_IsCompleted_get = 46,
		shard_StandardTypes_ValueTask_Result_get = 47,
		shard_StandardTypes_ValueTask_MoveNext = 48,
		shard_StandardTypes_ValueTask_GetAwaiter = 49,
		shard_StandardTypes_ValueTask_GetResult = 50,
		shard_StandardTypes_ValueTask_OnCompleted = 51,
		shard_StandardTypes_ValueTask_InternalRoot = 52,
		shard_StandardTypes_ValueTask_FromResult = 53,
		shard_StandardTypes_ValueTask_SetResult = 54,
		shard_StandardTypes_ValueTask_SetException = 55,
		shard_StandardTypes_ValueTask_Shoot = 56,
		shard_StandardTypes_Wait_Task = 57,
		shard_StandardTypes_Wait_ValueTask = 58,
		shard_StandardTypes_IThrowable = 59,
		shard_StandardTypes_IThrowable_getMessage = 60,
		shard_StandardTypes_IThrowable_getStackTrace = 61,
		shard_StandardTypes_IThrowable_setStackTrace = 62,
		shard_StandardTypes_IDisposable = 63,
		shard_StandardTypes_IDisposable_Dispose = 64,
		shard_StandardTypes_IPrintable = 65,
		shard_StandardTypes_IPrintable_ToString = 66,
		shard_StandardTypes_IEnumerable = 67,
		shard_StandardTypes_IEnumerable_GetEnumerator = 68,
		shard_StandardTypes_IEnumerator = 69,
		shard_StandardTypes_IEnumerator_MoveNext = 70,
		shard_StandardTypes_IEnumerator_Current_get = 71,
		shard_StandardTypes_IIndexable = 72,
		shard_StandardTypes_IHashable = 73,
		shard_StandardTypes_IHashable_GetHashCode = 74,
		shard_StandardTypes_IComparable = 75,
		shard_StandardTypes_IComparable_CompareTo = 76,
		shard_StandardTypes_ArrayEnumerator = 77,
		shard_StandardTypes_ArrayEnumerator_T = 78,
		shard_StandardTypes_ArrayEnumerator_SourceField = 79,
		shard_StandardTypes_ArrayEnumerator_IndexField = 80,
		shard_StandardTypes_ArrayEnumerator_LengthField = 81,
		shard_StandardTypes_RangeEnumerable = 82,
		shard_StandardTypes_RangeEnumerable_FromField = 83,
		shard_StandardTypes_RangeEnumerable_ToField = 84,
		shard_StandardTypes_RangeEnumerable_CurrentField = 85,
		shard_StandardTypes_RangeEnumerable_MoveNext = 86,
		shard_StandardTypes_RangeEnumerable_Current_get = 87,
		shard_StandardTypes_Runtime = 88,
		shard_StandardTypes_Runtime_CaptureStackTrace = 89,
		shard_StandardTypes_RuntimeException = 90,
		shard_StandardTypes_RuntimeException_MessageField = 91,
		shard_StandardTypes_RuntimeException_StackTraceField = 92,
		shard_StandardTypes_UndefinedBehaviour = 93,
		shard_StandardTypes_UndefinedBehaviour_MessageField = 94,
		shard_StandardTypes_UndefinedBehaviour_StackTraceField = 95,
		shard_StandardTypes_NativeContinuation = 96,
		shard_StandardTypes_NativeContinuation_MoveNext = 97,
		shard_StandardTypes_Count = 98
	} shard_StandardTypes_t;

	typedef enum shard_EscapeContract
	{
		shard_EscapeContract_BORROWED_REFERENCE = 0,
		shard_EscapeContract_INSTANCE_BOUNDED = 1,
		shard_EscapeContract_GLOBAL = 2
	} shard_EscapeContract_t;

	typedef enum shard_SymbolAccesibility
	{
		shard_SymbolAccesibility_Private = 0,
		shard_SymbolAccesibility_Public = 1
	} shard_SymbolAccesibility_t;

	typedef enum shard_SymbolLinking
	{
		shard_SymbolLinking_Static = 0,
		shard_SymbolLinking_Instance = 1
	} shard_SymbolLinking_t;

	typedef enum shard_CallingConvention
	{
		shard_CallingConvention_None = 0,
		shard_CallingConvention_Managed = 1,
		shard_CallingConvention_NativeSync = 2,
		shard_CallingConvention_NativeAsync = 3
	} shard_CallingConvention_t;

	typedef enum shard_NullableConversionKind
	{
		shard_NullableConversionKind_NONE = 0,
		shard_NullableConversionKind_WRAP = 1,
		shard_NullableConversionKind_DEFAULT = 2,
		shard_NullableConversionKind_UNWRAP = 3
	} shard_NullableConversionKind_t;

	typedef enum shard_PlacementVerdict
	{
		shard_PlacementVerdict_Stack = 0,
		shard_PlacementVerdict_ReturnSlot = 1,
		shard_PlacementVerdict_Heap = 2
	} shard_PlacementVerdict_t;

	typedef enum shard_TypeShape_ValueKind
	{
		shard_TypeShape_ValueKind_Unknown = 0,
		shard_TypeShape_ValueKind_Void = 1,
		shard_TypeShape_ValueKind_Boolean = 2,
		shard_TypeShape_ValueKind_Byte = 3,
		shard_TypeShape_ValueKind_Char = 4,
		shard_TypeShape_ValueKind_Integer = 5,
		shard_TypeShape_ValueKind_NativeInteger = 6,
		shard_TypeShape_ValueKind_Float = 7,
		shard_TypeShape_ValueKind_String = 8,
		shard_TypeShape_ValueKind_Enum = 9,
		shard_TypeShape_ValueKind_Array = 10,
		shard_TypeShape_ValueKind_Reference = 11
	} shard_TypeShape_ValueKind_t;

	typedef enum shard_TypeShape_ShapeFlag
	{
		shard_TypeShape_ShapeFlag_None = 0,
		shard_TypeShape_ShapeFlag_Reference = 1,
		shard_TypeShape_ShapeFlag_NullableElements = 2,
		shard_TypeShape_ShapeFlag_NativeLayout = 4
	} shard_TypeShape_ShapeFlag_t;

	typedef enum shard_FrameSlotFlag
	{
		shard_FrameSlotFlag_None = 0,
		shard_FrameSlotFlag_Nullable = 1,
		shard_FrameSlotFlag_Open = 2,
		shard_FrameSlotFlag_OwnsData = 4,
		shard_FrameSlotFlag_HeapCell = 8
	} shard_FrameSlotFlag_t;

	typedef enum shard_InterruptionReason
	{
		shard_InterruptionReason_None = 0,
		shard_InterruptionReason_ValueReturned = 1,
		shard_InterruptionReason_ExceptionRaised = 2,
		shard_InterruptionReason_Awaiting = 3
	} shard_InterruptionReason_t;

	typedef enum shard_TaskStatus
	{
		shard_TaskStatus_Pending = 0,
		shard_TaskStatus_Completed = 1,
		shard_TaskStatus_Faulted = 2
	} shard_TaskStatus_t;

	typedef enum shard_OpCode
	{
		shard_OpCode_NOP = 1,
		shard_OpCode_HALT = 2,
		shard_OpCode_POP = 3,
		shard_OpCode_LOADCONST_NULL = 4,
		shard_OpCode_LOADCONST_BOOLEAN = 5,
		shard_OpCode_LOADCONST_INTEGER8 = 6,
		shard_OpCode_LOADCONST_INTEGER64 = 7,
		shard_OpCode_LOADCONST_NATIVE_INTEGER = 8,
		shard_OpCode_LOADCONST_RATIONAL64 = 9,
		shard_OpCode_LOADCONST_CHAR = 10,
		shard_OpCode_LOADCONST_STRING = 11,
		shard_OpCode_DUP = 12,
		shard_OpCode_STORE_LOCAL = 13,
		shard_OpCode_STORE_ARG = 14,
		shard_OpCode_LOAD_LOCAL = 15,
		shard_OpCode_LOAD_ARG = 16,
		shard_OpCode_LOAD_SLOT_ADDR = 17,
		shard_OpCode_JUMP = 18,
		shard_OpCode_JUMP_TRUE = 19,
		shard_OpCode_JUMP_FALSE = 20,
		shard_OpCode_JUMP_NULL = 21,
		shard_OpCode_JUMP_TABLE = 22,
		shard_OpCode_RETURN = 23,
		shard_OpCode_THROW = 24,
		shard_OpCode_MATH_ADDITION = 25,
		shard_OpCode_MATH_SUBTRACT = 26,
		shard_OpCode_MATH_MULTIPLY = 27,
		shard_OpCode_MATH_DIVISION = 28,
		shard_OpCode_MATH_MODULO = 29,
		shard_OpCode_MATH_POWER = 30,
		shard_OpCode_MATH_NEGATIVE = 31,
		shard_OpCode_MATH_SHL = 32,
		shard_OpCode_MATH_SHR = 33,
		shard_OpCode_MATH_OR = 34,
		shard_OpCode_MATH_AND = 35,
		shard_OpCode_COMPARE_EQUAL = 36,
		shard_OpCode_COMPARE_NOTEQUAL = 37,
		shard_OpCode_COMPARE_GREATER = 38,
		shard_OpCode_COMPARE_GREATER_OR_EQUAL = 39,
		shard_OpCode_COMPARE_LESS = 40,
		shard_OpCode_COMPARE_LESS_OR_EQUAL = 41,
		shard_OpCode_LOGICAL_NOT = 42,
		shard_OpCode_LOGICAL_OR = 43,
		shard_OpCode_LOGICAL_AND = 44,
		shard_OpCode_ALLOC_HEAP = 45,
		shard_OpCode_NEWDELEGATE = 46,
		shard_OpCode_LOADFIELD = 47,
		shard_OpCode_STOREFIELD = 48,
		shard_OpCode_NEWARRAY = 49,
		shard_OpCode_LOADARRAYELEMENT = 50,
		shard_OpCode_STOREARRAYELEMENT = 51,
		shard_OpCode_ARRAYLENGTH = 52,
		shard_OpCode_NEWARRAY_DYNAMIC = 53,
		shard_OpCode_LOADSTATICFIELD = 54,
		shard_OpCode_LOADENUMFIELD = 55,
		shard_OpCode_STORESTATICFIELD = 56,
		shard_OpCode_CALLMETHODSYMBOL = 57,
		shard_OpCode_CALLDELEGATE = 58,
		shard_OpCode_LOAD_TYPEARGUMENT = 59,
		shard_OpCode_ISINSTANCE = 60,
		shard_OpCode_CAST_AS = 61,
		shard_OpCode_CAST = 62,
		shard_OpCode_CASTPRIMITIVE = 63,
		shard_OpCode_ENTER_TRY = 64,
		shard_OpCode_LEAVE_TRY = 65,
		shard_OpCode_RETHROW = 66,
		shard_OpCode_END_CATCH = 67,
		shard_OpCode_LOAD_CURRENT_EXCEPTION = 68,
		shard_OpCode_STORE_CURRENT_EXCEPTION = 69,
		shard_OpCode_DEFER = 70,
		shard_OpCode_DEFER_BREAK = 71,
		shard_OpCode_DEFER_DRAIN = 72,
		shard_OpCode_CREATERANGE = 73,
		shard_OpCode_CALL_METHOD_INTO = 74,
		shard_OpCode_RETURN_PLACED = 75,
		shard_OpCode_AWAIT = 76,
		shard_OpCode_IS_NOT_NULL = 77,
		shard_OpCode_ASSERT_NONNULL = 78,
		shard_OpCode_SET_FIELD_SCALAR = 79,
		shard_OpCode_INIT_FIELD_PTR = 80,
		shard_OpCode_SET_FIELD_NULL = 81,
		shard_OpCode_SET_FIELD_PTR = 82,
		shard_OpCode_FINALIZE = 83
	} shard_OpCode_t;

	typedef enum shard_PrimitiveStatus
	{
		shard_PrimitiveStatus_Success = 0,
		shard_PrimitiveStatus_NotPrimitive = 1,
		shard_PrimitiveStatus_DivideByZero = 2,
		shard_PrimitiveStatus_Overflow = 3
	} shard_PrimitiveStatus_t;

	typedef enum shard_semver_VersionExpression_Constraint_Operator
	{
		shard_semver_VersionExpression_Constraint_Operator_Equal = 0,
		shard_semver_VersionExpression_Constraint_Operator_Greater = 1,
		shard_semver_VersionExpression_Constraint_Operator_GreaterOrEqual = 2,
		shard_semver_VersionExpression_Constraint_Operator_Less = 3,
		shard_semver_VersionExpression_Constraint_Operator_LessOrEqual = 4,
		shard_semver_VersionExpression_Constraint_Operator_Compatible = 5,
		shard_semver_VersionExpression_Constraint_Operator_Approximately = 6
	} shard_semver_VersionExpression_Constraint_Operator_t;

	typedef enum shard_SourceParser_AnchorClass
	{
		shard_SourceParser_AnchorClass_AnchorCompilationUnit = 1,
		shard_SourceParser_AnchorClass_AnchorMemberList = 2,
		shard_SourceParser_AnchorClass_AnchorStatementList = 4,
		shard_SourceParser_AnchorClass_AnchorEnumBody = 8,
		shard_SourceParser_AnchorClass_AnchorDelimitedList = 16
	} shard_SourceParser_AnchorClass_t;

	typedef enum shard_ControlFlowAnalyzer_FlowState
	{
		shard_ControlFlowAnalyzer_FlowState_Returns = 1,
		shard_ControlFlowAnalyzer_FlowState_Breaks = 2,
		shard_ControlFlowAnalyzer_FlowState_Continues = 4,
		shard_ControlFlowAnalyzer_FlowState_Throws = 8,
		shard_ControlFlowAnalyzer_FlowState_Normal = 16
	} shard_ControlFlowAnalyzer_FlowState_t;

	typedef enum shard_PlacementAnalyzer_State
	{
		shard_PlacementAnalyzer_State_UNKNOWN = 0,
		shard_PlacementAnalyzer_State_LOCAL_STACK = 1,
		shard_PlacementAnalyzer_State_NRVO_BUFFER = 2,
		shard_PlacementAnalyzer_State_HEAP = 3
	} shard_PlacementAnalyzer_State_t;

	typedef enum shard_ByteCodeEncoder_FieldStoreKind
	{
		shard_ByteCodeEncoder_FieldStoreKind_Generic = 0,
		shard_ByteCodeEncoder_FieldStoreKind_Scalar = 1,
		shard_ByteCodeEncoder_FieldStoreKind_InitializeReference = 2,
		shard_ByteCodeEncoder_FieldStoreKind_ClearReference = 3,
		shard_ByteCodeEncoder_FieldStoreKind_Reference = 4
	} shard_ByteCodeEncoder_FieldStoreKind_t;

	typedef enum shard_SinkRank
	{
		shard_SinkRank_Borrowed = 0,
		shard_SinkRank_Bounded = 1,
		shard_SinkRank_Heaped = 2
	} shard_SinkRank_t;


	// ========================================================================
	// Opaque handles
	// ========================================================================
	typedef struct gmt_Arena* gmt_Arena_t;
	typedef struct gmt_SharedLibrary* gmt_SharedLibrary_t;
	typedef struct shard_TextLocation* shard_TextLocation_t;
	typedef struct shard_SyntaxToken* shard_SyntaxToken_t;
	typedef struct shard_SyntaxNode* shard_SyntaxNode_t;
	typedef struct shard_AttributeSyntax* shard_AttributeSyntax_t;
	typedef struct shard_AttributesListSyntax* shard_AttributesListSyntax_t;
	typedef struct shard_TypeParameterSyntax* shard_TypeParameterSyntax_t;
	typedef struct shard_TypeParametersListSyntax* shard_TypeParametersListSyntax_t;
	typedef struct shard_ExpressionSyntax* shard_ExpressionSyntax_t;
	typedef struct shard_TypeSyntax* shard_TypeSyntax_t;
	typedef struct shard_WhereClauseSyntax* shard_WhereClauseSyntax_t;
	typedef struct shard_WhereClausesListSyntax* shard_WhereClausesListSyntax_t;
	typedef struct shard_MemberDeclarationSyntax* shard_MemberDeclarationSyntax_t;
	typedef struct shard_UsingDirectiveSyntax* shard_UsingDirectiveSyntax_t;
	typedef struct shard_NamespaceDirectiveSyntax* shard_NamespaceDirectiveSyntax_t;
	typedef struct shard_TranslationUnitSyntax* shard_TranslationUnitSyntax_t;
	typedef struct shard_SyntaxTree* shard_SyntaxTree_t;
	typedef struct shard_Diagnostic* shard_Diagnostic_t;
	typedef struct shard_DiagnosticsContext* shard_DiagnosticsContext_t;
	typedef struct shard_SyntaxSymbol* shard_SyntaxSymbol_t;
	typedef struct shard_SymbolInterner* shard_SymbolInterner_t;
	typedef struct shard_SymbolInterner_Entry* shard_SymbolInterner_Entry_t;
	typedef struct shard_MethodEffectSummary* shard_MethodEffectSummary_t;
	typedef struct shard_MemberSymbol* shard_MemberSymbol_t;
	typedef struct shard_MethodSymbol* shard_MethodSymbol_t;
	typedef struct shard_ConstructorSymbol* shard_ConstructorSymbol_t;
	typedef struct shard_FieldSymbol* shard_FieldSymbol_t;
	typedef struct shard_PropertySymbol* shard_PropertySymbol_t;
	typedef struct shard_IndexatorSymbol* shard_IndexatorSymbol_t;
	typedef struct shard_OperatorSymbol* shard_OperatorSymbol_t;
	typedef struct shard_StructSymbol* shard_StructSymbol_t;
	typedef struct shard_ArrayTypeSymbol* shard_ArrayTypeSymbol_t;
	typedef struct shard_GenericMethodSymbol* shard_GenericMethodSymbol_t;
	typedef struct shard_GenericTypeSymbol* shard_GenericTypeSymbol_t;
	typedef struct shard_NamespaceSymbol* shard_NamespaceSymbol_t;
	typedef struct shard_NullableTypeSymbol* shard_NullableTypeSymbol_t;
	typedef struct shard_SymbolTable* shard_SymbolTable_t;
	typedef struct shard_InterfaceSymbol* shard_InterfaceSymbol_t;
	typedef struct shard_TypeParameterSymbol* shard_TypeParameterSymbol_t;
	typedef struct shard_NullableConversion* shard_NullableConversion_t;
	typedef struct shard_SemanticModel* shard_SemanticModel_t;
	typedef struct shard_ObjectHeader* shard_ObjectHeader_t;
	typedef struct shard_TypeShape* shard_TypeShape_t;
	typedef struct shard_TypeShape_SlotInfo* shard_TypeShape_SlotInfo_t;
	typedef struct shard_FrameSlotRecipe* shard_FrameSlotRecipe_t;
	typedef struct shard_FrameSlotPlan* shard_FrameSlotPlan_t;
	typedef struct shard_FrameLayout* shard_FrameLayout_t;
	typedef struct shard_SinkSet* shard_SinkSet_t;
	typedef struct shard_SinkSummary* shard_SinkSummary_t;
	typedef struct shard_TypeShapeCache* shard_TypeShapeCache_t;
	typedef struct shard_PragmaticModel* shard_PragmaticModel_t;
	typedef struct shard_CompilationState* shard_CompilationState_t;
	typedef struct shard_VirtualProgramImage* shard_VirtualProgramImage_t;
	typedef struct shard_VirtualProgramImage_StringLiteral* shard_VirtualProgramImage_StringLiteral_t;
	typedef struct shard_ObjectInstance* shard_ObjectInstance_t;
	typedef struct shard_ExceptionHandlerRecord* shard_ExceptionHandlerRecord_t;
	typedef struct shard_FrameEntryView* shard_FrameEntryView_t;
	typedef struct shard_FrameBlockPool* shard_FrameBlockPool_t;
	typedef struct shard_CallStackFrame* shard_CallStackFrame_t;
	typedef struct shard_EventLoop* shard_EventLoop_t;
	typedef struct shard_NativeAsyncResource* shard_NativeAsyncResource_t;
	typedef struct shard_TaskContinuation* shard_TaskContinuation_t;
	typedef struct shard_ContinuationJob* shard_ContinuationJob_t;
	typedef struct shard_TaskRuntime* shard_TaskRuntime_t;
	typedef struct shard_AsyncRuntime* shard_AsyncRuntime_t;
	typedef struct shard_SlabAllocator* shard_SlabAllocator_t;
	typedef struct shard_GarbageCollector* shard_GarbageCollector_t;
	typedef struct shard_PrimitiveShapes* shard_PrimitiveShapes_t;
	typedef struct shard_ScalarResult* shard_ScalarResult_t;
	typedef struct shard_PrimitiveMath* shard_PrimitiveMath_t;
	typedef struct shard_DelegateTypeSymbol* shard_DelegateTypeSymbol_t;
	typedef struct shard_ByteCodeDecoder* shard_ByteCodeDecoder_t;
	typedef struct shard_VirtualMachine* shard_VirtualMachine_t;
	typedef struct shard_ApplicationDomain* shard_ApplicationDomain_t;
	typedef struct shard_SourceProvider* shard_SourceProvider_t;
	typedef struct shard_CompilationContext* shard_CompilationContext_t;
	typedef struct shard_ShardLibDependencyInfo* shard_ShardLibDependencyInfo_t;
	typedef struct shard_ShardLibMetadata* shard_ShardLibMetadata_t;
	typedef struct shard_SourceTextProvider* shard_SourceTextProvider_t;
	typedef struct shard_StringStreamReader* shard_StringStreamReader_t;
	typedef struct shard_FileReader* shard_FileReader_t;
	typedef struct shard_LexicalBuffer* shard_LexicalBuffer_t;
	typedef struct shard_LexicalAnalyzer* shard_LexicalAnalyzer_t;
	typedef struct shard_semver_SemanticVersion* shard_semver_SemanticVersion_t;
	typedef struct shard_semver_VersionExpression* shard_semver_VersionExpression_t;
	typedef struct shard_semver_VersionExpression_Constraint* shard_semver_VersionExpression_Constraint_t;
	typedef struct shard_StatementSyntax* shard_StatementSyntax_t;
	typedef struct shard_BlockSyntax* shard_BlockSyntax_t;
	typedef struct shard_ArrowClauseSyntax* shard_ArrowClauseSyntax_t;
	typedef struct shard_StatementsBlockSyntax* shard_StatementsBlockSyntax_t;
	typedef struct shard_AwaitExpressionSyntax* shard_AwaitExpressionSyntax_t;
	typedef struct shard_BinaryExpressionSyntax* shard_BinaryExpressionSyntax_t;
	typedef struct shard_CastExpressionSyntax* shard_CastExpressionSyntax_t;
	typedef struct shard_CollectionExpressionSyntax* shard_CollectionExpressionSyntax_t;
	typedef struct shard_IfExpressionSyntax* shard_IfExpressionSyntax_t;
	typedef struct shard_IsExpressionSyntax* shard_IsExpressionSyntax_t;
	typedef struct shard_LiteralExpressionSyntax* shard_LiteralExpressionSyntax_t;
	typedef struct shard_MemberAccessExpressionSyntax* shard_MemberAccessExpressionSyntax_t;
	typedef struct shard_RangeExpressionSyntax* shard_RangeExpressionSyntax_t;
	typedef struct shard_UnaryExpressionSyntax* shard_UnaryExpressionSyntax_t;
	typedef struct shard_ArgumentSyntax* shard_ArgumentSyntax_t;
	typedef struct shard_ArgumentsListSyntax* shard_ArgumentsListSyntax_t;
	typedef struct shard_IndexatorExpressionSyntax* shard_IndexatorExpressionSyntax_t;
	typedef struct shard_ObjectExpressionSyntax* shard_ObjectExpressionSyntax_t;
	typedef struct shard_BaseTypesListSyntax* shard_BaseTypesListSyntax_t;
	typedef struct shard_ParameterSyntax* shard_ParameterSyntax_t;
	typedef struct shard_ParametersListSyntax* shard_ParametersListSyntax_t;
	typedef struct shard_LambdaExpressionSyntax* shard_LambdaExpressionSyntax_t;
	typedef struct shard_TypeArgumentsListSyntax* shard_TypeArgumentsListSyntax_t;
	typedef struct shard_InvokationExpressionSyntax* shard_InvokationExpressionSyntax_t;
	typedef struct shard_TypeDeclarationSyntax* shard_TypeDeclarationSyntax_t;
	typedef struct shard_ForInStatementSyntax* shard_ForInStatementSyntax_t;
	typedef struct shard_UntilStatementSyntax* shard_UntilStatementSyntax_t;
	typedef struct shard_WhileStatementSyntax* shard_WhileStatementSyntax_t;
	typedef struct shard_AccessorDeclarationSyntax* shard_AccessorDeclarationSyntax_t;
	typedef struct shard_ConstructorDeclarationSyntax* shard_ConstructorDeclarationSyntax_t;
	typedef struct shard_DelegateDeclarationSyntax* shard_DelegateDeclarationSyntax_t;
	typedef struct shard_EnumFieldDeclarationSyntax* shard_EnumFieldDeclarationSyntax_t;
	typedef struct shard_EnumDeclarationSyntax* shard_EnumDeclarationSyntax_t;
	typedef struct shard_FieldDeclarationSyntax* shard_FieldDeclarationSyntax_t;
	typedef struct shard_FunctionDeclarationSyntax* shard_FunctionDeclarationSyntax_t;
	typedef struct shard_IndexatorDeclarationSyntax* shard_IndexatorDeclarationSyntax_t;
	typedef struct shard_InterfaceDeclarationSyntax* shard_InterfaceDeclarationSyntax_t;
	typedef struct shard_OperatorDeclarationSyntax* shard_OperatorDeclarationSyntax_t;
	typedef struct shard_PropertyDeclarationSyntax* shard_PropertyDeclarationSyntax_t;
	typedef struct shard_StructDeclarationSyntax* shard_StructDeclarationSyntax_t;
	typedef struct shard_BreakStatementSyntax* shard_BreakStatementSyntax_t;
	typedef struct shard_CatchClauseSyntax* shard_CatchClauseSyntax_t;
	typedef struct shard_ConditionalClauseBaseSyntax* shard_ConditionalClauseBaseSyntax_t;
	typedef struct shard_ConditionalClauseSyntax* shard_ConditionalClauseSyntax_t;
	typedef struct shard_ContinueStatementSyntax* shard_ContinueStatementSyntax_t;
	typedef struct shard_DeferBlockSyntax* shard_DeferBlockSyntax_t;
	typedef struct shard_DeferStatementSyntax* shard_DeferStatementSyntax_t;
	typedef struct shard_ElseStatementSyntax* shard_ElseStatementSyntax_t;
	typedef struct shard_ExpressionStatementSyntax* shard_ExpressionStatementSyntax_t;
	typedef struct shard_IfStatementSyntax* shard_IfStatementSyntax_t;
	typedef struct shard_ReturnStatementSyntax* shard_ReturnStatementSyntax_t;
	typedef struct shard_ThrowStatementSyntax* shard_ThrowStatementSyntax_t;
	typedef struct shard_TryStatementSyntax* shard_TryStatementSyntax_t;
	typedef struct shard_UnlessStatementSyntax* shard_UnlessStatementSyntax_t;
	typedef struct shard_VariableStatementSyntax* shard_VariableStatementSyntax_t;
	typedef struct shard_DeferVariableSyntax* shard_DeferVariableSyntax_t;
	typedef struct shard_ArrayTypeSyntax* shard_ArrayTypeSyntax_t;
	typedef struct shard_GenericTypeSyntax* shard_GenericTypeSyntax_t;
	typedef struct shard_IdentifierNameTypeSyntax* shard_IdentifierNameTypeSyntax_t;
	typedef struct shard_NullableTypeSyntax* shard_NullableTypeSyntax_t;
	typedef struct shard_PredefinedTypeSyntax* shard_PredefinedTypeSyntax_t;
	typedef struct shard_QualifiedNameTypeSyntax* shard_QualifiedNameTypeSyntax_t;
	typedef struct shard_DefaultExpressionSyntax* shard_DefaultExpressionSyntax_t;
	typedef struct shard_SyntaxVisitor* shard_SyntaxVisitor_t;
	typedef struct shard_SourceParser* shard_SourceParser_t;
	typedef struct shard_EnumSymbol* shard_EnumSymbol_t;
	typedef struct shard_ParameterSymbol* shard_ParameterSymbol_t;
	typedef struct shard_VariableSymbol* shard_VariableSymbol_t;
	typedef struct shard_LeftDenotationSymbol* shard_LeftDenotationSymbol_t;
	typedef struct shard_LiteralSymbol* shard_LiteralSymbol_t;
	typedef struct shard_SemanticScope* shard_SemanticScope_t;
	typedef struct shard_AccessorSymbol* shard_AccessorSymbol_t;
	typedef struct shard_SemanticVisitor* shard_SemanticVisitor_t;
	typedef struct shard_SymbolFactory* shard_SymbolFactory_t;
	typedef struct shard_SymbolBuilder_NamespaceSymbol* shard_SymbolBuilder_NamespaceSymbol_t;
	typedef struct shard_SymbolBuilder_StructSymbol* shard_SymbolBuilder_StructSymbol_t;
	typedef struct shard_SymbolBuilder_InterfaceSymbol* shard_SymbolBuilder_InterfaceSymbol_t;
	typedef struct shard_SymbolBuilder_DelegateTypeSymbol* shard_SymbolBuilder_DelegateTypeSymbol_t;
	typedef struct shard_SymbolBuilder_EnumSymbol* shard_SymbolBuilder_EnumSymbol_t;
	typedef struct shard_SymbolBuilder_FieldSymbol* shard_SymbolBuilder_FieldSymbol_t;
	typedef struct shard_SymbolBuilder_MethodSymbol* shard_SymbolBuilder_MethodSymbol_t;
	typedef struct shard_SymbolBuilder_ConstructorSymbol* shard_SymbolBuilder_ConstructorSymbol_t;
	typedef struct shard_SymbolBuilder_OperatorSymbol* shard_SymbolBuilder_OperatorSymbol_t;
	typedef struct shard_SymbolBuilder_PropertySymbol* shard_SymbolBuilder_PropertySymbol_t;
	typedef struct shard_SymbolBuilder_IndexatorSymbol* shard_SymbolBuilder_IndexatorSymbol_t;
	typedef struct shard_SymbolBuilder_AccessorSymbol* shard_SymbolBuilder_AccessorSymbol_t;
	typedef struct shard_SymbolBuilder_TypeParameterSymbol* shard_SymbolBuilder_TypeParameterSymbol_t;
	typedef struct shard_DeclarationCollector* shard_DeclarationCollector_t;
	typedef struct shard_TypeBinder* shard_TypeBinder_t;
	typedef struct shard_ExpressionBinder* shard_ExpressionBinder_t;
	typedef struct shard_ControlFlowAnalyzer* shard_ControlFlowAnalyzer_t;
	typedef struct shard_SemanticAnalyzer* shard_SemanticAnalyzer_t;
	typedef struct shard_SinkAnalyzer* shard_SinkAnalyzer_t;
	typedef struct shard_PlacementAnalyzer* shard_PlacementAnalyzer_t;
	typedef struct shard_LayoutGenerator* shard_LayoutGenerator_t;
	typedef struct shard_PragmaticAnalyzer* shard_PragmaticAnalyzer_t;
	typedef struct shard_ByteCodeEncoder* shard_ByteCodeEncoder_t;
	typedef struct shard_ByteCodeEmitter* shard_ByteCodeEmitter_t;
	typedef struct shard_ProgramDisassembler* shard_ProgramDisassembler_t;
	typedef struct shard_InvokeResult* shard_InvokeResult_t;
	typedef struct shard_InvokeScratch* shard_InvokeScratch_t;
	typedef struct shard_DelegateRef* shard_DelegateRef_t;
	typedef struct shard_FuncCallState* shard_FuncCallState_t;
	typedef struct shard_AsyncToken* shard_AsyncToken_t;
	typedef struct shard_AsyncFuncCallState* shard_AsyncFuncCallState_t;
	typedef struct shard_AsyncMutex* shard_AsyncMutex_t;
	typedef struct shard_RecursiveAsyncMutex* shard_RecursiveAsyncMutex_t;
	typedef struct shard_EnumerableAdapter* shard_EnumerableAdapter_t;
	typedef struct shard_EnumerableAdapter_iterator* shard_EnumerableAdapter_iterator_t;

	// ========================================================================
	// Callback signatures
	// ========================================================================
	typedef void (*shard_func_handler_t)(shard_FuncCallState_t);
	typedef void (*shard_async_func_handler_t)(shard_AsyncFuncCallState_t);
	typedef shard_StructSymbol_t(*shard_TypeArgumentResolver_t)(shard_TypeParameterSymbol_t);

	// ========================================================================
	// general memory toolkit
	// ========================================================================
	SHARD_API shard_status_t gmt_Arena_Arena_create(gmt_Arena_t* out_handle);
	SHARD_API void gmt_Arena_Arena_destroy(gmt_Arena_t self);
	SHARD_API unsigned char* gmt_Arena_emplace(gmt_Arena_t self, size_t size, size_t alignment);
	SHARD_API size_t gmt_Arena_get_capacity(gmt_Arena_t self);
	SHARD_API size_t gmt_Arena_get_cursor(gmt_Arena_t self);
	SHARD_API shard_status_t gmt_Arena_operator_assign_by_arena(gmt_Arena_t self, gmt_Arena_t Arena);
	SHARD_API shard_status_t gmt_Arena_operator_assign_by_arena_move(gmt_Arena_t self, gmt_Arena_t Arena);
	SHARD_API unsigned char* gmt_Arena_resolve(gmt_Arena_t self, size_t offset);
	SHARD_API shard_status_t gmt_SharedLibrary_SharedLibrary_create_by_filesystem_path(const wchar_t* path, gmt_SharedLibrary_t* out_handle);
	SHARD_API shard_status_t gmt_SharedLibrary_SharedLibrary_create_by_library_handle(void* handle, gmt_SharedLibrary_t* out_handle);
	SHARD_API shard_status_t gmt_SharedLibrary_SharedLibrary_create_by_shared_library_move(gmt_SharedLibrary_t other, gmt_SharedLibrary_t* out_handle);
	SHARD_API void gmt_SharedLibrary_SharedLibrary_destroy(gmt_SharedLibrary_t self);
	SHARD_API void* gmt_SharedLibrary_get_function(gmt_SharedLibrary_t self, const char* name);
	SHARD_API void* gmt_SharedLibrary_get_handle(gmt_SharedLibrary_t self);
	SHARD_API shard_status_t gmt_SharedLibrary_get_path(gmt_SharedLibrary_t self, wchar_t* buffer, size_t buffer_len, size_t* out_len);
	SHARD_API int gmt_SharedLibrary_is_loaded(gmt_SharedLibrary_t self);
	SHARD_API shard_status_t gmt_SharedLibrary_load(gmt_SharedLibrary_t self);
	SHARD_API shard_status_t gmt_SharedLibrary_operator_assign_by_shared_library(gmt_SharedLibrary_t self, gmt_SharedLibrary_t SharedLibrary);
	SHARD_API gmt_SharedLibrary_t gmt_SharedLibrary_operator_assign_by_shared_library_move(gmt_SharedLibrary_t self, gmt_SharedLibrary_t other);
	SHARD_API int gmt_SharedLibrary_try_load(gmt_SharedLibrary_t self);
	SHARD_API shard_status_t gmt_SharedLibrary_unload(gmt_SharedLibrary_t self);
	SHARD_API wchar_t* gmt_ansi_to_wide(const char* narrow);
	SHARD_API void* gmt_detail_destructor_info_at(uint32_t type);
	SHARD_API shard_status_t gmt_detail_register_destructor(void* entries, size_t offset, uint32_t type, size_t size, int startedNewChunk);
	SHARD_API uint32_t gmt_detail_register_destructor_type(void* destroy, size_t size);
	SHARD_API size_t gmt_detail_round_up(size_t value_, size_t alignment);
	SHARD_API void* gmt_global_interner(void);
	SHARD_API void* gmt_intern(const wchar_t* text);
	SHARD_API void* gmt_mem_alloc(size_t bytes);
	SHARD_API void* gmt_mem_alloc_aligned(size_t bytes, size_t alignment);
	SHARD_API void* gmt_mem_calloc(size_t count, size_t bytes);
	SHARD_API shard_status_t gmt_mem_free(void* ptr);
	SHARD_API void* gmt_mem_realloc(void* block_, size_t bytes);
	SHARD_API wchar_t* gmt_resolve(const void* ref);
	SHARD_API wchar_t* gmt_utf16_to_wide(const void* ptr);
	SHARD_API wchar_t* gmt_utf8_to_wide(const char* narrow);
	SHARD_API char* gmt_wide_to_ansi(const wchar_t* wstr);
	SHARD_API char* gmt_wide_to_narrow(const wchar_t* wstr);
	SHARD_API char* gmt_wide_to_utf8(const wchar_t* wstr);

	// ========================================================================
	// core / platform
	// ========================================================================
	SHARD_API shard_status_t shard_ApplicationDomain_ApplicationDomain_create(shard_VirtualProgramImage_t program, const void* state, shard_ApplicationDomain_t* out_handle);
	SHARD_API void shard_ApplicationDomain_ApplicationDomain_destroy(shard_ApplicationDomain_t self);
	SHARD_API shard_PragmaticModel_t shard_ApplicationDomain_get_pragmatic_model(shard_ApplicationDomain_t self);
	SHARD_API shard_VirtualProgramImage_t shard_ApplicationDomain_get_program(shard_ApplicationDomain_t self);
	SHARD_API shard_SemanticModel_t shard_ApplicationDomain_get_semantic_model(shard_ApplicationDomain_t self);
	SHARD_API shard_VirtualMachine_t shard_ApplicationDomain_get_virtual_machine(shard_ApplicationDomain_t self);
	SHARD_API shard_status_t shard_ApplicationDomain_operator_assign(shard_ApplicationDomain_t self, shard_ApplicationDomain_t ApplicationDomain);
	SHARD_API shard_status_t shard_CompilationContext_CompilationContext_create(shard_CompilationContext_t* out_handle);
	SHARD_API void shard_CompilationContext_CompilationContext_destroy(shard_CompilationContext_t self);
	SHARD_API shard_status_t shard_CompilationContext_add_lib_by_filesystem_path(shard_CompilationContext_t self, const wchar_t* path);
	SHARD_API shard_status_t shard_CompilationContext_add_lib_by_library_handle(shard_CompilationContext_t self, void* handle);
	SHARD_API shard_status_t shard_CompilationContext_add_lib_by_shared_library(shard_CompilationContext_t self, gmt_SharedLibrary_t library);
	SHARD_API shard_status_t shard_CompilationContext_add_libraries(shard_CompilationContext_t self, const void* paths);
	SHARD_API int shard_CompilationContext_analyze_tree(shard_CompilationContext_t self);
	SHARD_API shard_ApplicationDomain_t shard_CompilationContext_compile(shard_CompilationContext_t self);
	SHARD_API int shard_CompilationContext_emit_program(shard_CompilationContext_t self);
	SHARD_API shard_status_t shard_CompilationContext_enrich_tree(shard_CompilationContext_t self, shard_SourceProvider_t provider);
	SHARD_API shard_DiagnosticsContext_t shard_CompilationContext_get_diagnostics(shard_CompilationContext_t self);
	SHARD_API shard_PragmaticModel_t shard_CompilationContext_get_pragmatic_model(shard_CompilationContext_t self);
	SHARD_API shard_VirtualProgramImage_t shard_CompilationContext_get_program(shard_CompilationContext_t self);
	SHARD_API shard_SemanticModel_t shard_CompilationContext_get_semantic_model(shard_CompilationContext_t self);
	SHARD_API shard_SyntaxTree_t shard_CompilationContext_get_syntax_tree(shard_CompilationContext_t self);
	SHARD_API shard_status_t shard_CompilationContext_operator_assign(shard_CompilationContext_t self, shard_CompilationContext_t CompilationContext);
	SHARD_API shard_status_t shard_CompilationContext_parse_file(shard_CompilationContext_t self, const wchar_t* path);
	SHARD_API shard_status_t shard_CompilationContext_parse_source(shard_CompilationContext_t self, const void* name, const void* source);
	SHARD_API shard_status_t shard_CompilationState_CompilationState_create(shard_CompilationState_t* out_handle);
	SHARD_API void shard_CompilationState_CompilationState_destroy(shard_CompilationState_t self);
	SHARD_API shard_status_t shard_CompilationState_operator_assign(shard_CompilationState_t self, shard_CompilationState_t CompilationState);
	SHARD_API int shard_EscapeContract(int value);
	SHARD_API shard_status_t shard_ShardLibDependencyInfo_ShardLibDependencyInfo_create(shard_ShardLibDependencyInfo_t* out_handle);
	SHARD_API void shard_ShardLibDependencyInfo_ShardLibDependencyInfo_destroy(shard_ShardLibDependencyInfo_t self);
	SHARD_API shard_status_t shard_ShardLibMetadata_ShardLibMetadata_create(shard_ShardLibMetadata_t* out_handle);
	SHARD_API void shard_ShardLibMetadata_ShardLibMetadata_destroy(shard_ShardLibMetadata_t self);

	// ========================================================================
	// lexical
	// ========================================================================
	SHARD_API shard_status_t shard_FileReader_FileReader_create_by_string(const void* fileName, shard_FileReader_t* out_handle);
	SHARD_API shard_status_t shard_FileReader_FileReader_create_by_wstring(const void* fileName, shard_FileReader_t* out_handle);
	SHARD_API void shard_FileReader_FileReader_destroy(shard_FileReader_t self);
	SHARD_API shard_status_t shard_FileReader_get_name(shard_FileReader_t self, wchar_t* buffer, size_t buffer_len, size_t* out_len);
	SHARD_API int shard_FileReader_peek_next(shard_FileReader_t self, wchar_t* ch);
	SHARD_API int shard_FileReader_read_next(shard_FileReader_t self, wchar_t* ch);
	SHARD_API shard_status_t shard_LexicalAnalyzer_LexicalAnalyzer_create(shard_SourceTextProvider_t sourceText, shard_LexicalAnalyzer_t* out_handle);
	SHARD_API shard_status_t shard_LexicalAnalyzer_LexicalAnalyzer_create_by_overload_with_boolean(shard_SourceTextProvider_t sourceText, int ownsProvider, shard_LexicalAnalyzer_t* out_handle);
	SHARD_API void shard_LexicalAnalyzer_LexicalAnalyzer_destroy(shard_LexicalAnalyzer_t self);
	SHARD_API int shard_LexicalAnalyzer_can_consume(shard_LexicalAnalyzer_t self);
	SHARD_API int shard_LexicalAnalyzer_can_peek(shard_LexicalAnalyzer_t self);
	SHARD_API shard_status_t shard_LexicalAnalyzer_consume(shard_LexicalAnalyzer_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_status_t shard_LexicalAnalyzer_current(shard_LexicalAnalyzer_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_status_t shard_LexicalAnalyzer_peek(shard_LexicalAnalyzer_t self, int index, shard_SyntaxToken_t* out_value);
	SHARD_API shard_status_t shard_LexicalAnalyzer_put_back(shard_LexicalAnalyzer_t self, shard_SyntaxToken_t token);
	SHARD_API shard_status_t shard_LexicalBuffer_LexicalBuffer_create(shard_LexicalBuffer_t* out_handle);
	SHARD_API void shard_LexicalBuffer_LexicalBuffer_destroy(shard_LexicalBuffer_t self);
	SHARD_API shard_status_t shard_LexicalBuffer_at(shard_LexicalBuffer_t self, size_t index, shard_SyntaxToken_t* out_value);
	SHARD_API shard_status_t shard_LexicalBuffer_begin(shard_LexicalBuffer_t self, void** out_value);
	SHARD_API shard_status_t shard_LexicalBuffer_begin_const(shard_LexicalBuffer_t self, void** out_value);
	SHARD_API int shard_LexicalBuffer_can_consume(shard_LexicalBuffer_t self);
	SHARD_API int shard_LexicalBuffer_can_peek(shard_LexicalBuffer_t self);
	SHARD_API shard_status_t shard_LexicalBuffer_clear(shard_LexicalBuffer_t self);
	SHARD_API shard_status_t shard_LexicalBuffer_consume(shard_LexicalBuffer_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_status_t shard_LexicalBuffer_current(shard_LexicalBuffer_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_status_t shard_LexicalBuffer_end(shard_LexicalBuffer_t self, void** out_value);
	SHARD_API shard_status_t shard_LexicalBuffer_end_const(shard_LexicalBuffer_t self, void** out_value);
	SHARD_API shard_status_t shard_LexicalBuffer_first(shard_LexicalBuffer_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_status_t shard_LexicalBuffer_from_by_source_provider(shard_SourceProvider_t provider, shard_LexicalBuffer_t* out_value);
	SHARD_API shard_status_t shard_LexicalBuffer_from_by_source_text_provider(shard_SourceTextProvider_t reader, shard_LexicalBuffer_t* out_value);
	SHARD_API shard_status_t shard_LexicalBuffer_from_by_vector_syntax_token(const void* fromvector, shard_LexicalBuffer_t* out_value);
	SHARD_API int shard_LexicalBuffer_is_empty(shard_LexicalBuffer_t self);
	SHARD_API shard_status_t shard_LexicalBuffer_last(shard_LexicalBuffer_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_status_t shard_LexicalBuffer_peek(shard_LexicalBuffer_t self, int index, shard_SyntaxToken_t* out_value);
	SHARD_API shard_status_t shard_LexicalBuffer_populate_from_by_source_provider(shard_LexicalBuffer_t self, shard_SourceProvider_t reader);
	SHARD_API shard_status_t shard_LexicalBuffer_populate_from_by_source_text_provider(shard_LexicalBuffer_t self, shard_SourceTextProvider_t reader);
	SHARD_API shard_status_t shard_LexicalBuffer_populate_from_by_vector_syntax_token(shard_LexicalBuffer_t self, const void* fromvector);
	SHARD_API shard_status_t shard_LexicalBuffer_push_back(shard_LexicalBuffer_t self, shard_SyntaxToken_t token);
	SHARD_API shard_status_t shard_LexicalBuffer_put_back(shard_LexicalBuffer_t self, shard_SyntaxToken_t token);
	SHARD_API shard_status_t shard_LexicalBuffer_set_index(shard_LexicalBuffer_t self, size_t newIndex);
	SHARD_API shard_status_t shard_LexicalBuffer_set_sequence(shard_LexicalBuffer_t self, const void* setvector);
	SHARD_API size_t shard_LexicalBuffer_size(shard_LexicalBuffer_t self);
	SHARD_API shard_status_t shard_SourceProvider_SourceProvider_create(shard_SourceProvider_t* out_handle);
	SHARD_API void shard_SourceProvider_SourceProvider_destroy(shard_SourceProvider_t self);
	SHARD_API int shard_SourceProvider_can_consume(shard_SourceProvider_t self);
	SHARD_API int shard_SourceProvider_can_peek(shard_SourceProvider_t self);
	SHARD_API shard_status_t shard_SourceProvider_consume(shard_SourceProvider_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_status_t shard_SourceProvider_current(shard_SourceProvider_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_status_t shard_SourceProvider_peek(shard_SourceProvider_t self, int index, shard_SyntaxToken_t* out_value);
	SHARD_API shard_status_t shard_SourceProvider_put_back(shard_SourceProvider_t self, shard_SyntaxToken_t token);
	SHARD_API shard_status_t shard_SourceTextProvider_SourceTextProvider_create(shard_SourceTextProvider_t* out_handle);
	SHARD_API void shard_SourceTextProvider_SourceTextProvider_destroy(shard_SourceTextProvider_t self);
	SHARD_API shard_status_t shard_SourceTextProvider_get_name(shard_SourceTextProvider_t self, wchar_t* buffer, size_t buffer_len, size_t* out_len);
	SHARD_API int shard_SourceTextProvider_peek_next(shard_SourceTextProvider_t self, wchar_t* ch);
	SHARD_API int shard_SourceTextProvider_read_next(shard_SourceTextProvider_t self, wchar_t* ch);
	SHARD_API shard_status_t shard_StringStreamReader_StringStreamReader_create_by_overload_with_size(const void* name, const wchar_t* source, size_t size, shard_StringStreamReader_t* out_handle);
	SHARD_API shard_status_t shard_StringStreamReader_StringStreamReader_create_by_wstring(const void* name, const void* source, shard_StringStreamReader_t* out_handle);
	SHARD_API shard_status_t shard_StringStreamReader_StringStreamReader_create_by_wstringstream(const void* name, void* source, shard_StringStreamReader_t* out_handle);
	SHARD_API void shard_StringStreamReader_StringStreamReader_destroy(shard_StringStreamReader_t self);
	SHARD_API shard_status_t shard_StringStreamReader_get_name(shard_StringStreamReader_t self, wchar_t* buffer, size_t buffer_len, size_t* out_len);
	SHARD_API int shard_StringStreamReader_peek_next(shard_StringStreamReader_t self, wchar_t* ch);
	SHARD_API int shard_StringStreamReader_read_next(shard_StringStreamReader_t self, wchar_t* ch);
	SHARD_API int shard_can_start_compilation_unit(shard_TokenType_t type);
	SHARD_API int shard_can_start_expression(shard_TokenType_t type);
	SHARD_API int shard_can_start_member_declaration(shard_TokenType_t type);
	SHARD_API int shard_can_start_statement(shard_TokenType_t type);
	SHARD_API wchar_t* shard_get_operator_method_name(shard_TokenType_t type);
	SHARD_API int shard_get_operator_precendence(shard_TokenType_t type);
	SHARD_API shard_TokenType_t shard_get_operator_type(const wchar_t* name);
	SHARD_API int shard_is_binary_arithmetic_operator(shard_TokenType_t type);
	SHARD_API int shard_is_binary_bit_operator(shard_TokenType_t type);
	SHARD_API int shard_is_binary_boolean_operator(shard_TokenType_t type);
	SHARD_API int shard_is_binary_operator(shard_TokenType_t type);
	SHARD_API int shard_is_conditional_keyword(shard_TokenType_t type);
	SHARD_API int shard_is_functional_keyword(shard_TokenType_t type);
	SHARD_API int shard_is_identifier_like(shard_TokenType_t type);
	SHARD_API int shard_is_keyword(shard_TokenType_t type);
	SHARD_API int shard_is_left_unary_arithmetic_operator(shard_TokenType_t type);
	SHARD_API int shard_is_left_unary_boolean_operator(shard_TokenType_t type);
	SHARD_API int shard_is_left_unary_operator(shard_TokenType_t type);
	SHARD_API int shard_is_linked_expression_node(shard_SyntaxKind_t kind);
	SHARD_API int shard_is_literal(shard_TokenType_t type);
	SHARD_API int shard_is_look_keyword(shard_TokenType_t type);
	SHARD_API int shard_is_member_declaration(shard_TokenType_t currentType, shard_TokenType_t peekType);
	SHARD_API int shard_is_member_keyword(shard_TokenType_t type);
	SHARD_API int shard_is_modifier(shard_TokenType_t type);
	SHARD_API int shard_is_operator(shard_TokenType_t type);
	SHARD_API int shard_is_overloadable_operator(shard_TokenType_t type);
	SHARD_API int shard_is_predefined_type(shard_TokenType_t type);
	SHARD_API int shard_is_punctuation(shard_TokenType_t type);
	SHARD_API int shard_is_reserved_identifier(shard_TokenType_t type);
	SHARD_API int shard_is_right_unary_arithmetic_operator(shard_TokenType_t type);
	SHARD_API int shard_is_right_unary_boolean_operator(shard_TokenType_t type);
	SHARD_API int shard_is_right_unary_operator(shard_TokenType_t type);
	SHARD_API int shard_is_synchronization_token(shard_TokenType_t type);
	SHARD_API int shard_is_type(shard_TokenType_t type, shard_TokenType_t peekType);
	SHARD_API int shard_is_type_keyword(shard_TokenType_t type);
	SHARD_API int shard_is_unary_operator(shard_TokenType_t type);
	SHARD_API int shard_is_valid_generic_type_token(shard_TokenType_t type);

	// ========================================================================
	// parsing
	// ========================================================================
	SHARD_API shard_status_t shard_AccessorDeclarationSyntax_AccessorDeclarationSyntax_create(shard_SyntaxNode_t parent, shard_AccessorDeclarationSyntax_t* out_handle);
	SHARD_API void shard_AccessorDeclarationSyntax_AccessorDeclarationSyntax_destroy(shard_AccessorDeclarationSyntax_t self);
	SHARD_API shard_status_t shard_AccessorDeclarationSyntax_accept(shard_AccessorDeclarationSyntax_t self, shard_SyntaxVisitor_t visitor);
	SHARD_API shard_BlockSyntax_t shard_AccessorDeclarationSyntax_get_body(shard_AccessorDeclarationSyntax_t self);
	SHARD_API shard_status_t shard_AccessorDeclarationSyntax_get_keyword(shard_AccessorDeclarationSyntax_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_status_t shard_AccessorDeclarationSyntax_get_location(shard_AccessorDeclarationSyntax_t self, shard_TextLocation_t* out_value);
	SHARD_API shard_status_t shard_AccessorDeclarationSyntax_get_semicolon(shard_AccessorDeclarationSyntax_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_status_t shard_AccessorDeclarationSyntax_set_body(shard_AccessorDeclarationSyntax_t self, shard_BlockSyntax_t body);
	SHARD_API shard_status_t shard_AccessorDeclarationSyntax_set_keyword(shard_AccessorDeclarationSyntax_t self, shard_SyntaxToken_t token);
	SHARD_API shard_status_t shard_AccessorDeclarationSyntax_set_semicolon(shard_AccessorDeclarationSyntax_t self, shard_SyntaxToken_t token);
	SHARD_API shard_status_t shard_ArgumentSyntax_ArgumentSyntax_create(shard_SyntaxNode_t parent, shard_ArgumentSyntax_t* out_handle);
	SHARD_API void shard_ArgumentSyntax_ArgumentSyntax_destroy(shard_ArgumentSyntax_t self);
	SHARD_API shard_status_t shard_ArgumentSyntax_accept(shard_ArgumentSyntax_t self, shard_SyntaxVisitor_t visitor);
	SHARD_API shard_ExpressionSyntax_t shard_ArgumentSyntax_get_expression(shard_ArgumentSyntax_t self);
	SHARD_API shard_status_t shard_ArgumentSyntax_get_location(shard_ArgumentSyntax_t self, shard_TextLocation_t* out_value);
	SHARD_API shard_status_t shard_ArgumentSyntax_set_expression(shard_ArgumentSyntax_t self, shard_ExpressionSyntax_t expression);
	SHARD_API shard_status_t shard_ArgumentsListSyntax_ArgumentsListSyntax_create(shard_SyntaxNode_t parent, shard_ArgumentsListSyntax_t* out_handle);
	SHARD_API void shard_ArgumentsListSyntax_ArgumentsListSyntax_destroy(shard_ArgumentsListSyntax_t self);
	SHARD_API shard_status_t shard_ArgumentsListSyntax_accept(shard_ArgumentsListSyntax_t self, shard_SyntaxVisitor_t visitor);
	SHARD_API shard_status_t shard_ArgumentsListSyntax_get_arguments(shard_ArgumentsListSyntax_t self, shard_ArgumentSyntax_t* buffer, size_t buffer_len, size_t* out_len);
	SHARD_API shard_status_t shard_ArgumentsListSyntax_get_close_token(shard_ArgumentsListSyntax_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_status_t shard_ArgumentsListSyntax_get_location(shard_ArgumentsListSyntax_t self, shard_TextLocation_t* out_value);
	SHARD_API shard_status_t shard_ArgumentsListSyntax_get_open_token(shard_ArgumentsListSyntax_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_status_t shard_ArgumentsListSyntax_set_arguments(shard_ArgumentsListSyntax_t self, shard_ArgumentSyntax_t* arguments, size_t arguments_count);
	SHARD_API shard_status_t shard_ArgumentsListSyntax_set_close_token(shard_ArgumentsListSyntax_t self, shard_SyntaxToken_t token);
	SHARD_API shard_status_t shard_ArgumentsListSyntax_set_open_token(shard_ArgumentsListSyntax_t self, shard_SyntaxToken_t token);
	SHARD_API shard_status_t shard_ArrayTypeSyntax_ArrayTypeSyntax_create(shard_SyntaxNode_t parent, shard_ArrayTypeSyntax_t* out_handle);
	SHARD_API void shard_ArrayTypeSyntax_ArrayTypeSyntax_destroy(shard_ArrayTypeSyntax_t self);
	SHARD_API shard_status_t shard_ArrayTypeSyntax_accept(shard_ArrayTypeSyntax_t self, shard_SyntaxVisitor_t visitor);
	SHARD_API shard_status_t shard_ArrayTypeSyntax_get_close_bracket(shard_ArrayTypeSyntax_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_status_t shard_ArrayTypeSyntax_get_location(shard_ArrayTypeSyntax_t self, shard_TextLocation_t* out_value);
	SHARD_API shard_status_t shard_ArrayTypeSyntax_get_open_bracket(shard_ArrayTypeSyntax_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_status_t shard_ArrayTypeSyntax_get_qualifier(shard_ArrayTypeSyntax_t self, wchar_t* buffer, size_t buffer_len, size_t* out_len);
	SHARD_API shard_TypeSyntax_t shard_ArrayTypeSyntax_get_underlaying_type(shard_ArrayTypeSyntax_t self);
	SHARD_API shard_status_t shard_ArrayTypeSyntax_set_close_bracket(shard_ArrayTypeSyntax_t self, shard_SyntaxToken_t token);
	SHARD_API shard_status_t shard_ArrayTypeSyntax_set_open_bracket(shard_ArrayTypeSyntax_t self, shard_SyntaxToken_t token);
	SHARD_API shard_status_t shard_ArrayTypeSyntax_set_underlaying_type(shard_ArrayTypeSyntax_t self, shard_TypeSyntax_t underlayingType);
	SHARD_API shard_status_t shard_ArrowClauseSyntax_ArrowClauseSyntax_create(shard_SyntaxNode_t parent, shard_ArrowClauseSyntax_t* out_handle);
	SHARD_API void shard_ArrowClauseSyntax_ArrowClauseSyntax_destroy(shard_ArrowClauseSyntax_t self);
	SHARD_API shard_status_t shard_ArrowClauseSyntax_accept(shard_ArrowClauseSyntax_t self, shard_SyntaxVisitor_t visitor);
	SHARD_API shard_status_t shard_ArrowClauseSyntax_get_arrow_token(shard_ArrowClauseSyntax_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_ExpressionSyntax_t shard_ArrowClauseSyntax_get_expression(shard_ArrowClauseSyntax_t self);
	SHARD_API shard_status_t shard_ArrowClauseSyntax_get_location(shard_ArrowClauseSyntax_t self, shard_TextLocation_t* out_value);
	SHARD_API shard_status_t shard_ArrowClauseSyntax_set_arrow_token(shard_ArrowClauseSyntax_t self, shard_SyntaxToken_t token);
	SHARD_API shard_status_t shard_ArrowClauseSyntax_set_expression(shard_ArrowClauseSyntax_t self, shard_ExpressionSyntax_t expression);
	SHARD_API shard_status_t shard_AttributeSyntax_AttributeSyntax_create(shard_SyntaxNode_t parent, shard_AttributeSyntax_t* out_handle);
	SHARD_API void shard_AttributeSyntax_AttributeSyntax_destroy(shard_AttributeSyntax_t self);
	SHARD_API shard_status_t shard_AttributeSyntax_accept(shard_AttributeSyntax_t self, shard_SyntaxVisitor_t visitor);
	SHARD_API shard_status_t shard_AttributeSyntax_get_arguments(shard_AttributeSyntax_t self, void** out_value);
	SHARD_API shard_status_t shard_AttributeSyntax_get_close_bracket(shard_AttributeSyntax_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_status_t shard_AttributeSyntax_get_close_curl(shard_AttributeSyntax_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_status_t shard_AttributeSyntax_get_location(shard_AttributeSyntax_t self, shard_TextLocation_t* out_value);
	SHARD_API shard_status_t shard_AttributeSyntax_get_name(shard_AttributeSyntax_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_status_t shard_AttributeSyntax_get_open_bracket(shard_AttributeSyntax_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_status_t shard_AttributeSyntax_get_open_curl(shard_AttributeSyntax_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_status_t shard_AttributeSyntax_set_arguments(shard_AttributeSyntax_t self, const shard_SyntaxToken_t* arguments, size_t arguments_count);
	SHARD_API shard_status_t shard_AttributeSyntax_set_close_bracket(shard_AttributeSyntax_t self, shard_SyntaxToken_t token);
	SHARD_API shard_status_t shard_AttributeSyntax_set_close_curl(shard_AttributeSyntax_t self, shard_SyntaxToken_t token);
	SHARD_API shard_status_t shard_AttributeSyntax_set_name(shard_AttributeSyntax_t self, shard_SyntaxToken_t token);
	SHARD_API shard_status_t shard_AttributeSyntax_set_open_bracket(shard_AttributeSyntax_t self, shard_SyntaxToken_t token);
	SHARD_API shard_status_t shard_AttributeSyntax_set_open_curl(shard_AttributeSyntax_t self, shard_SyntaxToken_t token);
	SHARD_API shard_status_t shard_AttributesListSyntax_AttributesListSyntax_create(shard_SyntaxNode_t parent, shard_AttributesListSyntax_t* out_handle);
	SHARD_API void shard_AttributesListSyntax_AttributesListSyntax_destroy(shard_AttributesListSyntax_t self);
	SHARD_API shard_status_t shard_AttributesListSyntax_accept(shard_AttributesListSyntax_t self, shard_SyntaxVisitor_t visitor);
	SHARD_API shard_status_t shard_AttributesListSyntax_get_attributes(shard_AttributesListSyntax_t self, shard_AttributeSyntax_t* buffer, size_t buffer_len, size_t* out_len);
	SHARD_API shard_status_t shard_AttributesListSyntax_get_close_token(shard_AttributesListSyntax_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_status_t shard_AttributesListSyntax_get_location(shard_AttributesListSyntax_t self, shard_TextLocation_t* out_value);
	SHARD_API shard_status_t shard_AttributesListSyntax_get_open_token(shard_AttributesListSyntax_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_status_t shard_AttributesListSyntax_set_attributes(shard_AttributesListSyntax_t self, shard_AttributeSyntax_t* attributes, size_t attributes_count);
	SHARD_API shard_status_t shard_AttributesListSyntax_set_close_token(shard_AttributesListSyntax_t self, shard_SyntaxToken_t token);
	SHARD_API shard_status_t shard_AttributesListSyntax_set_open_token(shard_AttributesListSyntax_t self, shard_SyntaxToken_t token);
	SHARD_API shard_status_t shard_AwaitExpressionSyntax_AwaitExpressionSyntax_create(shard_SyntaxNode_t parent, shard_AwaitExpressionSyntax_t* out_handle);
	SHARD_API void shard_AwaitExpressionSyntax_AwaitExpressionSyntax_destroy(shard_AwaitExpressionSyntax_t self);
	SHARD_API shard_status_t shard_AwaitExpressionSyntax_accept(shard_AwaitExpressionSyntax_t self, shard_SyntaxVisitor_t visitor);
	SHARD_API shard_status_t shard_AwaitExpressionSyntax_get_await_keyword(shard_AwaitExpressionSyntax_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_ExpressionSyntax_t shard_AwaitExpressionSyntax_get_expression(shard_AwaitExpressionSyntax_t self);
	SHARD_API shard_status_t shard_AwaitExpressionSyntax_get_location(shard_AwaitExpressionSyntax_t self, shard_TextLocation_t* out_value);
	SHARD_API shard_status_t shard_AwaitExpressionSyntax_set_await_keyword(shard_AwaitExpressionSyntax_t self, shard_SyntaxToken_t token);
	SHARD_API shard_status_t shard_AwaitExpressionSyntax_set_expression(shard_AwaitExpressionSyntax_t self, shard_ExpressionSyntax_t expression);
	SHARD_API shard_status_t shard_BaseTypesListSyntax_BaseTypesListSyntax_create(shard_SyntaxNode_t parent, shard_BaseTypesListSyntax_t* out_handle);
	SHARD_API void shard_BaseTypesListSyntax_BaseTypesListSyntax_destroy(shard_BaseTypesListSyntax_t self);
	SHARD_API shard_status_t shard_BaseTypesListSyntax_accept(shard_BaseTypesListSyntax_t self, shard_SyntaxVisitor_t visitor);
	SHARD_API shard_status_t shard_BaseTypesListSyntax_get_location(shard_BaseTypesListSyntax_t self, shard_TextLocation_t* out_value);
	SHARD_API shard_status_t shard_BaseTypesListSyntax_get_types(shard_BaseTypesListSyntax_t self, shard_TypeSyntax_t* buffer, size_t buffer_len, size_t* out_len);
	SHARD_API shard_status_t shard_BaseTypesListSyntax_set_types(shard_BaseTypesListSyntax_t self, shard_TypeSyntax_t* types, size_t types_count);
	SHARD_API shard_status_t shard_BinaryExpressionSyntax_BinaryExpressionSyntax_create(shard_SyntaxNode_t parent, shard_BinaryExpressionSyntax_t* out_handle);
	SHARD_API void shard_BinaryExpressionSyntax_BinaryExpressionSyntax_destroy(shard_BinaryExpressionSyntax_t self);
	SHARD_API shard_status_t shard_BinaryExpressionSyntax_accept(shard_BinaryExpressionSyntax_t self, shard_SyntaxVisitor_t visitor);
	SHARD_API shard_ExpressionSyntax_t shard_BinaryExpressionSyntax_get_left(shard_BinaryExpressionSyntax_t self);
	SHARD_API shard_status_t shard_BinaryExpressionSyntax_get_location(shard_BinaryExpressionSyntax_t self, shard_TextLocation_t* out_value);
	SHARD_API shard_status_t shard_BinaryExpressionSyntax_get_operator_token(shard_BinaryExpressionSyntax_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_ExpressionSyntax_t shard_BinaryExpressionSyntax_get_right(shard_BinaryExpressionSyntax_t self);
	SHARD_API shard_status_t shard_BinaryExpressionSyntax_set_left(shard_BinaryExpressionSyntax_t self, shard_ExpressionSyntax_t left);
	SHARD_API shard_status_t shard_BinaryExpressionSyntax_set_operator_token(shard_BinaryExpressionSyntax_t self, shard_SyntaxToken_t token);
	SHARD_API shard_status_t shard_BinaryExpressionSyntax_set_right(shard_BinaryExpressionSyntax_t self, shard_ExpressionSyntax_t right);
	SHARD_API shard_status_t shard_BlockSyntax_BlockSyntax_create(shard_SyntaxKind_t kind, shard_SyntaxNode_t parent, shard_BlockSyntax_t* out_handle);
	SHARD_API void shard_BlockSyntax_BlockSyntax_destroy(shard_BlockSyntax_t self);
	SHARD_API shard_status_t shard_BreakStatementSyntax_BreakStatementSyntax_create(shard_SyntaxNode_t parent, shard_BreakStatementSyntax_t* out_handle);
	SHARD_API void shard_BreakStatementSyntax_BreakStatementSyntax_destroy(shard_BreakStatementSyntax_t self);
	SHARD_API shard_status_t shard_BreakStatementSyntax_accept(shard_BreakStatementSyntax_t self, shard_SyntaxVisitor_t visitor);
	SHARD_API shard_status_t shard_BreakStatementSyntax_get_break_keyword(shard_BreakStatementSyntax_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_status_t shard_BreakStatementSyntax_get_location(shard_BreakStatementSyntax_t self, shard_TextLocation_t* out_value);
	SHARD_API shard_status_t shard_BreakStatementSyntax_get_semicolon(shard_BreakStatementSyntax_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_status_t shard_BreakStatementSyntax_get_tag(shard_BreakStatementSyntax_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_status_t shard_BreakStatementSyntax_set_break_keyword(shard_BreakStatementSyntax_t self, shard_SyntaxToken_t token);
	SHARD_API shard_status_t shard_BreakStatementSyntax_set_semicolon(shard_BreakStatementSyntax_t self, shard_SyntaxToken_t token);
	SHARD_API shard_status_t shard_BreakStatementSyntax_set_tag(shard_BreakStatementSyntax_t self, shard_SyntaxToken_t token);
	SHARD_API shard_status_t shard_CastExpressionSyntax_CastExpressionSyntax_create(shard_SyntaxNode_t parent, shard_CastExpressionSyntax_t* out_handle);
	SHARD_API void shard_CastExpressionSyntax_CastExpressionSyntax_destroy(shard_CastExpressionSyntax_t self);
	SHARD_API shard_status_t shard_CastExpressionSyntax_accept(shard_CastExpressionSyntax_t self, shard_SyntaxVisitor_t visitor);
	SHARD_API shard_ExpressionSyntax_t shard_CastExpressionSyntax_get_expression(shard_CastExpressionSyntax_t self);
	SHARD_API shard_status_t shard_CastExpressionSyntax_get_location(shard_CastExpressionSyntax_t self, shard_TextLocation_t* out_value);
	SHARD_API shard_status_t shard_CastExpressionSyntax_get_operator_token(shard_CastExpressionSyntax_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_TypeSyntax_t shard_CastExpressionSyntax_get_target_type(shard_CastExpressionSyntax_t self);
	SHARD_API shard_status_t shard_CastExpressionSyntax_set_expression(shard_CastExpressionSyntax_t self, shard_ExpressionSyntax_t expression);
	SHARD_API shard_status_t shard_CastExpressionSyntax_set_operator_token(shard_CastExpressionSyntax_t self, shard_SyntaxToken_t token);
	SHARD_API shard_status_t shard_CastExpressionSyntax_set_target_type(shard_CastExpressionSyntax_t self, shard_TypeSyntax_t targetType);
	SHARD_API shard_status_t shard_CatchClauseSyntax_CatchClauseSyntax_create(shard_SyntaxNode_t parent, shard_CatchClauseSyntax_t* out_handle);
	SHARD_API void shard_CatchClauseSyntax_CatchClauseSyntax_destroy(shard_CatchClauseSyntax_t self);
	SHARD_API shard_status_t shard_CatchClauseSyntax_accept(shard_CatchClauseSyntax_t self, shard_SyntaxVisitor_t visitor);
	SHARD_API shard_StatementsBlockSyntax_t shard_CatchClauseSyntax_get_body(shard_CatchClauseSyntax_t self);
	SHARD_API shard_status_t shard_CatchClauseSyntax_get_catch_keyword(shard_CatchClauseSyntax_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_status_t shard_CatchClauseSyntax_get_colon(shard_CatchClauseSyntax_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_TypeSyntax_t shard_CatchClauseSyntax_get_exception_type(shard_CatchClauseSyntax_t self);
	SHARD_API shard_status_t shard_CatchClauseSyntax_get_identifier(shard_CatchClauseSyntax_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_status_t shard_CatchClauseSyntax_get_location(shard_CatchClauseSyntax_t self, shard_TextLocation_t* out_value);
	SHARD_API shard_status_t shard_CatchClauseSyntax_set_body(shard_CatchClauseSyntax_t self, shard_StatementsBlockSyntax_t body);
	SHARD_API shard_status_t shard_CatchClauseSyntax_set_catch_keyword(shard_CatchClauseSyntax_t self, shard_SyntaxToken_t token);
	SHARD_API shard_status_t shard_CatchClauseSyntax_set_colon(shard_CatchClauseSyntax_t self, shard_SyntaxToken_t token);
	SHARD_API shard_status_t shard_CatchClauseSyntax_set_exception_type(shard_CatchClauseSyntax_t self, shard_TypeSyntax_t exceptionType);
	SHARD_API shard_status_t shard_CatchClauseSyntax_set_identifier(shard_CatchClauseSyntax_t self, shard_SyntaxToken_t token);
	SHARD_API shard_status_t shard_CollectionExpressionSyntax_CollectionExpressionSyntax_create(shard_SyntaxNode_t parent, shard_CollectionExpressionSyntax_t* out_handle);
	SHARD_API void shard_CollectionExpressionSyntax_CollectionExpressionSyntax_destroy(shard_CollectionExpressionSyntax_t self);
	SHARD_API shard_status_t shard_CollectionExpressionSyntax_accept(shard_CollectionExpressionSyntax_t self, shard_SyntaxVisitor_t visitor);
	SHARD_API shard_status_t shard_CollectionExpressionSyntax_get_close_bracket(shard_CollectionExpressionSyntax_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_status_t shard_CollectionExpressionSyntax_get_location(shard_CollectionExpressionSyntax_t self, shard_TextLocation_t* out_value);
	SHARD_API shard_status_t shard_CollectionExpressionSyntax_get_open_bracket(shard_CollectionExpressionSyntax_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_status_t shard_CollectionExpressionSyntax_get_values(shard_CollectionExpressionSyntax_t self, shard_ExpressionSyntax_t* buffer, size_t buffer_len, size_t* out_len);
	SHARD_API shard_status_t shard_CollectionExpressionSyntax_set_close_bracket(shard_CollectionExpressionSyntax_t self, shard_SyntaxToken_t token);
	SHARD_API shard_status_t shard_CollectionExpressionSyntax_set_open_bracket(shard_CollectionExpressionSyntax_t self, shard_SyntaxToken_t token);
	SHARD_API shard_status_t shard_CollectionExpressionSyntax_set_values(shard_CollectionExpressionSyntax_t self, shard_ExpressionSyntax_t* values, size_t values_count);
	SHARD_API shard_status_t shard_ConditionalClauseBaseSyntax_ConditionalClauseBaseSyntax_create(shard_SyntaxKind_t kind, shard_SyntaxNode_t parent, shard_ConditionalClauseBaseSyntax_t* out_handle);
	SHARD_API void shard_ConditionalClauseBaseSyntax_ConditionalClauseBaseSyntax_destroy(shard_ConditionalClauseBaseSyntax_t self);
	SHARD_API shard_StatementsBlockSyntax_t shard_ConditionalClauseBaseSyntax_get_block(shard_ConditionalClauseBaseSyntax_t self);
	SHARD_API shard_ConditionalClauseBaseSyntax_t shard_ConditionalClauseBaseSyntax_get_next(shard_ConditionalClauseBaseSyntax_t self);
	SHARD_API shard_status_t shard_ConditionalClauseBaseSyntax_set_block(shard_ConditionalClauseBaseSyntax_t self, shard_StatementsBlockSyntax_t block_);
	SHARD_API shard_status_t shard_ConditionalClauseBaseSyntax_set_next(shard_ConditionalClauseBaseSyntax_t self, shard_ConditionalClauseBaseSyntax_t next);
	SHARD_API shard_status_t shard_ConditionalClauseSyntax_ConditionalClauseSyntax_create(shard_SyntaxKind_t kind, shard_SyntaxNode_t parent, shard_ConditionalClauseSyntax_t* out_handle);
	SHARD_API void shard_ConditionalClauseSyntax_ConditionalClauseSyntax_destroy(shard_ConditionalClauseSyntax_t self);
	SHARD_API shard_ExpressionSyntax_t shard_ConditionalClauseSyntax_get_condition(shard_ConditionalClauseSyntax_t self);
	SHARD_API shard_status_t shard_ConditionalClauseSyntax_set_condition(shard_ConditionalClauseSyntax_t self, shard_ExpressionSyntax_t condition);
	SHARD_API shard_status_t shard_ConstructorDeclarationSyntax_ConstructorDeclarationSyntax_create(shard_SyntaxNode_t parent, shard_ConstructorDeclarationSyntax_t* out_handle);
	SHARD_API void shard_ConstructorDeclarationSyntax_ConstructorDeclarationSyntax_destroy(shard_ConstructorDeclarationSyntax_t self);
	SHARD_API shard_status_t shard_ConstructorDeclarationSyntax_accept(shard_ConstructorDeclarationSyntax_t self, shard_SyntaxVisitor_t visitor);
	SHARD_API shard_BlockSyntax_t shard_ConstructorDeclarationSyntax_get_body(shard_ConstructorDeclarationSyntax_t self);
	SHARD_API shard_status_t shard_ConstructorDeclarationSyntax_get_location(shard_ConstructorDeclarationSyntax_t self, shard_TextLocation_t* out_value);
	SHARD_API shard_ParametersListSyntax_t shard_ConstructorDeclarationSyntax_get_parameters_list(shard_ConstructorDeclarationSyntax_t self);
	SHARD_API shard_status_t shard_ConstructorDeclarationSyntax_get_semicolon(shard_ConstructorDeclarationSyntax_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_status_t shard_ConstructorDeclarationSyntax_set_body(shard_ConstructorDeclarationSyntax_t self, shard_BlockSyntax_t body);
	SHARD_API shard_status_t shard_ConstructorDeclarationSyntax_set_parameters_list(shard_ConstructorDeclarationSyntax_t self, shard_ParametersListSyntax_t parametersList);
	SHARD_API shard_status_t shard_ConstructorDeclarationSyntax_set_semicolon(shard_ConstructorDeclarationSyntax_t self, shard_SyntaxToken_t token);
	SHARD_API shard_status_t shard_ContinueStatementSyntax_ContinueStatementSyntax_create(shard_SyntaxNode_t parent, shard_ContinueStatementSyntax_t* out_handle);
	SHARD_API void shard_ContinueStatementSyntax_ContinueStatementSyntax_destroy(shard_ContinueStatementSyntax_t self);
	SHARD_API shard_status_t shard_ContinueStatementSyntax_accept(shard_ContinueStatementSyntax_t self, shard_SyntaxVisitor_t visitor);
	SHARD_API shard_status_t shard_ContinueStatementSyntax_get_continue_keyword(shard_ContinueStatementSyntax_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_status_t shard_ContinueStatementSyntax_get_location(shard_ContinueStatementSyntax_t self, shard_TextLocation_t* out_value);
	SHARD_API shard_status_t shard_ContinueStatementSyntax_get_semicolon(shard_ContinueStatementSyntax_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_status_t shard_ContinueStatementSyntax_get_tag(shard_ContinueStatementSyntax_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_status_t shard_ContinueStatementSyntax_set_continue_keyword(shard_ContinueStatementSyntax_t self, shard_SyntaxToken_t token);
	SHARD_API shard_status_t shard_ContinueStatementSyntax_set_semicolon(shard_ContinueStatementSyntax_t self, shard_SyntaxToken_t token);
	SHARD_API shard_status_t shard_ContinueStatementSyntax_set_tag(shard_ContinueStatementSyntax_t self, shard_SyntaxToken_t token);
	SHARD_API shard_status_t shard_DefaultExpressionSyntax_DefaultExpressionSyntax_create(shard_SyntaxNode_t parent, shard_DefaultExpressionSyntax_t* out_handle);
	SHARD_API void shard_DefaultExpressionSyntax_DefaultExpressionSyntax_destroy(shard_DefaultExpressionSyntax_t self);
	SHARD_API shard_status_t shard_DefaultExpressionSyntax_accept(shard_DefaultExpressionSyntax_t self, shard_SyntaxVisitor_t visitor);
	SHARD_API shard_status_t shard_DefaultExpressionSyntax_get_default_keyword(shard_DefaultExpressionSyntax_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_status_t shard_DefaultExpressionSyntax_get_location(shard_DefaultExpressionSyntax_t self, shard_TextLocation_t* out_value);
	SHARD_API shard_TypeSyntax_t shard_DefaultExpressionSyntax_get_type(shard_DefaultExpressionSyntax_t self);
	SHARD_API shard_status_t shard_DefaultExpressionSyntax_set_default_keyword(shard_DefaultExpressionSyntax_t self, shard_SyntaxToken_t token);
	SHARD_API shard_status_t shard_DefaultExpressionSyntax_set_type(shard_DefaultExpressionSyntax_t self, shard_TypeSyntax_t type);
	SHARD_API shard_status_t shard_DeferBlockSyntax_DeferBlockSyntax_create(shard_SyntaxNode_t parent, shard_DeferBlockSyntax_t* out_handle);
	SHARD_API void shard_DeferBlockSyntax_DeferBlockSyntax_destroy(shard_DeferBlockSyntax_t self);
	SHARD_API shard_status_t shard_DeferBlockSyntax_accept(shard_DeferBlockSyntax_t self, shard_SyntaxVisitor_t visitor);
	SHARD_API shard_StatementsBlockSyntax_t shard_DeferBlockSyntax_get_block(shard_DeferBlockSyntax_t self);
	SHARD_API shard_status_t shard_DeferBlockSyntax_get_defer_keyword(shard_DeferBlockSyntax_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_status_t shard_DeferBlockSyntax_get_location(shard_DeferBlockSyntax_t self, shard_TextLocation_t* out_value);
	SHARD_API shard_status_t shard_DeferBlockSyntax_set_block(shard_DeferBlockSyntax_t self, shard_StatementsBlockSyntax_t block_);
	SHARD_API shard_status_t shard_DeferBlockSyntax_set_defer_keyword(shard_DeferBlockSyntax_t self, shard_SyntaxToken_t token);
	SHARD_API shard_status_t shard_DeferStatementSyntax_DeferStatementSyntax_create(shard_SyntaxNode_t parent, shard_DeferStatementSyntax_t* out_handle);
	SHARD_API void shard_DeferStatementSyntax_DeferStatementSyntax_destroy(shard_DeferStatementSyntax_t self);
	SHARD_API shard_status_t shard_DeferStatementSyntax_accept(shard_DeferStatementSyntax_t self, shard_SyntaxVisitor_t visitor);
	SHARD_API shard_status_t shard_DeferStatementSyntax_get_defer_keyword(shard_DeferStatementSyntax_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_ExpressionSyntax_t shard_DeferStatementSyntax_get_expression(shard_DeferStatementSyntax_t self);
	SHARD_API shard_status_t shard_DeferStatementSyntax_get_location(shard_DeferStatementSyntax_t self, shard_TextLocation_t* out_value);
	SHARD_API shard_status_t shard_DeferStatementSyntax_get_semicolon(shard_DeferStatementSyntax_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_status_t shard_DeferStatementSyntax_set_defer_keyword(shard_DeferStatementSyntax_t self, shard_SyntaxToken_t token);
	SHARD_API shard_status_t shard_DeferStatementSyntax_set_expression(shard_DeferStatementSyntax_t self, shard_ExpressionSyntax_t expression);
	SHARD_API shard_status_t shard_DeferStatementSyntax_set_semicolon(shard_DeferStatementSyntax_t self, shard_SyntaxToken_t token);
	SHARD_API shard_status_t shard_DeferVariableSyntax_DeferVariableSyntax_create(shard_SyntaxNode_t parent, shard_DeferVariableSyntax_t* out_handle);
	SHARD_API void shard_DeferVariableSyntax_DeferVariableSyntax_destroy(shard_DeferVariableSyntax_t self);
	SHARD_API shard_status_t shard_DeferVariableSyntax_accept(shard_DeferVariableSyntax_t self, shard_SyntaxVisitor_t visitor);
	SHARD_API shard_status_t shard_DeferVariableSyntax_get_defer_keyword(shard_DeferVariableSyntax_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_status_t shard_DeferVariableSyntax_get_location(shard_DeferVariableSyntax_t self, shard_TextLocation_t* out_value);
	SHARD_API shard_VariableStatementSyntax_t shard_DeferVariableSyntax_get_variable(shard_DeferVariableSyntax_t self);
	SHARD_API shard_status_t shard_DeferVariableSyntax_set_defer_keyword(shard_DeferVariableSyntax_t self, shard_SyntaxToken_t token);
	SHARD_API shard_status_t shard_DeferVariableSyntax_set_variable(shard_DeferVariableSyntax_t self, shard_VariableStatementSyntax_t variable);
	SHARD_API shard_status_t shard_DelegateDeclarationSyntax_DelegateDeclarationSyntax_create(shard_SyntaxNode_t parent, shard_DelegateDeclarationSyntax_t* out_handle);
	SHARD_API void shard_DelegateDeclarationSyntax_DelegateDeclarationSyntax_destroy(shard_DelegateDeclarationSyntax_t self);
	SHARD_API shard_status_t shard_DelegateDeclarationSyntax_accept(shard_DelegateDeclarationSyntax_t self, shard_SyntaxVisitor_t visitor);
	SHARD_API shard_status_t shard_DelegateDeclarationSyntax_get_location(shard_DelegateDeclarationSyntax_t self, shard_TextLocation_t* out_value);
	SHARD_API shard_ParametersListSyntax_t shard_DelegateDeclarationSyntax_get_parameters_list(shard_DelegateDeclarationSyntax_t self);
	SHARD_API shard_TypeSyntax_t shard_DelegateDeclarationSyntax_get_return_type(shard_DelegateDeclarationSyntax_t self);
	SHARD_API shard_status_t shard_DelegateDeclarationSyntax_get_semicolon(shard_DelegateDeclarationSyntax_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_status_t shard_DelegateDeclarationSyntax_set_parameters_list(shard_DelegateDeclarationSyntax_t self, shard_ParametersListSyntax_t parametersList);
	SHARD_API shard_status_t shard_DelegateDeclarationSyntax_set_return_type(shard_DelegateDeclarationSyntax_t self, shard_TypeSyntax_t returnType);
	SHARD_API shard_status_t shard_DelegateDeclarationSyntax_set_semicolon(shard_DelegateDeclarationSyntax_t self, shard_SyntaxToken_t token);
	SHARD_API int shard_DiagnosticSeverity(int value);
	SHARD_API shard_status_t shard_Diagnostic_Diagnostic_create_by_overload_with_wstring(shard_TextLocation_t location, shard_SyntaxToken_t token, shard_DiagnosticSeverity_t severity, const void* description, shard_Diagnostic_t* out_handle);
	SHARD_API shard_status_t shard_Diagnostic_Diagnostic_create_by_syntax_token(shard_SyntaxToken_t token, shard_DiagnosticSeverity_t severity, const void* description, shard_Diagnostic_t* out_handle);
	SHARD_API shard_status_t shard_Diagnostic_Diagnostic_create_by_text_location(shard_TextLocation_t location, shard_DiagnosticSeverity_t severity, const void* description, shard_Diagnostic_t* out_handle);
	SHARD_API void shard_Diagnostic_Diagnostic_destroy(shard_Diagnostic_t self);
	SHARD_API shard_status_t shard_Diagnostic_get_blame_token(shard_Diagnostic_t self, shard_SyntaxToken_t* out_value);
	SHARD_API const wchar_t* shard_Diagnostic_get_description(shard_Diagnostic_t self);
	SHARD_API shard_status_t shard_Diagnostic_get_location(shard_Diagnostic_t self, shard_TextLocation_t* out_value);
	SHARD_API shard_DiagnosticSeverity_t shard_Diagnostic_get_severity(shard_Diagnostic_t self);
	SHARD_API shard_status_t shard_DiagnosticsContext_DiagnosticsContext_create(shard_DiagnosticsContext_t* out_handle);
	SHARD_API void shard_DiagnosticsContext_DiagnosticsContext_destroy(shard_DiagnosticsContext_t self);
	SHARD_API shard_status_t shard_DiagnosticsContext_get_diagnostics(shard_DiagnosticsContext_t self, void** out_value);
	SHARD_API int shard_DiagnosticsContext_has_errors(shard_DiagnosticsContext_t self);
	SHARD_API int shard_DiagnosticsContext_has_warns(shard_DiagnosticsContext_t self);
	SHARD_API shard_status_t shard_DiagnosticsContext_report_error_by_syntax_token_and_string_t(shard_DiagnosticsContext_t self, shard_SyntaxToken_t token, const wchar_t* description);
	SHARD_API shard_status_t shard_DiagnosticsContext_report_error_by_syntax_token_and_wstring(shard_DiagnosticsContext_t self, shard_SyntaxToken_t token, const void* description);
	SHARD_API shard_status_t shard_DiagnosticsContext_report_error_by_text_location_and_string_t(shard_DiagnosticsContext_t self, shard_TextLocation_t location, const wchar_t* description);
	SHARD_API shard_status_t shard_DiagnosticsContext_report_error_by_text_location_and_wstring(shard_DiagnosticsContext_t self, shard_TextLocation_t location, const void* description);
	SHARD_API shard_status_t shard_DiagnosticsContext_report_info_by_syntax_token_and_string_t(shard_DiagnosticsContext_t self, shard_SyntaxToken_t token, const wchar_t* description);
	SHARD_API shard_status_t shard_DiagnosticsContext_report_info_by_syntax_token_and_wstring(shard_DiagnosticsContext_t self, shard_SyntaxToken_t token, const void* description);
	SHARD_API shard_status_t shard_DiagnosticsContext_report_info_by_text_location_and_string_t(shard_DiagnosticsContext_t self, shard_TextLocation_t location, const wchar_t* description);
	SHARD_API shard_status_t shard_DiagnosticsContext_report_info_by_text_location_and_wstring(shard_DiagnosticsContext_t self, shard_TextLocation_t location, const void* description);
	SHARD_API shard_status_t shard_DiagnosticsContext_report_warning_by_syntax_token_and_string_t(shard_DiagnosticsContext_t self, shard_SyntaxToken_t token, const wchar_t* description);
	SHARD_API shard_status_t shard_DiagnosticsContext_report_warning_by_syntax_token_and_wstring(shard_DiagnosticsContext_t self, shard_SyntaxToken_t token, const void* description);
	SHARD_API shard_status_t shard_DiagnosticsContext_report_warning_by_text_location_and_string_t(shard_DiagnosticsContext_t self, shard_TextLocation_t location, const wchar_t* description);
	SHARD_API shard_status_t shard_DiagnosticsContext_report_warning_by_text_location_and_wstring(shard_DiagnosticsContext_t self, shard_TextLocation_t location, const void* description);
	SHARD_API shard_status_t shard_DiagnosticsContext_reset(shard_DiagnosticsContext_t self);
	SHARD_API shard_status_t shard_DiagnosticsContext_write_diagnostic_pretty(shard_DiagnosticsContext_t self, void* out, shard_Diagnostic_t diagnostic);
	SHARD_API shard_status_t shard_DiagnosticsContext_write_diagnostics(shard_DiagnosticsContext_t self, void* out);
	SHARD_API shard_status_t shard_DiagnosticsContext_write_diagnostics_pretty(shard_DiagnosticsContext_t self, void* out);
	SHARD_API shard_status_t shard_ElseStatementSyntax_ElseStatementSyntax_create(shard_SyntaxNode_t parent, shard_ElseStatementSyntax_t* out_handle);
	SHARD_API void shard_ElseStatementSyntax_ElseStatementSyntax_destroy(shard_ElseStatementSyntax_t self);
	SHARD_API shard_status_t shard_ElseStatementSyntax_accept(shard_ElseStatementSyntax_t self, shard_SyntaxVisitor_t visitor);
	SHARD_API shard_status_t shard_ElseStatementSyntax_get_else_keyword(shard_ElseStatementSyntax_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_status_t shard_ElseStatementSyntax_get_location(shard_ElseStatementSyntax_t self, shard_TextLocation_t* out_value);
	SHARD_API shard_status_t shard_ElseStatementSyntax_set_else_keyword(shard_ElseStatementSyntax_t self, shard_SyntaxToken_t token);
	SHARD_API shard_status_t shard_EnumDeclarationSyntax_EnumDeclarationSyntax_create(shard_SyntaxNode_t parent, shard_EnumDeclarationSyntax_t* out_handle);
	SHARD_API void shard_EnumDeclarationSyntax_EnumDeclarationSyntax_destroy(shard_EnumDeclarationSyntax_t self);
	SHARD_API shard_status_t shard_EnumDeclarationSyntax_accept(shard_EnumDeclarationSyntax_t self, shard_SyntaxVisitor_t visitor);
	SHARD_API shard_status_t shard_EnumDeclarationSyntax_get_close_bracket(shard_EnumDeclarationSyntax_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_status_t shard_EnumDeclarationSyntax_get_colon(shard_EnumDeclarationSyntax_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_status_t shard_EnumDeclarationSyntax_get_fields(shard_EnumDeclarationSyntax_t self, shard_EnumFieldDeclarationSyntax_t* buffer, size_t buffer_len, size_t* out_len);
	SHARD_API int shard_EnumDeclarationSyntax_get_is_flags(shard_EnumDeclarationSyntax_t self);
	SHARD_API shard_status_t shard_EnumDeclarationSyntax_get_location(shard_EnumDeclarationSyntax_t self, shard_TextLocation_t* out_value);
	SHARD_API shard_status_t shard_EnumDeclarationSyntax_get_open_bracket(shard_EnumDeclarationSyntax_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_status_t shard_EnumDeclarationSyntax_get_semicolon(shard_EnumDeclarationSyntax_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_status_t shard_EnumDeclarationSyntax_get_underlying_type(shard_EnumDeclarationSyntax_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_status_t shard_EnumDeclarationSyntax_set_close_bracket(shard_EnumDeclarationSyntax_t self, shard_SyntaxToken_t token);
	SHARD_API shard_status_t shard_EnumDeclarationSyntax_set_colon(shard_EnumDeclarationSyntax_t self, shard_SyntaxToken_t token);
	SHARD_API shard_status_t shard_EnumDeclarationSyntax_set_fields(shard_EnumDeclarationSyntax_t self, shard_EnumFieldDeclarationSyntax_t* fields, size_t fields_count);
	SHARD_API shard_status_t shard_EnumDeclarationSyntax_set_is_flags(shard_EnumDeclarationSyntax_t self, int isFlags);
	SHARD_API shard_status_t shard_EnumDeclarationSyntax_set_open_bracket(shard_EnumDeclarationSyntax_t self, shard_SyntaxToken_t token);
	SHARD_API shard_status_t shard_EnumDeclarationSyntax_set_semicolon(shard_EnumDeclarationSyntax_t self, shard_SyntaxToken_t token);
	SHARD_API shard_status_t shard_EnumDeclarationSyntax_set_underlying_type(shard_EnumDeclarationSyntax_t self, shard_SyntaxToken_t token);
	SHARD_API shard_status_t shard_EnumFieldDeclarationSyntax_EnumFieldDeclarationSyntax_create(shard_SyntaxNode_t parent, shard_EnumFieldDeclarationSyntax_t* out_handle);
	SHARD_API void shard_EnumFieldDeclarationSyntax_EnumFieldDeclarationSyntax_destroy(shard_EnumFieldDeclarationSyntax_t self);
	SHARD_API shard_status_t shard_EnumFieldDeclarationSyntax_accept(shard_EnumFieldDeclarationSyntax_t self, shard_SyntaxVisitor_t visitor);
	SHARD_API shard_status_t shard_EnumFieldDeclarationSyntax_get_assign_token(shard_EnumFieldDeclarationSyntax_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_ExpressionSyntax_t shard_EnumFieldDeclarationSyntax_get_expression(shard_EnumFieldDeclarationSyntax_t self);
	SHARD_API shard_status_t shard_EnumFieldDeclarationSyntax_get_identifier(shard_EnumFieldDeclarationSyntax_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_status_t shard_EnumFieldDeclarationSyntax_get_location(shard_EnumFieldDeclarationSyntax_t self, shard_TextLocation_t* out_value);
	SHARD_API shard_status_t shard_EnumFieldDeclarationSyntax_set_assign_token(shard_EnumFieldDeclarationSyntax_t self, shard_SyntaxToken_t token);
	SHARD_API shard_status_t shard_EnumFieldDeclarationSyntax_set_expression(shard_EnumFieldDeclarationSyntax_t self, shard_ExpressionSyntax_t expression);
	SHARD_API shard_status_t shard_EnumFieldDeclarationSyntax_set_identifier(shard_EnumFieldDeclarationSyntax_t self, shard_SyntaxToken_t token);
	SHARD_API shard_status_t shard_ExpressionStatementSyntax_ExpressionStatementSyntax_create(shard_SyntaxNode_t parent, shard_ExpressionStatementSyntax_t* out_handle);
	SHARD_API void shard_ExpressionStatementSyntax_ExpressionStatementSyntax_destroy(shard_ExpressionStatementSyntax_t self);
	SHARD_API shard_status_t shard_ExpressionStatementSyntax_accept(shard_ExpressionStatementSyntax_t self, shard_SyntaxVisitor_t visitor);
	SHARD_API shard_ExpressionSyntax_t shard_ExpressionStatementSyntax_get_expression(shard_ExpressionStatementSyntax_t self);
	SHARD_API shard_status_t shard_ExpressionStatementSyntax_get_location(shard_ExpressionStatementSyntax_t self, shard_TextLocation_t* out_value);
	SHARD_API shard_status_t shard_ExpressionStatementSyntax_get_semicolon(shard_ExpressionStatementSyntax_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_status_t shard_ExpressionStatementSyntax_set_expression(shard_ExpressionStatementSyntax_t self, shard_ExpressionSyntax_t expression);
	SHARD_API shard_status_t shard_ExpressionStatementSyntax_set_semicolon(shard_ExpressionStatementSyntax_t self, shard_SyntaxToken_t token);
	SHARD_API shard_status_t shard_ExpressionSyntax_ExpressionSyntax_create(shard_SyntaxKind_t kind, shard_SyntaxNode_t parent, shard_ExpressionSyntax_t* out_handle);
	SHARD_API void shard_ExpressionSyntax_ExpressionSyntax_destroy(shard_ExpressionSyntax_t self);
	SHARD_API shard_status_t shard_FieldDeclarationSyntax_FieldDeclarationSyntax_create(shard_SyntaxNode_t parent, shard_FieldDeclarationSyntax_t* out_handle);
	SHARD_API void shard_FieldDeclarationSyntax_FieldDeclarationSyntax_destroy(shard_FieldDeclarationSyntax_t self);
	SHARD_API shard_status_t shard_FieldDeclarationSyntax_accept(shard_FieldDeclarationSyntax_t self, shard_SyntaxVisitor_t visitor);
	SHARD_API shard_status_t shard_FieldDeclarationSyntax_get_assign_token(shard_FieldDeclarationSyntax_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_status_t shard_FieldDeclarationSyntax_get_colon(shard_FieldDeclarationSyntax_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_ExpressionSyntax_t shard_FieldDeclarationSyntax_get_expression(shard_FieldDeclarationSyntax_t self);
	SHARD_API shard_status_t shard_FieldDeclarationSyntax_get_location(shard_FieldDeclarationSyntax_t self, shard_TextLocation_t* out_value);
	SHARD_API shard_status_t shard_FieldDeclarationSyntax_get_semicolon(shard_FieldDeclarationSyntax_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_TypeSyntax_t shard_FieldDeclarationSyntax_get_type(shard_FieldDeclarationSyntax_t self);
	SHARD_API shard_status_t shard_FieldDeclarationSyntax_set_assign_token(shard_FieldDeclarationSyntax_t self, shard_SyntaxToken_t token);
	SHARD_API shard_status_t shard_FieldDeclarationSyntax_set_colon(shard_FieldDeclarationSyntax_t self, shard_SyntaxToken_t token);
	SHARD_API shard_status_t shard_FieldDeclarationSyntax_set_expression(shard_FieldDeclarationSyntax_t self, shard_ExpressionSyntax_t expression);
	SHARD_API shard_status_t shard_FieldDeclarationSyntax_set_semicolon(shard_FieldDeclarationSyntax_t self, shard_SyntaxToken_t token);
	SHARD_API shard_status_t shard_FieldDeclarationSyntax_set_type(shard_FieldDeclarationSyntax_t self, shard_TypeSyntax_t type);
	SHARD_API shard_status_t shard_ForInStatementSyntax_ForInStatementSyntax_create(shard_SyntaxNode_t parent, shard_ForInStatementSyntax_t* out_handle);
	SHARD_API void shard_ForInStatementSyntax_ForInStatementSyntax_destroy(shard_ForInStatementSyntax_t self);
	SHARD_API shard_status_t shard_ForInStatementSyntax_accept(shard_ForInStatementSyntax_t self, shard_SyntaxVisitor_t visitor);
	SHARD_API shard_StatementsBlockSyntax_t shard_ForInStatementSyntax_get_block(shard_ForInStatementSyntax_t self);
	SHARD_API shard_status_t shard_ForInStatementSyntax_get_for_keyword(shard_ForInStatementSyntax_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_status_t shard_ForInStatementSyntax_get_identifier(shard_ForInStatementSyntax_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_status_t shard_ForInStatementSyntax_get_in_keyword(shard_ForInStatementSyntax_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_status_t shard_ForInStatementSyntax_get_location(shard_ForInStatementSyntax_t self, shard_TextLocation_t* out_value);
	SHARD_API shard_ExpressionSyntax_t shard_ForInStatementSyntax_get_range_expression(shard_ForInStatementSyntax_t self);
	SHARD_API shard_status_t shard_ForInStatementSyntax_set_block(shard_ForInStatementSyntax_t self, shard_StatementsBlockSyntax_t block_);
	SHARD_API shard_status_t shard_ForInStatementSyntax_set_for_keyword(shard_ForInStatementSyntax_t self, shard_SyntaxToken_t token);
	SHARD_API shard_status_t shard_ForInStatementSyntax_set_identifier(shard_ForInStatementSyntax_t self, shard_SyntaxToken_t token);
	SHARD_API shard_status_t shard_ForInStatementSyntax_set_in_keyword(shard_ForInStatementSyntax_t self, shard_SyntaxToken_t token);
	SHARD_API shard_status_t shard_ForInStatementSyntax_set_range_expression(shard_ForInStatementSyntax_t self, shard_ExpressionSyntax_t rangeExpression);
	SHARD_API shard_status_t shard_FunctionDeclarationSyntax_FunctionDeclarationSyntax_create(shard_SyntaxNode_t parent, shard_FunctionDeclarationSyntax_t* out_handle);
	SHARD_API void shard_FunctionDeclarationSyntax_FunctionDeclarationSyntax_destroy(shard_FunctionDeclarationSyntax_t self);
	SHARD_API shard_status_t shard_FunctionDeclarationSyntax_accept(shard_FunctionDeclarationSyntax_t self, shard_SyntaxVisitor_t visitor);
	SHARD_API shard_BlockSyntax_t shard_FunctionDeclarationSyntax_get_body(shard_FunctionDeclarationSyntax_t self);
	SHARD_API shard_status_t shard_FunctionDeclarationSyntax_get_location(shard_FunctionDeclarationSyntax_t self, shard_TextLocation_t* out_value);
	SHARD_API shard_ParametersListSyntax_t shard_FunctionDeclarationSyntax_get_parameters_list(shard_FunctionDeclarationSyntax_t self);
	SHARD_API shard_TypeSyntax_t shard_FunctionDeclarationSyntax_get_return_type(shard_FunctionDeclarationSyntax_t self);
	SHARD_API shard_status_t shard_FunctionDeclarationSyntax_set_body(shard_FunctionDeclarationSyntax_t self, shard_BlockSyntax_t body);
	SHARD_API shard_status_t shard_FunctionDeclarationSyntax_set_parameters_list(shard_FunctionDeclarationSyntax_t self, shard_ParametersListSyntax_t parametersList);
	SHARD_API shard_status_t shard_FunctionDeclarationSyntax_set_return_type(shard_FunctionDeclarationSyntax_t self, shard_TypeSyntax_t returnType);
	SHARD_API shard_status_t shard_GenericTypeSyntax_GenericTypeSyntax_create(shard_SyntaxNode_t parent, shard_GenericTypeSyntax_t* out_handle);
	SHARD_API void shard_GenericTypeSyntax_GenericTypeSyntax_destroy(shard_GenericTypeSyntax_t self);
	SHARD_API shard_status_t shard_GenericTypeSyntax_accept(shard_GenericTypeSyntax_t self, shard_SyntaxVisitor_t visitor);
	SHARD_API shard_status_t shard_GenericTypeSyntax_get_location(shard_GenericTypeSyntax_t self, shard_TextLocation_t* out_value);
	SHARD_API shard_status_t shard_GenericTypeSyntax_get_qualifier(shard_GenericTypeSyntax_t self, wchar_t* buffer, size_t buffer_len, size_t* out_len);
	SHARD_API shard_TypeArgumentsListSyntax_t shard_GenericTypeSyntax_get_type_arguments(shard_GenericTypeSyntax_t self);
	SHARD_API shard_TypeSyntax_t shard_GenericTypeSyntax_get_underlaying_type(shard_GenericTypeSyntax_t self);
	SHARD_API shard_status_t shard_GenericTypeSyntax_set_type_arguments(shard_GenericTypeSyntax_t self, shard_TypeArgumentsListSyntax_t typeArguments);
	SHARD_API shard_status_t shard_GenericTypeSyntax_set_underlaying_type(shard_GenericTypeSyntax_t self, shard_TypeSyntax_t underlayingType);
	SHARD_API shard_status_t shard_IdentifierNameTypeSyntax_IdentifierNameTypeSyntax_create(shard_SyntaxNode_t parent, shard_IdentifierNameTypeSyntax_t* out_handle);
	SHARD_API void shard_IdentifierNameTypeSyntax_IdentifierNameTypeSyntax_destroy(shard_IdentifierNameTypeSyntax_t self);
	SHARD_API shard_status_t shard_IdentifierNameTypeSyntax_accept(shard_IdentifierNameTypeSyntax_t self, shard_SyntaxVisitor_t visitor);
	SHARD_API shard_status_t shard_IdentifierNameTypeSyntax_get_identifier(shard_IdentifierNameTypeSyntax_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_status_t shard_IdentifierNameTypeSyntax_get_location(shard_IdentifierNameTypeSyntax_t self, shard_TextLocation_t* out_value);
	SHARD_API shard_status_t shard_IdentifierNameTypeSyntax_get_qualifier(shard_IdentifierNameTypeSyntax_t self, wchar_t* buffer, size_t buffer_len, size_t* out_len);
	SHARD_API shard_status_t shard_IdentifierNameTypeSyntax_set_identifier(shard_IdentifierNameTypeSyntax_t self, shard_SyntaxToken_t token);
	SHARD_API shard_status_t shard_IfExpressionSyntax_IfExpressionSyntax_create(shard_SyntaxNode_t parent, shard_IfExpressionSyntax_t* out_handle);
	SHARD_API void shard_IfExpressionSyntax_IfExpressionSyntax_destroy(shard_IfExpressionSyntax_t self);
	SHARD_API shard_status_t shard_IfExpressionSyntax_accept(shard_IfExpressionSyntax_t self, shard_SyntaxVisitor_t visitor);
	SHARD_API shard_ExpressionSyntax_t shard_IfExpressionSyntax_get_condition(shard_IfExpressionSyntax_t self);
	SHARD_API shard_ExpressionSyntax_t shard_IfExpressionSyntax_get_else_expression(shard_IfExpressionSyntax_t self);
	SHARD_API shard_status_t shard_IfExpressionSyntax_get_else_keyword(shard_IfExpressionSyntax_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_status_t shard_IfExpressionSyntax_get_if_keyword(shard_IfExpressionSyntax_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_status_t shard_IfExpressionSyntax_get_location(shard_IfExpressionSyntax_t self, shard_TextLocation_t* out_value);
	SHARD_API shard_ExpressionSyntax_t shard_IfExpressionSyntax_get_then_expression(shard_IfExpressionSyntax_t self);
	SHARD_API shard_status_t shard_IfExpressionSyntax_set_condition(shard_IfExpressionSyntax_t self, shard_ExpressionSyntax_t condition);
	SHARD_API shard_status_t shard_IfExpressionSyntax_set_else_expression(shard_IfExpressionSyntax_t self, shard_ExpressionSyntax_t elseExpression);
	SHARD_API shard_status_t shard_IfExpressionSyntax_set_else_keyword(shard_IfExpressionSyntax_t self, shard_SyntaxToken_t token);
	SHARD_API shard_status_t shard_IfExpressionSyntax_set_if_keyword(shard_IfExpressionSyntax_t self, shard_SyntaxToken_t token);
	SHARD_API shard_status_t shard_IfExpressionSyntax_set_then_expression(shard_IfExpressionSyntax_t self, shard_ExpressionSyntax_t thenExpression);
	SHARD_API shard_status_t shard_IfStatementSyntax_IfStatementSyntax_create(shard_SyntaxNode_t parent, shard_IfStatementSyntax_t* out_handle);
	SHARD_API void shard_IfStatementSyntax_IfStatementSyntax_destroy(shard_IfStatementSyntax_t self);
	SHARD_API shard_status_t shard_IfStatementSyntax_accept(shard_IfStatementSyntax_t self, shard_SyntaxVisitor_t visitor);
	SHARD_API shard_status_t shard_IfStatementSyntax_get_if_keyword(shard_IfStatementSyntax_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_status_t shard_IfStatementSyntax_get_location(shard_IfStatementSyntax_t self, shard_TextLocation_t* out_value);
	SHARD_API shard_status_t shard_IfStatementSyntax_set_if_keyword(shard_IfStatementSyntax_t self, shard_SyntaxToken_t token);
	SHARD_API shard_status_t shard_IndexatorDeclarationSyntax_IndexatorDeclarationSyntax_create(shard_SyntaxNode_t parent, shard_IndexatorDeclarationSyntax_t* out_handle);
	SHARD_API void shard_IndexatorDeclarationSyntax_IndexatorDeclarationSyntax_destroy(shard_IndexatorDeclarationSyntax_t self);
	SHARD_API shard_status_t shard_IndexatorDeclarationSyntax_accept(shard_IndexatorDeclarationSyntax_t self, shard_SyntaxVisitor_t visitor);
	SHARD_API shard_status_t shard_IndexatorDeclarationSyntax_get_arrow(shard_IndexatorDeclarationSyntax_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_status_t shard_IndexatorDeclarationSyntax_get_close_bracket(shard_IndexatorDeclarationSyntax_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_AccessorDeclarationSyntax_t shard_IndexatorDeclarationSyntax_get_getter(shard_IndexatorDeclarationSyntax_t self);
	SHARD_API shard_status_t shard_IndexatorDeclarationSyntax_get_location(shard_IndexatorDeclarationSyntax_t self, shard_TextLocation_t* out_value);
	SHARD_API shard_status_t shard_IndexatorDeclarationSyntax_get_open_bracket(shard_IndexatorDeclarationSyntax_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_ParametersListSyntax_t shard_IndexatorDeclarationSyntax_get_parameters_list(shard_IndexatorDeclarationSyntax_t self);
	SHARD_API shard_AccessorDeclarationSyntax_t shard_IndexatorDeclarationSyntax_get_setter(shard_IndexatorDeclarationSyntax_t self);
	SHARD_API shard_TypeSyntax_t shard_IndexatorDeclarationSyntax_get_type(shard_IndexatorDeclarationSyntax_t self);
	SHARD_API shard_status_t shard_IndexatorDeclarationSyntax_set_arrow(shard_IndexatorDeclarationSyntax_t self, shard_SyntaxToken_t token);
	SHARD_API shard_status_t shard_IndexatorDeclarationSyntax_set_close_bracket(shard_IndexatorDeclarationSyntax_t self, shard_SyntaxToken_t token);
	SHARD_API shard_status_t shard_IndexatorDeclarationSyntax_set_getter(shard_IndexatorDeclarationSyntax_t self, shard_AccessorDeclarationSyntax_t getter);
	SHARD_API shard_status_t shard_IndexatorDeclarationSyntax_set_open_bracket(shard_IndexatorDeclarationSyntax_t self, shard_SyntaxToken_t token);
	SHARD_API shard_status_t shard_IndexatorDeclarationSyntax_set_parameters_list(shard_IndexatorDeclarationSyntax_t self, shard_ParametersListSyntax_t parametersList);
	SHARD_API shard_status_t shard_IndexatorDeclarationSyntax_set_setter(shard_IndexatorDeclarationSyntax_t self, shard_AccessorDeclarationSyntax_t setter);
	SHARD_API shard_status_t shard_IndexatorDeclarationSyntax_set_type(shard_IndexatorDeclarationSyntax_t self, shard_TypeSyntax_t type);
	SHARD_API shard_status_t shard_IndexatorExpressionSyntax_IndexatorExpressionSyntax_create(shard_SyntaxNode_t parent, shard_IndexatorExpressionSyntax_t* out_handle);
	SHARD_API void shard_IndexatorExpressionSyntax_IndexatorExpressionSyntax_destroy(shard_IndexatorExpressionSyntax_t self);
	SHARD_API shard_status_t shard_IndexatorExpressionSyntax_accept(shard_IndexatorExpressionSyntax_t self, shard_SyntaxVisitor_t visitor);
	SHARD_API shard_ArgumentsListSyntax_t shard_IndexatorExpressionSyntax_get_arguments(shard_IndexatorExpressionSyntax_t self);
	SHARD_API shard_status_t shard_IndexatorExpressionSyntax_get_delimeter_token(shard_IndexatorExpressionSyntax_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_status_t shard_IndexatorExpressionSyntax_get_location(shard_IndexatorExpressionSyntax_t self, shard_TextLocation_t* out_value);
	SHARD_API shard_ExpressionSyntax_t shard_IndexatorExpressionSyntax_get_previous(shard_IndexatorExpressionSyntax_t self);
	SHARD_API shard_status_t shard_IndexatorExpressionSyntax_set_arguments(shard_IndexatorExpressionSyntax_t self, shard_ArgumentsListSyntax_t arguments);
	SHARD_API shard_status_t shard_IndexatorExpressionSyntax_set_delimeter_token(shard_IndexatorExpressionSyntax_t self, shard_SyntaxToken_t token);
	SHARD_API shard_status_t shard_IndexatorExpressionSyntax_set_previous(shard_IndexatorExpressionSyntax_t self, shard_ExpressionSyntax_t previous);
	SHARD_API shard_status_t shard_InterfaceDeclarationSyntax_InterfaceDeclarationSyntax_create(shard_SyntaxNode_t parent, shard_InterfaceDeclarationSyntax_t* out_handle);
	SHARD_API void shard_InterfaceDeclarationSyntax_InterfaceDeclarationSyntax_destroy(shard_InterfaceDeclarationSyntax_t self);
	SHARD_API shard_status_t shard_InterfaceDeclarationSyntax_accept(shard_InterfaceDeclarationSyntax_t self, shard_SyntaxVisitor_t visitor);
	SHARD_API shard_status_t shard_InterfaceDeclarationSyntax_get_location(shard_InterfaceDeclarationSyntax_t self, shard_TextLocation_t* out_value);
	SHARD_API shard_status_t shard_InvokationExpressionSyntax_InvokationExpressionSyntax_create(shard_SyntaxNode_t parent, shard_InvokationExpressionSyntax_t* out_handle);
	SHARD_API void shard_InvokationExpressionSyntax_InvokationExpressionSyntax_destroy(shard_InvokationExpressionSyntax_t self);
	SHARD_API shard_status_t shard_InvokationExpressionSyntax_accept(shard_InvokationExpressionSyntax_t self, shard_SyntaxVisitor_t visitor);
	SHARD_API shard_ArgumentsListSyntax_t shard_InvokationExpressionSyntax_get_arguments(shard_InvokationExpressionSyntax_t self);
	SHARD_API shard_status_t shard_InvokationExpressionSyntax_get_delimeter_token(shard_InvokationExpressionSyntax_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_status_t shard_InvokationExpressionSyntax_get_identifier(shard_InvokationExpressionSyntax_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_status_t shard_InvokationExpressionSyntax_get_location(shard_InvokationExpressionSyntax_t self, shard_TextLocation_t* out_value);
	SHARD_API shard_ExpressionSyntax_t shard_InvokationExpressionSyntax_get_previous(shard_InvokationExpressionSyntax_t self);
	SHARD_API shard_TypeArgumentsListSyntax_t shard_InvokationExpressionSyntax_get_type_arguments(shard_InvokationExpressionSyntax_t self);
	SHARD_API shard_status_t shard_InvokationExpressionSyntax_set_arguments(shard_InvokationExpressionSyntax_t self, shard_ArgumentsListSyntax_t arguments);
	SHARD_API shard_status_t shard_InvokationExpressionSyntax_set_delimeter_token(shard_InvokationExpressionSyntax_t self, shard_SyntaxToken_t token);
	SHARD_API shard_status_t shard_InvokationExpressionSyntax_set_identifier(shard_InvokationExpressionSyntax_t self, shard_SyntaxToken_t token);
	SHARD_API shard_status_t shard_InvokationExpressionSyntax_set_previous(shard_InvokationExpressionSyntax_t self, shard_ExpressionSyntax_t previous);
	SHARD_API shard_status_t shard_InvokationExpressionSyntax_set_type_arguments(shard_InvokationExpressionSyntax_t self, shard_TypeArgumentsListSyntax_t typeArguments);
	SHARD_API shard_status_t shard_IsExpressionSyntax_IsExpressionSyntax_create(shard_SyntaxNode_t parent, shard_IsExpressionSyntax_t* out_handle);
	SHARD_API void shard_IsExpressionSyntax_IsExpressionSyntax_destroy(shard_IsExpressionSyntax_t self);
	SHARD_API shard_status_t shard_IsExpressionSyntax_accept(shard_IsExpressionSyntax_t self, shard_SyntaxVisitor_t visitor);
	SHARD_API shard_ExpressionSyntax_t shard_IsExpressionSyntax_get_expression(shard_IsExpressionSyntax_t self);
	SHARD_API shard_status_t shard_IsExpressionSyntax_get_location(shard_IsExpressionSyntax_t self, shard_TextLocation_t* out_value);
	SHARD_API shard_status_t shard_IsExpressionSyntax_get_operator_token(shard_IsExpressionSyntax_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_TypeSyntax_t shard_IsExpressionSyntax_get_target_type(shard_IsExpressionSyntax_t self);
	SHARD_API shard_status_t shard_IsExpressionSyntax_set_expression(shard_IsExpressionSyntax_t self, shard_ExpressionSyntax_t expression);
	SHARD_API shard_status_t shard_IsExpressionSyntax_set_operator_token(shard_IsExpressionSyntax_t self, shard_SyntaxToken_t token);
	SHARD_API shard_status_t shard_IsExpressionSyntax_set_target_type(shard_IsExpressionSyntax_t self, shard_TypeSyntax_t targetType);
	SHARD_API shard_status_t shard_LambdaExpressionSyntax_LambdaExpressionSyntax_create(shard_SyntaxNode_t parent, shard_LambdaExpressionSyntax_t* out_handle);
	SHARD_API void shard_LambdaExpressionSyntax_LambdaExpressionSyntax_destroy(shard_LambdaExpressionSyntax_t self);
	SHARD_API shard_status_t shard_LambdaExpressionSyntax_accept(shard_LambdaExpressionSyntax_t self, shard_SyntaxVisitor_t visitor);
	SHARD_API shard_BlockSyntax_t shard_LambdaExpressionSyntax_get_body(shard_LambdaExpressionSyntax_t self);
	SHARD_API shard_status_t shard_LambdaExpressionSyntax_get_location(shard_LambdaExpressionSyntax_t self, shard_TextLocation_t* out_value);
	SHARD_API shard_ParametersListSyntax_t shard_LambdaExpressionSyntax_get_parameters(shard_LambdaExpressionSyntax_t self);
	SHARD_API shard_status_t shard_LambdaExpressionSyntax_set_body(shard_LambdaExpressionSyntax_t self, shard_BlockSyntax_t body);
	SHARD_API shard_status_t shard_LambdaExpressionSyntax_set_parameters(shard_LambdaExpressionSyntax_t self, shard_ParametersListSyntax_t parameters);
	SHARD_API shard_status_t shard_LiteralExpressionSyntax_LiteralExpressionSyntax_create(shard_SyntaxNode_t parent, shard_LiteralExpressionSyntax_t* out_handle);
	SHARD_API void shard_LiteralExpressionSyntax_LiteralExpressionSyntax_destroy(shard_LiteralExpressionSyntax_t self);
	SHARD_API shard_status_t shard_LiteralExpressionSyntax_accept(shard_LiteralExpressionSyntax_t self, shard_SyntaxVisitor_t visitor);
	SHARD_API shard_status_t shard_LiteralExpressionSyntax_get_literal(shard_LiteralExpressionSyntax_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_status_t shard_LiteralExpressionSyntax_get_location(shard_LiteralExpressionSyntax_t self, shard_TextLocation_t* out_value);
	SHARD_API shard_status_t shard_LiteralExpressionSyntax_set_literal(shard_LiteralExpressionSyntax_t self, shard_SyntaxToken_t token);
	SHARD_API shard_status_t shard_MemberAccessExpressionSyntax_MemberAccessExpressionSyntax_create(shard_SyntaxNode_t parent, shard_MemberAccessExpressionSyntax_t* out_handle);
	SHARD_API void shard_MemberAccessExpressionSyntax_MemberAccessExpressionSyntax_destroy(shard_MemberAccessExpressionSyntax_t self);
	SHARD_API shard_status_t shard_MemberAccessExpressionSyntax_accept(shard_MemberAccessExpressionSyntax_t self, shard_SyntaxVisitor_t visitor);
	SHARD_API shard_status_t shard_MemberAccessExpressionSyntax_get_delimeter_token(shard_MemberAccessExpressionSyntax_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_status_t shard_MemberAccessExpressionSyntax_get_identifier(shard_MemberAccessExpressionSyntax_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_status_t shard_MemberAccessExpressionSyntax_get_location(shard_MemberAccessExpressionSyntax_t self, shard_TextLocation_t* out_value);
	SHARD_API shard_ExpressionSyntax_t shard_MemberAccessExpressionSyntax_get_previous(shard_MemberAccessExpressionSyntax_t self);
	SHARD_API shard_status_t shard_MemberAccessExpressionSyntax_set_delimeter_token(shard_MemberAccessExpressionSyntax_t self, shard_SyntaxToken_t token);
	SHARD_API shard_status_t shard_MemberAccessExpressionSyntax_set_identifier(shard_MemberAccessExpressionSyntax_t self, shard_SyntaxToken_t token);
	SHARD_API shard_status_t shard_MemberAccessExpressionSyntax_set_previous(shard_MemberAccessExpressionSyntax_t self, shard_ExpressionSyntax_t previous);
	SHARD_API shard_status_t shard_MemberDeclarationSyntax_MemberDeclarationSyntax_create(shard_SyntaxKind_t kind, shard_SyntaxNode_t parent, shard_MemberDeclarationSyntax_t* out_handle);
	SHARD_API void shard_MemberDeclarationSyntax_MemberDeclarationSyntax_destroy(shard_MemberDeclarationSyntax_t self);
	SHARD_API shard_AttributesListSyntax_t shard_MemberDeclarationSyntax_get_attributes(shard_MemberDeclarationSyntax_t self);
	SHARD_API shard_status_t shard_MemberDeclarationSyntax_get_declare_token(shard_MemberDeclarationSyntax_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_status_t shard_MemberDeclarationSyntax_get_identifier(shard_MemberDeclarationSyntax_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_status_t shard_MemberDeclarationSyntax_get_modifiers(shard_MemberDeclarationSyntax_t self, void** out_value);
	SHARD_API shard_status_t shard_MemberDeclarationSyntax_set_attributes(shard_MemberDeclarationSyntax_t self, shard_AttributesListSyntax_t attributes);
	SHARD_API shard_status_t shard_MemberDeclarationSyntax_set_declare_token(shard_MemberDeclarationSyntax_t self, shard_SyntaxToken_t declare);
	SHARD_API shard_status_t shard_MemberDeclarationSyntax_set_identifier(shard_MemberDeclarationSyntax_t self, shard_SyntaxToken_t identifier);
	SHARD_API shard_status_t shard_MemberDeclarationSyntax_set_modifiers(shard_MemberDeclarationSyntax_t self, const shard_SyntaxToken_t* modifiers, size_t modifiers_count);
	SHARD_API shard_status_t shard_NamespaceDirectiveSyntax_NamespaceDirectiveSyntax_create(shard_SyntaxNode_t parent, shard_NamespaceDirectiveSyntax_t* out_handle);
	SHARD_API void shard_NamespaceDirectiveSyntax_NamespaceDirectiveSyntax_destroy(shard_NamespaceDirectiveSyntax_t self);
	SHARD_API shard_status_t shard_NamespaceDirectiveSyntax_accept(shard_NamespaceDirectiveSyntax_t self, shard_SyntaxVisitor_t visitor);
	SHARD_API shard_status_t shard_NamespaceDirectiveSyntax_get_location(shard_NamespaceDirectiveSyntax_t self, shard_TextLocation_t* out_value);
	SHARD_API shard_status_t shard_NamespaceDirectiveSyntax_get_namespace_keyword(shard_NamespaceDirectiveSyntax_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_status_t shard_NamespaceDirectiveSyntax_get_qualifier(shard_NamespaceDirectiveSyntax_t self, void** out_value);
	SHARD_API shard_status_t shard_NamespaceDirectiveSyntax_get_qualifier_string(shard_NamespaceDirectiveSyntax_t self, wchar_t* buffer, size_t buffer_len, size_t* out_len);
	SHARD_API shard_status_t shard_NamespaceDirectiveSyntax_get_semicolon(shard_NamespaceDirectiveSyntax_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_status_t shard_NamespaceDirectiveSyntax_set_namespace_keyword(shard_NamespaceDirectiveSyntax_t self, shard_SyntaxToken_t token);
	SHARD_API shard_status_t shard_NamespaceDirectiveSyntax_set_qualifier(shard_NamespaceDirectiveSyntax_t self, const shard_SyntaxToken_t* qualifier, size_t qualifier_count);
	SHARD_API shard_status_t shard_NamespaceDirectiveSyntax_set_semicolon(shard_NamespaceDirectiveSyntax_t self, shard_SyntaxToken_t token);
	SHARD_API shard_status_t shard_NullableTypeSyntax_NullableTypeSyntax_create(shard_SyntaxNode_t parent, shard_NullableTypeSyntax_t* out_handle);
	SHARD_API void shard_NullableTypeSyntax_NullableTypeSyntax_destroy(shard_NullableTypeSyntax_t self);
	SHARD_API shard_status_t shard_NullableTypeSyntax_accept(shard_NullableTypeSyntax_t self, shard_SyntaxVisitor_t visitor);
	SHARD_API shard_status_t shard_NullableTypeSyntax_get_location(shard_NullableTypeSyntax_t self, shard_TextLocation_t* out_value);
	SHARD_API shard_status_t shard_NullableTypeSyntax_get_qualifier(shard_NullableTypeSyntax_t self, wchar_t* buffer, size_t buffer_len, size_t* out_len);
	SHARD_API shard_status_t shard_NullableTypeSyntax_get_question_token(shard_NullableTypeSyntax_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_TypeSyntax_t shard_NullableTypeSyntax_get_underlaying_type(shard_NullableTypeSyntax_t self);
	SHARD_API shard_status_t shard_NullableTypeSyntax_set_question_token(shard_NullableTypeSyntax_t self, shard_SyntaxToken_t token);
	SHARD_API shard_status_t shard_NullableTypeSyntax_set_underlaying_type(shard_NullableTypeSyntax_t self, shard_TypeSyntax_t underlayingType);
	SHARD_API shard_status_t shard_ObjectExpressionSyntax_ObjectExpressionSyntax_create(shard_SyntaxNode_t parent, shard_ObjectExpressionSyntax_t* out_handle);
	SHARD_API void shard_ObjectExpressionSyntax_ObjectExpressionSyntax_destroy(shard_ObjectExpressionSyntax_t self);
	SHARD_API shard_status_t shard_ObjectExpressionSyntax_accept(shard_ObjectExpressionSyntax_t self, shard_SyntaxVisitor_t visitor);
	SHARD_API shard_ArgumentsListSyntax_t shard_ObjectExpressionSyntax_get_arguments(shard_ObjectExpressionSyntax_t self);
	SHARD_API shard_ExpressionSyntax_t shard_ObjectExpressionSyntax_get_array_size(shard_ObjectExpressionSyntax_t self);
	SHARD_API shard_status_t shard_ObjectExpressionSyntax_get_location(shard_ObjectExpressionSyntax_t self, shard_TextLocation_t* out_value);
	SHARD_API shard_status_t shard_ObjectExpressionSyntax_get_new_token(shard_ObjectExpressionSyntax_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_TypeSyntax_t shard_ObjectExpressionSyntax_get_type(shard_ObjectExpressionSyntax_t self);
	SHARD_API int shard_ObjectExpressionSyntax_is_array_creation(shard_ObjectExpressionSyntax_t self);
	SHARD_API shard_status_t shard_ObjectExpressionSyntax_set_arguments(shard_ObjectExpressionSyntax_t self, shard_ArgumentsListSyntax_t arguments);
	SHARD_API shard_status_t shard_ObjectExpressionSyntax_set_array_size(shard_ObjectExpressionSyntax_t self, shard_ExpressionSyntax_t arraySize);
	SHARD_API shard_status_t shard_ObjectExpressionSyntax_set_new_token(shard_ObjectExpressionSyntax_t self, shard_SyntaxToken_t token);
	SHARD_API shard_status_t shard_ObjectExpressionSyntax_set_type(shard_ObjectExpressionSyntax_t self, shard_TypeSyntax_t type);
	SHARD_API shard_status_t shard_OperatorDeclarationSyntax_OperatorDeclarationSyntax_create(shard_SyntaxNode_t parent, shard_OperatorDeclarationSyntax_t* out_handle);
	SHARD_API void shard_OperatorDeclarationSyntax_OperatorDeclarationSyntax_destroy(shard_OperatorDeclarationSyntax_t self);
	SHARD_API shard_status_t shard_OperatorDeclarationSyntax_accept(shard_OperatorDeclarationSyntax_t self, shard_SyntaxVisitor_t visitor);
	SHARD_API shard_BlockSyntax_t shard_OperatorDeclarationSyntax_get_body(shard_OperatorDeclarationSyntax_t self);
	SHARD_API shard_status_t shard_OperatorDeclarationSyntax_get_location(shard_OperatorDeclarationSyntax_t self, shard_TextLocation_t* out_value);
	SHARD_API shard_status_t shard_OperatorDeclarationSyntax_get_operator_token(shard_OperatorDeclarationSyntax_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_ParametersListSyntax_t shard_OperatorDeclarationSyntax_get_parameters_list(shard_OperatorDeclarationSyntax_t self);
	SHARD_API shard_TypeSyntax_t shard_OperatorDeclarationSyntax_get_return_type(shard_OperatorDeclarationSyntax_t self);
	SHARD_API shard_status_t shard_OperatorDeclarationSyntax_get_semicolon(shard_OperatorDeclarationSyntax_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_status_t shard_OperatorDeclarationSyntax_set_body(shard_OperatorDeclarationSyntax_t self, shard_BlockSyntax_t body);
	SHARD_API shard_status_t shard_OperatorDeclarationSyntax_set_operator_token(shard_OperatorDeclarationSyntax_t self, shard_SyntaxToken_t token);
	SHARD_API shard_status_t shard_OperatorDeclarationSyntax_set_parameters_list(shard_OperatorDeclarationSyntax_t self, shard_ParametersListSyntax_t parametersList);
	SHARD_API shard_status_t shard_OperatorDeclarationSyntax_set_return_type(shard_OperatorDeclarationSyntax_t self, shard_TypeSyntax_t returnType);
	SHARD_API shard_status_t shard_OperatorDeclarationSyntax_set_semicolon(shard_OperatorDeclarationSyntax_t self, shard_SyntaxToken_t token);
	SHARD_API shard_status_t shard_ParameterSyntax_ParameterSyntax_create(shard_SyntaxNode_t parent, shard_ParameterSyntax_t* out_handle);
	SHARD_API void shard_ParameterSyntax_ParameterSyntax_destroy(shard_ParameterSyntax_t self);
	SHARD_API shard_status_t shard_ParameterSyntax_accept(shard_ParameterSyntax_t self, shard_SyntaxVisitor_t visitor);
	SHARD_API shard_status_t shard_ParameterSyntax_get_identifier(shard_ParameterSyntax_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_status_t shard_ParameterSyntax_get_location(shard_ParameterSyntax_t self, shard_TextLocation_t* out_value);
	SHARD_API shard_TypeSyntax_t shard_ParameterSyntax_get_type(shard_ParameterSyntax_t self);
	SHARD_API shard_status_t shard_ParameterSyntax_set_identifier(shard_ParameterSyntax_t self, shard_SyntaxToken_t token);
	SHARD_API shard_status_t shard_ParameterSyntax_set_type(shard_ParameterSyntax_t self, shard_TypeSyntax_t type);
	SHARD_API shard_status_t shard_ParametersListSyntax_ParametersListSyntax_create(shard_SyntaxNode_t parent, shard_ParametersListSyntax_t* out_handle);
	SHARD_API void shard_ParametersListSyntax_ParametersListSyntax_destroy(shard_ParametersListSyntax_t self);
	SHARD_API shard_status_t shard_ParametersListSyntax_accept(shard_ParametersListSyntax_t self, shard_SyntaxVisitor_t visitor);
	SHARD_API shard_status_t shard_ParametersListSyntax_get_close_token(shard_ParametersListSyntax_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_status_t shard_ParametersListSyntax_get_location(shard_ParametersListSyntax_t self, shard_TextLocation_t* out_value);
	SHARD_API shard_status_t shard_ParametersListSyntax_get_open_token(shard_ParametersListSyntax_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_status_t shard_ParametersListSyntax_get_parameters(shard_ParametersListSyntax_t self, shard_ParameterSyntax_t* buffer, size_t buffer_len, size_t* out_len);
	SHARD_API shard_status_t shard_ParametersListSyntax_set_close_token(shard_ParametersListSyntax_t self, shard_SyntaxToken_t token);
	SHARD_API shard_status_t shard_ParametersListSyntax_set_open_token(shard_ParametersListSyntax_t self, shard_SyntaxToken_t token);
	SHARD_API shard_status_t shard_ParametersListSyntax_set_parameters(shard_ParametersListSyntax_t self, shard_ParameterSyntax_t* parameters, size_t parameters_count);
	SHARD_API shard_status_t shard_PredefinedTypeSyntax_PredefinedTypeSyntax_create(shard_SyntaxNode_t parent, shard_PredefinedTypeSyntax_t* out_handle);
	SHARD_API void shard_PredefinedTypeSyntax_PredefinedTypeSyntax_destroy(shard_PredefinedTypeSyntax_t self);
	SHARD_API shard_status_t shard_PredefinedTypeSyntax_accept(shard_PredefinedTypeSyntax_t self, shard_SyntaxVisitor_t visitor);
	SHARD_API shard_status_t shard_PredefinedTypeSyntax_get_location(shard_PredefinedTypeSyntax_t self, shard_TextLocation_t* out_value);
	SHARD_API shard_status_t shard_PredefinedTypeSyntax_get_qualifier(shard_PredefinedTypeSyntax_t self, wchar_t* buffer, size_t buffer_len, size_t* out_len);
	SHARD_API shard_status_t shard_PredefinedTypeSyntax_get_type_token(shard_PredefinedTypeSyntax_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_status_t shard_PredefinedTypeSyntax_set_type_token(shard_PredefinedTypeSyntax_t self, shard_SyntaxToken_t token);
	SHARD_API shard_status_t shard_PropertyDeclarationSyntax_PropertyDeclarationSyntax_create(shard_SyntaxNode_t parent, shard_PropertyDeclarationSyntax_t* out_handle);
	SHARD_API void shard_PropertyDeclarationSyntax_PropertyDeclarationSyntax_destroy(shard_PropertyDeclarationSyntax_t self);
	SHARD_API shard_status_t shard_PropertyDeclarationSyntax_accept(shard_PropertyDeclarationSyntax_t self, shard_SyntaxVisitor_t visitor);
	SHARD_API shard_status_t shard_PropertyDeclarationSyntax_get_arrow(shard_PropertyDeclarationSyntax_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_status_t shard_PropertyDeclarationSyntax_get_assign_token(shard_PropertyDeclarationSyntax_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_status_t shard_PropertyDeclarationSyntax_get_close_bracket(shard_PropertyDeclarationSyntax_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_ExpressionSyntax_t shard_PropertyDeclarationSyntax_get_expression(shard_PropertyDeclarationSyntax_t self);
	SHARD_API shard_AccessorDeclarationSyntax_t shard_PropertyDeclarationSyntax_get_getter(shard_PropertyDeclarationSyntax_t self);
	SHARD_API shard_status_t shard_PropertyDeclarationSyntax_get_location(shard_PropertyDeclarationSyntax_t self, shard_TextLocation_t* out_value);
	SHARD_API shard_status_t shard_PropertyDeclarationSyntax_get_open_bracket(shard_PropertyDeclarationSyntax_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_status_t shard_PropertyDeclarationSyntax_get_semicolon(shard_PropertyDeclarationSyntax_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_AccessorDeclarationSyntax_t shard_PropertyDeclarationSyntax_get_setter(shard_PropertyDeclarationSyntax_t self);
	SHARD_API shard_TypeSyntax_t shard_PropertyDeclarationSyntax_get_type(shard_PropertyDeclarationSyntax_t self);
	SHARD_API shard_status_t shard_PropertyDeclarationSyntax_set_arrow(shard_PropertyDeclarationSyntax_t self, shard_SyntaxToken_t token);
	SHARD_API shard_status_t shard_PropertyDeclarationSyntax_set_assign_token(shard_PropertyDeclarationSyntax_t self, shard_SyntaxToken_t token);
	SHARD_API shard_status_t shard_PropertyDeclarationSyntax_set_close_bracket(shard_PropertyDeclarationSyntax_t self, shard_SyntaxToken_t token);
	SHARD_API shard_status_t shard_PropertyDeclarationSyntax_set_expression(shard_PropertyDeclarationSyntax_t self, shard_ExpressionSyntax_t expression);
	SHARD_API shard_status_t shard_PropertyDeclarationSyntax_set_getter(shard_PropertyDeclarationSyntax_t self, shard_AccessorDeclarationSyntax_t getter);
	SHARD_API shard_status_t shard_PropertyDeclarationSyntax_set_open_bracket(shard_PropertyDeclarationSyntax_t self, shard_SyntaxToken_t token);
	SHARD_API shard_status_t shard_PropertyDeclarationSyntax_set_semicolon(shard_PropertyDeclarationSyntax_t self, shard_SyntaxToken_t token);
	SHARD_API shard_status_t shard_PropertyDeclarationSyntax_set_setter(shard_PropertyDeclarationSyntax_t self, shard_AccessorDeclarationSyntax_t setter);
	SHARD_API shard_status_t shard_PropertyDeclarationSyntax_set_type(shard_PropertyDeclarationSyntax_t self, shard_TypeSyntax_t type);
	SHARD_API shard_status_t shard_QualifiedNameTypeSyntax_QualifiedNameTypeSyntax_create(shard_SyntaxNode_t parent, shard_QualifiedNameTypeSyntax_t* out_handle);
	SHARD_API void shard_QualifiedNameTypeSyntax_QualifiedNameTypeSyntax_destroy(shard_QualifiedNameTypeSyntax_t self);
	SHARD_API shard_status_t shard_QualifiedNameTypeSyntax_accept(shard_QualifiedNameTypeSyntax_t self, shard_SyntaxVisitor_t visitor);
	SHARD_API shard_status_t shard_QualifiedNameTypeSyntax_get_identifier(shard_QualifiedNameTypeSyntax_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_TypeSyntax_t shard_QualifiedNameTypeSyntax_get_left(shard_QualifiedNameTypeSyntax_t self);
	SHARD_API shard_status_t shard_QualifiedNameTypeSyntax_get_location(shard_QualifiedNameTypeSyntax_t self, shard_TextLocation_t* out_value);
	SHARD_API shard_status_t shard_QualifiedNameTypeSyntax_get_qualifier(shard_QualifiedNameTypeSyntax_t self, wchar_t* buffer, size_t buffer_len, size_t* out_len);
	SHARD_API shard_status_t shard_QualifiedNameTypeSyntax_get_qualifier_token(shard_QualifiedNameTypeSyntax_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_status_t shard_QualifiedNameTypeSyntax_set_identifier(shard_QualifiedNameTypeSyntax_t self, shard_SyntaxToken_t token);
	SHARD_API shard_status_t shard_QualifiedNameTypeSyntax_set_left(shard_QualifiedNameTypeSyntax_t self, shard_TypeSyntax_t left);
	SHARD_API shard_status_t shard_QualifiedNameTypeSyntax_set_qualifier_token(shard_QualifiedNameTypeSyntax_t self, shard_SyntaxToken_t token);
	SHARD_API shard_status_t shard_RangeExpressionSyntax_RangeExpressionSyntax_create(shard_SyntaxNode_t parent, shard_RangeExpressionSyntax_t* out_handle);
	SHARD_API void shard_RangeExpressionSyntax_RangeExpressionSyntax_destroy(shard_RangeExpressionSyntax_t self);
	SHARD_API shard_status_t shard_RangeExpressionSyntax_accept(shard_RangeExpressionSyntax_t self, shard_SyntaxVisitor_t visitor);
	SHARD_API shard_ExpressionSyntax_t shard_RangeExpressionSyntax_get_left(shard_RangeExpressionSyntax_t self);
	SHARD_API shard_status_t shard_RangeExpressionSyntax_get_location(shard_RangeExpressionSyntax_t self, shard_TextLocation_t* out_value);
	SHARD_API shard_status_t shard_RangeExpressionSyntax_get_operator_token(shard_RangeExpressionSyntax_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_ExpressionSyntax_t shard_RangeExpressionSyntax_get_right(shard_RangeExpressionSyntax_t self);
	SHARD_API int shard_RangeExpressionSyntax_is_inclusive(shard_RangeExpressionSyntax_t self);
	SHARD_API shard_status_t shard_RangeExpressionSyntax_set_left(shard_RangeExpressionSyntax_t self, shard_ExpressionSyntax_t left);
	SHARD_API shard_status_t shard_RangeExpressionSyntax_set_operator_token(shard_RangeExpressionSyntax_t self, shard_SyntaxToken_t token);
	SHARD_API shard_status_t shard_RangeExpressionSyntax_set_right(shard_RangeExpressionSyntax_t self, shard_ExpressionSyntax_t right);
	SHARD_API shard_status_t shard_ReturnStatementSyntax_ReturnStatementSyntax_create(shard_SyntaxNode_t parent, shard_ReturnStatementSyntax_t* out_handle);
	SHARD_API void shard_ReturnStatementSyntax_ReturnStatementSyntax_destroy(shard_ReturnStatementSyntax_t self);
	SHARD_API shard_status_t shard_ReturnStatementSyntax_accept(shard_ReturnStatementSyntax_t self, shard_SyntaxVisitor_t visitor);
	SHARD_API shard_ExpressionSyntax_t shard_ReturnStatementSyntax_get_expression(shard_ReturnStatementSyntax_t self);
	SHARD_API shard_status_t shard_ReturnStatementSyntax_get_location(shard_ReturnStatementSyntax_t self, shard_TextLocation_t* out_value);
	SHARD_API shard_status_t shard_ReturnStatementSyntax_get_return_keyword(shard_ReturnStatementSyntax_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_status_t shard_ReturnStatementSyntax_get_semicolon(shard_ReturnStatementSyntax_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_status_t shard_ReturnStatementSyntax_set_expression(shard_ReturnStatementSyntax_t self, shard_ExpressionSyntax_t expression);
	SHARD_API shard_status_t shard_ReturnStatementSyntax_set_return_keyword(shard_ReturnStatementSyntax_t self, shard_SyntaxToken_t token);
	SHARD_API shard_status_t shard_ReturnStatementSyntax_set_semicolon(shard_ReturnStatementSyntax_t self, shard_SyntaxToken_t token);
	SHARD_API int shard_SourceParser_AnchorClass(int value);
	SHARD_API int shard_SourceParser_DepthGuard(void);
	SHARD_API shard_status_t shard_SourceParser_DepthGuard_DepthGuard_create(void** out_handle);
	SHARD_API void shard_SourceParser_DepthGuard_DepthGuard_destroy(void* self);
	SHARD_API shard_status_t shard_SourceParser_DepthGuard_operator_assign(void* self, void* DepthGuard);
	SHARD_API shard_status_t shard_SourceParser_FromSourceProvider(shard_SourceParser_t self, shard_SourceProvider_t reader);
	SHARD_API int shard_SourceParser_ProgressGuard(void);
	SHARD_API shard_status_t shard_SourceParser_ProgressGuard_ProgressGuard_create(void** out_handle);
	SHARD_API void shard_SourceParser_ProgressGuard_ProgressGuard_destroy(void* self);
	SHARD_API shard_status_t shard_SourceParser_ProgressGuard_progressed(void* self);
	SHARD_API int shard_SourceParser_RecoveryContext(void);
	SHARD_API int shard_SourceParser_RecoveryContext_Guard(void);
	SHARD_API shard_status_t shard_SourceParser_RecoveryContext_Guard_Guard_create(void** out_handle);
	SHARD_API void shard_SourceParser_RecoveryContext_Guard_Guard_destroy(void* self);
	SHARD_API shard_status_t shard_SourceParser_RecoveryContext_Guard_operator_assign(void* self, void* Guard);
	SHARD_API shard_status_t shard_SourceParser_RecoveryContext_Guard_set_state(void* self, shard_SyntaxKind_t state);
	SHARD_API shard_status_t shard_SourceParser_RecoveryContext_RecoveryContext_create(void** out_handle);
	SHARD_API void shard_SourceParser_RecoveryContext_RecoveryContext_destroy(void* self);
	SHARD_API shard_status_t shard_SourceParser_SourceParser_create(shard_SyntaxTree_t syntaxTree, shard_DiagnosticsContext_t diagnostics, shard_SourceParser_t* out_handle);
	SHARD_API void shard_SourceParser_SourceParser_destroy(shard_SourceParser_t self);
	SHARD_API shard_status_t shard_StatementSyntax_StatementSyntax_create(shard_SyntaxKind_t kind, shard_SyntaxNode_t parent, shard_StatementSyntax_t* out_handle);
	SHARD_API void shard_StatementSyntax_StatementSyntax_destroy(shard_StatementSyntax_t self);
	SHARD_API shard_status_t shard_StatementsBlockSyntax_StatementsBlockSyntax_create(shard_SyntaxNode_t parent, shard_StatementsBlockSyntax_t* out_handle);
	SHARD_API void shard_StatementsBlockSyntax_StatementsBlockSyntax_destroy(shard_StatementsBlockSyntax_t self);
	SHARD_API shard_status_t shard_StatementsBlockSyntax_accept(shard_StatementsBlockSyntax_t self, shard_SyntaxVisitor_t visitor);
	SHARD_API shard_status_t shard_StatementsBlockSyntax_get_close_bracket(shard_StatementsBlockSyntax_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_status_t shard_StatementsBlockSyntax_get_location(shard_StatementsBlockSyntax_t self, shard_TextLocation_t* out_value);
	SHARD_API shard_status_t shard_StatementsBlockSyntax_get_open_bracket(shard_StatementsBlockSyntax_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_status_t shard_StatementsBlockSyntax_get_statements(shard_StatementsBlockSyntax_t self, shard_StatementSyntax_t* buffer, size_t buffer_len, size_t* out_len);
	SHARD_API shard_status_t shard_StatementsBlockSyntax_set_close_bracket(shard_StatementsBlockSyntax_t self, shard_SyntaxToken_t token);
	SHARD_API shard_status_t shard_StatementsBlockSyntax_set_open_bracket(shard_StatementsBlockSyntax_t self, shard_SyntaxToken_t token);
	SHARD_API shard_status_t shard_StatementsBlockSyntax_set_statements(shard_StatementsBlockSyntax_t self, shard_StatementSyntax_t* statements, size_t statements_count);
	SHARD_API shard_status_t shard_StructDeclarationSyntax_StructDeclarationSyntax_create(shard_SyntaxNode_t parent, shard_StructDeclarationSyntax_t* out_handle);
	SHARD_API void shard_StructDeclarationSyntax_StructDeclarationSyntax_destroy(shard_StructDeclarationSyntax_t self);
	SHARD_API shard_status_t shard_StructDeclarationSyntax_accept(shard_StructDeclarationSyntax_t self, shard_SyntaxVisitor_t visitor);
	SHARD_API shard_status_t shard_StructDeclarationSyntax_get_location(shard_StructDeclarationSyntax_t self, shard_TextLocation_t* out_value);
	SHARD_API int shard_SyntaxKind(int value);
	SHARD_API shard_status_t shard_SyntaxNode_SyntaxNode_create(shard_SyntaxKind_t kind, shard_SyntaxNode_t parent, shard_SyntaxNode_t* out_handle);
	SHARD_API void shard_SyntaxNode_SyntaxNode_destroy(shard_SyntaxNode_t self);
	SHARD_API shard_status_t shard_SyntaxNode_accept(shard_SyntaxNode_t self, shard_SyntaxVisitor_t visitor);
	SHARD_API shard_SyntaxKind_t shard_SyntaxNode_get_kind(shard_SyntaxNode_t self);
	SHARD_API shard_status_t shard_SyntaxNode_get_location(shard_SyntaxNode_t self, shard_TextLocation_t* out_value);
	SHARD_API shard_SyntaxNode_t shard_SyntaxNode_get_parent(shard_SyntaxNode_t self);
	SHARD_API shard_status_t shard_SyntaxNode_operator_assign_by_syntax_node(shard_SyntaxNode_t self, shard_SyntaxNode_t SyntaxNode);
	SHARD_API shard_status_t shard_SyntaxNode_operator_assign_by_syntax_node_move(shard_SyntaxNode_t self, shard_SyntaxNode_t SyntaxNode);
	SHARD_API shard_status_t shard_SyntaxToken_SyntaxToken_create(shard_SyntaxToken_t* out_handle);
	SHARD_API shard_status_t shard_SyntaxToken_SyntaxToken_create_with_token_type_and_string_reference_and_text_location_and_bool(shard_TokenType_t type, const void* lexeme, shard_TextLocation_t location, int isMissing, shard_SyntaxToken_t* out_handle);
	SHARD_API shard_status_t shard_SyntaxToken_SyntaxToken_create_with_token_type_and_wstring_view_and_text_location_and_bool(shard_TokenType_t type, const wchar_t* lexeme, shard_TextLocation_t location, int isMissing, shard_SyntaxToken_t* out_handle);
	SHARD_API void shard_SyntaxToken_SyntaxToken_destroy(shard_SyntaxToken_t self);
	SHARD_API shard_status_t shard_SyntaxToken_get_lexeme(shard_SyntaxToken_t self, wchar_t* buffer, size_t buffer_len, size_t* out_len);
	SHARD_API shard_TextLocation_t shard_SyntaxToken_get_location(shard_SyntaxToken_t self);
	SHARD_API shard_TokenType_t shard_SyntaxToken_get_type(shard_SyntaxToken_t self);
	SHARD_API int shard_SyntaxToken_is_missing(shard_SyntaxToken_t self);
	SHARD_API shard_status_t shard_SyntaxTree_SyntaxTree_create(shard_SyntaxTree_t* out_handle);
	SHARD_API void shard_SyntaxTree_SyntaxTree_destroy(shard_SyntaxTree_t self);
	SHARD_API shard_status_t shard_SyntaxTree_add_unit(shard_SyntaxTree_t self, shard_TranslationUnitSyntax_t unit);
	SHARD_API gmt_Arena_t shard_SyntaxTree_get_arena(shard_SyntaxTree_t self);
	SHARD_API gmt_Arena_t shard_SyntaxTree_get_arena_const(shard_SyntaxTree_t self);
	SHARD_API shard_status_t shard_SyntaxTree_get_units(shard_SyntaxTree_t self, shard_TranslationUnitSyntax_t* buffer, size_t buffer_len, size_t* out_len);
	SHARD_API shard_status_t shard_SyntaxTree_operator_assign_by_syntax_tree(shard_SyntaxTree_t self, shard_SyntaxTree_t SyntaxTree);
	SHARD_API shard_status_t shard_SyntaxTree_operator_assign_by_syntax_tree_move(shard_SyntaxTree_t self, shard_SyntaxTree_t SyntaxTree);
	SHARD_API shard_status_t shard_SyntaxVisitor_SyntaxVisitor_create(shard_SyntaxVisitor_t* out_handle);
	SHARD_API void shard_SyntaxVisitor_SyntaxVisitor_destroy(shard_SyntaxVisitor_t self);
	SHARD_API shard_status_t shard_SyntaxVisitor_visit_accessor_declaration(shard_SyntaxVisitor_t self, shard_AccessorDeclarationSyntax_t node);
	SHARD_API shard_status_t shard_SyntaxVisitor_visit_argument(shard_SyntaxVisitor_t self, shard_ArgumentSyntax_t node);
	SHARD_API shard_status_t shard_SyntaxVisitor_visit_arguments_list(shard_SyntaxVisitor_t self, shard_ArgumentsListSyntax_t node);
	SHARD_API shard_status_t shard_SyntaxVisitor_visit_array_type(shard_SyntaxVisitor_t self, shard_ArrayTypeSyntax_t node);
	SHARD_API shard_status_t shard_SyntaxVisitor_visit_arrow_clause(shard_SyntaxVisitor_t self, shard_ArrowClauseSyntax_t node);
	SHARD_API shard_status_t shard_SyntaxVisitor_visit_attribute(shard_SyntaxVisitor_t self, shard_AttributeSyntax_t node);
	SHARD_API shard_status_t shard_SyntaxVisitor_visit_attributes_list(shard_SyntaxVisitor_t self, shard_AttributesListSyntax_t node);
	SHARD_API shard_status_t shard_SyntaxVisitor_visit_await_expression(shard_SyntaxVisitor_t self, shard_AwaitExpressionSyntax_t node);
	SHARD_API shard_status_t shard_SyntaxVisitor_visit_base_types_list(shard_SyntaxVisitor_t self, shard_BaseTypesListSyntax_t node);
	SHARD_API shard_status_t shard_SyntaxVisitor_visit_binary_expression(shard_SyntaxVisitor_t self, shard_BinaryExpressionSyntax_t node);
	SHARD_API shard_status_t shard_SyntaxVisitor_visit_break_statement(shard_SyntaxVisitor_t self, shard_BreakStatementSyntax_t node);
	SHARD_API shard_status_t shard_SyntaxVisitor_visit_cast_expression(shard_SyntaxVisitor_t self, shard_CastExpressionSyntax_t node);
	SHARD_API shard_status_t shard_SyntaxVisitor_visit_catch_clause(shard_SyntaxVisitor_t self, shard_CatchClauseSyntax_t node);
	SHARD_API shard_status_t shard_SyntaxVisitor_visit_collection_expression(shard_SyntaxVisitor_t self, shard_CollectionExpressionSyntax_t node);
	SHARD_API shard_status_t shard_SyntaxVisitor_visit_constructor_declaration(shard_SyntaxVisitor_t self, shard_ConstructorDeclarationSyntax_t node);
	SHARD_API shard_status_t shard_SyntaxVisitor_visit_continue_statement(shard_SyntaxVisitor_t self, shard_ContinueStatementSyntax_t node);
	SHARD_API shard_status_t shard_SyntaxVisitor_visit_default_expression(shard_SyntaxVisitor_t self, shard_DefaultExpressionSyntax_t node);
	SHARD_API shard_status_t shard_SyntaxVisitor_visit_defer_block(shard_SyntaxVisitor_t self, shard_DeferBlockSyntax_t node);
	SHARD_API shard_status_t shard_SyntaxVisitor_visit_defer_statement(shard_SyntaxVisitor_t self, shard_DeferStatementSyntax_t node);
	SHARD_API shard_status_t shard_SyntaxVisitor_visit_defer_variable(shard_SyntaxVisitor_t self, shard_DeferVariableSyntax_t node);
	SHARD_API shard_status_t shard_SyntaxVisitor_visit_delegate_declaration(shard_SyntaxVisitor_t self, shard_DelegateDeclarationSyntax_t node);
	SHARD_API shard_status_t shard_SyntaxVisitor_visit_else_statement(shard_SyntaxVisitor_t self, shard_ElseStatementSyntax_t node);
	SHARD_API shard_status_t shard_SyntaxVisitor_visit_enum_declaration(shard_SyntaxVisitor_t self, shard_EnumDeclarationSyntax_t node);
	SHARD_API shard_status_t shard_SyntaxVisitor_visit_enum_field_declaration(shard_SyntaxVisitor_t self, shard_EnumFieldDeclarationSyntax_t node);
	SHARD_API shard_status_t shard_SyntaxVisitor_visit_expression_statement(shard_SyntaxVisitor_t self, shard_ExpressionStatementSyntax_t node);
	SHARD_API shard_status_t shard_SyntaxVisitor_visit_field_declaration(shard_SyntaxVisitor_t self, shard_FieldDeclarationSyntax_t node);
	SHARD_API shard_status_t shard_SyntaxVisitor_visit_for_in_statement(shard_SyntaxVisitor_t self, shard_ForInStatementSyntax_t node);
	SHARD_API shard_status_t shard_SyntaxVisitor_visit_function_declaration(shard_SyntaxVisitor_t self, shard_FunctionDeclarationSyntax_t node);
	SHARD_API shard_status_t shard_SyntaxVisitor_visit_generic_type(shard_SyntaxVisitor_t self, shard_GenericTypeSyntax_t node);
	SHARD_API shard_status_t shard_SyntaxVisitor_visit_identifier_name_type(shard_SyntaxVisitor_t self, shard_IdentifierNameTypeSyntax_t node);
	SHARD_API shard_status_t shard_SyntaxVisitor_visit_if_expression(shard_SyntaxVisitor_t self, shard_IfExpressionSyntax_t node);
	SHARD_API shard_status_t shard_SyntaxVisitor_visit_if_statement(shard_SyntaxVisitor_t self, shard_IfStatementSyntax_t node);
	SHARD_API shard_status_t shard_SyntaxVisitor_visit_indexator_declaration(shard_SyntaxVisitor_t self, shard_IndexatorDeclarationSyntax_t node);
	SHARD_API shard_status_t shard_SyntaxVisitor_visit_indexator_expression(shard_SyntaxVisitor_t self, shard_IndexatorExpressionSyntax_t node);
	SHARD_API shard_status_t shard_SyntaxVisitor_visit_interface_declaration(shard_SyntaxVisitor_t self, shard_InterfaceDeclarationSyntax_t node);
	SHARD_API shard_status_t shard_SyntaxVisitor_visit_invokation_expression(shard_SyntaxVisitor_t self, shard_InvokationExpressionSyntax_t node);
	SHARD_API shard_status_t shard_SyntaxVisitor_visit_is_expression(shard_SyntaxVisitor_t self, shard_IsExpressionSyntax_t node);
	SHARD_API shard_status_t shard_SyntaxVisitor_visit_lambda_expression(shard_SyntaxVisitor_t self, shard_LambdaExpressionSyntax_t node);
	SHARD_API shard_status_t shard_SyntaxVisitor_visit_literal_expression(shard_SyntaxVisitor_t self, shard_LiteralExpressionSyntax_t node);
	SHARD_API shard_status_t shard_SyntaxVisitor_visit_member_access_expression(shard_SyntaxVisitor_t self, shard_MemberAccessExpressionSyntax_t node);
	SHARD_API shard_status_t shard_SyntaxVisitor_visit_namespace_directive(shard_SyntaxVisitor_t self, shard_NamespaceDirectiveSyntax_t node);
	SHARD_API shard_status_t shard_SyntaxVisitor_visit_nullable_type(shard_SyntaxVisitor_t self, shard_NullableTypeSyntax_t node);
	SHARD_API shard_status_t shard_SyntaxVisitor_visit_object_creation_expression(shard_SyntaxVisitor_t self, shard_ObjectExpressionSyntax_t node);
	SHARD_API shard_status_t shard_SyntaxVisitor_visit_operator_declaration(shard_SyntaxVisitor_t self, shard_OperatorDeclarationSyntax_t node);
	SHARD_API shard_status_t shard_SyntaxVisitor_visit_parameter(shard_SyntaxVisitor_t self, shard_ParameterSyntax_t node);
	SHARD_API shard_status_t shard_SyntaxVisitor_visit_parameters_list(shard_SyntaxVisitor_t self, shard_ParametersListSyntax_t node);
	SHARD_API shard_status_t shard_SyntaxVisitor_visit_predefined_type(shard_SyntaxVisitor_t self, shard_PredefinedTypeSyntax_t node);
	SHARD_API shard_status_t shard_SyntaxVisitor_visit_property_declaration(shard_SyntaxVisitor_t self, shard_PropertyDeclarationSyntax_t node);
	SHARD_API shard_status_t shard_SyntaxVisitor_visit_qualified_name_type(shard_SyntaxVisitor_t self, shard_QualifiedNameTypeSyntax_t node);
	SHARD_API shard_status_t shard_SyntaxVisitor_visit_range_expression(shard_SyntaxVisitor_t self, shard_RangeExpressionSyntax_t node);
	SHARD_API shard_status_t shard_SyntaxVisitor_visit_return_statement(shard_SyntaxVisitor_t self, shard_ReturnStatementSyntax_t node);
	SHARD_API shard_status_t shard_SyntaxVisitor_visit_statements_block(shard_SyntaxVisitor_t self, shard_StatementsBlockSyntax_t node);
	SHARD_API shard_status_t shard_SyntaxVisitor_visit_struct_declaration(shard_SyntaxVisitor_t self, shard_StructDeclarationSyntax_t node);
	SHARD_API shard_status_t shard_SyntaxVisitor_visit_syntax_tree(shard_SyntaxVisitor_t self, shard_SyntaxTree_t tree);
	SHARD_API shard_status_t shard_SyntaxVisitor_visit_throw_statement(shard_SyntaxVisitor_t self, shard_ThrowStatementSyntax_t node);
	SHARD_API shard_status_t shard_SyntaxVisitor_visit_translation_unit(shard_SyntaxVisitor_t self, shard_TranslationUnitSyntax_t node);
	SHARD_API shard_status_t shard_SyntaxVisitor_visit_try_statement(shard_SyntaxVisitor_t self, shard_TryStatementSyntax_t node);
	SHARD_API shard_status_t shard_SyntaxVisitor_visit_type_arguments_list(shard_SyntaxVisitor_t self, shard_TypeArgumentsListSyntax_t node);
	SHARD_API shard_status_t shard_SyntaxVisitor_visit_type_parameter(shard_SyntaxVisitor_t self, shard_TypeParameterSyntax_t node);
	SHARD_API shard_status_t shard_SyntaxVisitor_visit_type_parameters_list(shard_SyntaxVisitor_t self, shard_TypeParametersListSyntax_t node);
	SHARD_API shard_status_t shard_SyntaxVisitor_visit_unary_expression(shard_SyntaxVisitor_t self, shard_UnaryExpressionSyntax_t node);
	SHARD_API shard_status_t shard_SyntaxVisitor_visit_unless_statement(shard_SyntaxVisitor_t self, shard_UnlessStatementSyntax_t node);
	SHARD_API shard_status_t shard_SyntaxVisitor_visit_until_statement(shard_SyntaxVisitor_t self, shard_UntilStatementSyntax_t node);
	SHARD_API shard_status_t shard_SyntaxVisitor_visit_using_directive(shard_SyntaxVisitor_t self, shard_UsingDirectiveSyntax_t node);
	SHARD_API shard_status_t shard_SyntaxVisitor_visit_variable_statement(shard_SyntaxVisitor_t self, shard_VariableStatementSyntax_t node);
	SHARD_API shard_status_t shard_SyntaxVisitor_visit_where_clause(shard_SyntaxVisitor_t self, shard_WhereClauseSyntax_t node);
	SHARD_API shard_status_t shard_SyntaxVisitor_visit_where_clauses_list(shard_SyntaxVisitor_t self, shard_WhereClausesListSyntax_t node);
	SHARD_API shard_status_t shard_SyntaxVisitor_visit_while_statement(shard_SyntaxVisitor_t self, shard_WhileStatementSyntax_t node);
	SHARD_API shard_status_t shard_TextLocation_TextLocation_create(shard_TextLocation_t* out_handle);
	SHARD_API shard_status_t shard_TextLocation_TextLocation_create_with_syntax_token_and_syntax_token(shard_SyntaxToken_t left, shard_SyntaxToken_t right, shard_TextLocation_t* out_handle);
	SHARD_API shard_status_t shard_TextLocation_TextLocation_create_with_syntax_token_and_text_location(shard_SyntaxToken_t left, shard_TextLocation_t right, shard_TextLocation_t* out_handle);
	SHARD_API shard_status_t shard_TextLocation_TextLocation_create_with_text_location_and_syntax_token(shard_TextLocation_t left, shard_SyntaxToken_t right, shard_TextLocation_t* out_handle);
	SHARD_API shard_status_t shard_TextLocation_TextLocation_create_with_text_location_and_text_location(shard_TextLocation_t left, shard_TextLocation_t right, shard_TextLocation_t* out_handle);
	SHARD_API shard_status_t shard_TextLocation_TextLocation_create_with_wstring_view_and_int32_t_and_int32_t_and_int32_t(const wchar_t* filename, int32_t line, int32_t offset, int32_t length, shard_TextLocation_t* out_handle);
	SHARD_API void shard_TextLocation_TextLocation_destroy(shard_TextLocation_t self);
	SHARD_API shard_status_t shard_TextLocation_get_filename(shard_TextLocation_t self, wchar_t* buffer, size_t buffer_len, size_t* out_len);
	SHARD_API int32_t shard_TextLocation_get_length(shard_TextLocation_t self);
	SHARD_API int32_t shard_TextLocation_get_line(shard_TextLocation_t self);
	SHARD_API int32_t shard_TextLocation_get_offset(shard_TextLocation_t self);
	SHARD_API shard_status_t shard_ThrowStatementSyntax_ThrowStatementSyntax_create(shard_SyntaxNode_t parent, shard_ThrowStatementSyntax_t* out_handle);
	SHARD_API void shard_ThrowStatementSyntax_ThrowStatementSyntax_destroy(shard_ThrowStatementSyntax_t self);
	SHARD_API shard_status_t shard_ThrowStatementSyntax_accept(shard_ThrowStatementSyntax_t self, shard_SyntaxVisitor_t visitor);
	SHARD_API shard_ExpressionSyntax_t shard_ThrowStatementSyntax_get_expression(shard_ThrowStatementSyntax_t self);
	SHARD_API shard_status_t shard_ThrowStatementSyntax_get_location(shard_ThrowStatementSyntax_t self, shard_TextLocation_t* out_value);
	SHARD_API shard_status_t shard_ThrowStatementSyntax_get_semicolon(shard_ThrowStatementSyntax_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_status_t shard_ThrowStatementSyntax_get_throw_keyword(shard_ThrowStatementSyntax_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_status_t shard_ThrowStatementSyntax_set_expression(shard_ThrowStatementSyntax_t self, shard_ExpressionSyntax_t expression);
	SHARD_API shard_status_t shard_ThrowStatementSyntax_set_semicolon(shard_ThrowStatementSyntax_t self, shard_SyntaxToken_t token);
	SHARD_API shard_status_t shard_ThrowStatementSyntax_set_throw_keyword(shard_ThrowStatementSyntax_t self, shard_SyntaxToken_t token);
	SHARD_API int shard_TokenType(int value);
	SHARD_API shard_status_t shard_TranslationUnitSyntax_TranslationUnitSyntax_create(shard_TranslationUnitSyntax_t* out_handle);
	SHARD_API void shard_TranslationUnitSyntax_TranslationUnitSyntax_destroy(shard_TranslationUnitSyntax_t self);
	SHARD_API shard_status_t shard_TranslationUnitSyntax_accept(shard_TranslationUnitSyntax_t self, shard_SyntaxVisitor_t visitor);
	SHARD_API shard_status_t shard_TranslationUnitSyntax_get_location(shard_TranslationUnitSyntax_t self, shard_TextLocation_t* out_value);
	SHARD_API shard_status_t shard_TranslationUnitSyntax_get_members(shard_TranslationUnitSyntax_t self, shard_MemberDeclarationSyntax_t* buffer, size_t buffer_len, size_t* out_len);
	SHARD_API shard_NamespaceDirectiveSyntax_t shard_TranslationUnitSyntax_get_namespace(shard_TranslationUnitSyntax_t self);
	SHARD_API shard_status_t shard_TranslationUnitSyntax_get_usings(shard_TranslationUnitSyntax_t self, shard_UsingDirectiveSyntax_t* buffer, size_t buffer_len, size_t* out_len);
	SHARD_API int shard_TranslationUnitSyntax_has_namespace(shard_TranslationUnitSyntax_t self);
	SHARD_API shard_status_t shard_TranslationUnitSyntax_operator_assign(shard_TranslationUnitSyntax_t self, shard_TranslationUnitSyntax_t TranslationUnitSyntax);
	SHARD_API shard_status_t shard_TranslationUnitSyntax_set_members(shard_TranslationUnitSyntax_t self, shard_MemberDeclarationSyntax_t* members, size_t members_count);
	SHARD_API shard_status_t shard_TranslationUnitSyntax_set_namespace(shard_TranslationUnitSyntax_t self, shard_NamespaceDirectiveSyntax_t directive);
	SHARD_API shard_status_t shard_TranslationUnitSyntax_set_usings(shard_TranslationUnitSyntax_t self, shard_UsingDirectiveSyntax_t* usings, size_t usings_count);
	SHARD_API shard_status_t shard_TryStatementSyntax_TryStatementSyntax_create(shard_SyntaxNode_t parent, shard_TryStatementSyntax_t* out_handle);
	SHARD_API void shard_TryStatementSyntax_TryStatementSyntax_destroy(shard_TryStatementSyntax_t self);
	SHARD_API shard_status_t shard_TryStatementSyntax_accept(shard_TryStatementSyntax_t self, shard_SyntaxVisitor_t visitor);
	SHARD_API shard_status_t shard_TryStatementSyntax_get_catch_clauses(shard_TryStatementSyntax_t self, shard_CatchClauseSyntax_t* buffer, size_t buffer_len, size_t* out_len);
	SHARD_API shard_status_t shard_TryStatementSyntax_get_location(shard_TryStatementSyntax_t self, shard_TextLocation_t* out_value);
	SHARD_API shard_StatementsBlockSyntax_t shard_TryStatementSyntax_get_try_block(shard_TryStatementSyntax_t self);
	SHARD_API shard_status_t shard_TryStatementSyntax_get_try_keyword(shard_TryStatementSyntax_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_status_t shard_TryStatementSyntax_set_catch_clauses(shard_TryStatementSyntax_t self, shard_CatchClauseSyntax_t* catchClauses, size_t catchClauses_count);
	SHARD_API shard_status_t shard_TryStatementSyntax_set_try_block(shard_TryStatementSyntax_t self, shard_StatementsBlockSyntax_t tryBlock);
	SHARD_API shard_status_t shard_TryStatementSyntax_set_try_keyword(shard_TryStatementSyntax_t self, shard_SyntaxToken_t token);
	SHARD_API shard_status_t shard_TypeArgumentsListSyntax_TypeArgumentsListSyntax_create(shard_SyntaxNode_t parent, shard_TypeArgumentsListSyntax_t* out_handle);
	SHARD_API void shard_TypeArgumentsListSyntax_TypeArgumentsListSyntax_destroy(shard_TypeArgumentsListSyntax_t self);
	SHARD_API shard_status_t shard_TypeArgumentsListSyntax_accept(shard_TypeArgumentsListSyntax_t self, shard_SyntaxVisitor_t visitor);
	SHARD_API shard_status_t shard_TypeArgumentsListSyntax_get_close_token(shard_TypeArgumentsListSyntax_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_status_t shard_TypeArgumentsListSyntax_get_location(shard_TypeArgumentsListSyntax_t self, shard_TextLocation_t* out_value);
	SHARD_API shard_status_t shard_TypeArgumentsListSyntax_get_open_token(shard_TypeArgumentsListSyntax_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_status_t shard_TypeArgumentsListSyntax_get_types(shard_TypeArgumentsListSyntax_t self, shard_TypeSyntax_t* buffer, size_t buffer_len, size_t* out_len);
	SHARD_API shard_status_t shard_TypeArgumentsListSyntax_set_close_token(shard_TypeArgumentsListSyntax_t self, shard_SyntaxToken_t token);
	SHARD_API shard_status_t shard_TypeArgumentsListSyntax_set_open_token(shard_TypeArgumentsListSyntax_t self, shard_SyntaxToken_t token);
	SHARD_API shard_status_t shard_TypeArgumentsListSyntax_set_types(shard_TypeArgumentsListSyntax_t self, shard_TypeSyntax_t* types, size_t types_count);
	SHARD_API shard_status_t shard_TypeDeclarationSyntax_TypeDeclarationSyntax_create(shard_SyntaxKind_t kind, shard_SyntaxNode_t parent, shard_TypeDeclarationSyntax_t* out_handle);
	SHARD_API void shard_TypeDeclarationSyntax_TypeDeclarationSyntax_destroy(shard_TypeDeclarationSyntax_t self);
	SHARD_API shard_status_t shard_TypeDeclarationSyntax_get_base_type_colon(shard_TypeDeclarationSyntax_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_BaseTypesListSyntax_t shard_TypeDeclarationSyntax_get_base_types(shard_TypeDeclarationSyntax_t self);
	SHARD_API shard_status_t shard_TypeDeclarationSyntax_get_close_bracket(shard_TypeDeclarationSyntax_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_status_t shard_TypeDeclarationSyntax_get_members(shard_TypeDeclarationSyntax_t self, shard_MemberDeclarationSyntax_t* buffer, size_t buffer_len, size_t* out_len);
	SHARD_API shard_status_t shard_TypeDeclarationSyntax_get_open_bracket(shard_TypeDeclarationSyntax_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_status_t shard_TypeDeclarationSyntax_get_semicolon(shard_TypeDeclarationSyntax_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_TypeParametersListSyntax_t shard_TypeDeclarationSyntax_get_type_parameters(shard_TypeDeclarationSyntax_t self);
	SHARD_API shard_WhereClausesListSyntax_t shard_TypeDeclarationSyntax_get_where_clauses(shard_TypeDeclarationSyntax_t self);
	SHARD_API shard_status_t shard_TypeDeclarationSyntax_set_base_type_colon(shard_TypeDeclarationSyntax_t self, shard_SyntaxToken_t token);
	SHARD_API shard_status_t shard_TypeDeclarationSyntax_set_base_types(shard_TypeDeclarationSyntax_t self, shard_BaseTypesListSyntax_t baseTypes);
	SHARD_API shard_status_t shard_TypeDeclarationSyntax_set_close_bracket(shard_TypeDeclarationSyntax_t self, shard_SyntaxToken_t token);
	SHARD_API shard_status_t shard_TypeDeclarationSyntax_set_members(shard_TypeDeclarationSyntax_t self, shard_MemberDeclarationSyntax_t* members, size_t members_count);
	SHARD_API shard_status_t shard_TypeDeclarationSyntax_set_open_bracket(shard_TypeDeclarationSyntax_t self, shard_SyntaxToken_t token);
	SHARD_API shard_status_t shard_TypeDeclarationSyntax_set_semicolon(shard_TypeDeclarationSyntax_t self, shard_SyntaxToken_t token);
	SHARD_API shard_status_t shard_TypeDeclarationSyntax_set_type_parameters(shard_TypeDeclarationSyntax_t self, shard_TypeParametersListSyntax_t typeParameters);
	SHARD_API shard_status_t shard_TypeDeclarationSyntax_set_where_clauses(shard_TypeDeclarationSyntax_t self, shard_WhereClausesListSyntax_t whereClauses);
	SHARD_API shard_status_t shard_TypeParameterSyntax_TypeParameterSyntax_create(shard_SyntaxNode_t parent, shard_TypeParameterSyntax_t* out_handle);
	SHARD_API void shard_TypeParameterSyntax_TypeParameterSyntax_destroy(shard_TypeParameterSyntax_t self);
	SHARD_API shard_status_t shard_TypeParameterSyntax_accept(shard_TypeParameterSyntax_t self, shard_SyntaxVisitor_t visitor);
	SHARD_API shard_status_t shard_TypeParameterSyntax_get_identifier(shard_TypeParameterSyntax_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_status_t shard_TypeParameterSyntax_get_location(shard_TypeParameterSyntax_t self, shard_TextLocation_t* out_value);
	SHARD_API shard_status_t shard_TypeParameterSyntax_set_identifier(shard_TypeParameterSyntax_t self, shard_SyntaxToken_t token);
	SHARD_API shard_status_t shard_TypeParametersListSyntax_TypeParametersListSyntax_create(shard_SyntaxNode_t parent, shard_TypeParametersListSyntax_t* out_handle);
	SHARD_API void shard_TypeParametersListSyntax_TypeParametersListSyntax_destroy(shard_TypeParametersListSyntax_t self);
	SHARD_API shard_status_t shard_TypeParametersListSyntax_accept(shard_TypeParametersListSyntax_t self, shard_SyntaxVisitor_t visitor);
	SHARD_API shard_status_t shard_TypeParametersListSyntax_get_close_token(shard_TypeParametersListSyntax_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_status_t shard_TypeParametersListSyntax_get_location(shard_TypeParametersListSyntax_t self, shard_TextLocation_t* out_value);
	SHARD_API shard_status_t shard_TypeParametersListSyntax_get_open_token(shard_TypeParametersListSyntax_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_status_t shard_TypeParametersListSyntax_get_parameters(shard_TypeParametersListSyntax_t self, shard_TypeParameterSyntax_t* buffer, size_t buffer_len, size_t* out_len);
	SHARD_API shard_status_t shard_TypeParametersListSyntax_set_close_token(shard_TypeParametersListSyntax_t self, shard_SyntaxToken_t token);
	SHARD_API shard_status_t shard_TypeParametersListSyntax_set_open_token(shard_TypeParametersListSyntax_t self, shard_SyntaxToken_t token);
	SHARD_API shard_status_t shard_TypeParametersListSyntax_set_parameters(shard_TypeParametersListSyntax_t self, shard_TypeParameterSyntax_t* parameters, size_t parameters_count);
	SHARD_API shard_status_t shard_TypeSyntax_TypeSyntax_create(shard_SyntaxKind_t kind, shard_SyntaxNode_t parent, shard_TypeSyntax_t* out_handle);
	SHARD_API void shard_TypeSyntax_TypeSyntax_destroy(shard_TypeSyntax_t self);
	SHARD_API shard_status_t shard_TypeSyntax_get_qualifier(shard_TypeSyntax_t self, wchar_t* buffer, size_t buffer_len, size_t* out_len);
	SHARD_API shard_status_t shard_UnaryExpressionSyntax_UnaryExpressionSyntax_create(shard_SyntaxNode_t parent, shard_UnaryExpressionSyntax_t* out_handle);
	SHARD_API void shard_UnaryExpressionSyntax_UnaryExpressionSyntax_destroy(shard_UnaryExpressionSyntax_t self);
	SHARD_API shard_status_t shard_UnaryExpressionSyntax_accept(shard_UnaryExpressionSyntax_t self, shard_SyntaxVisitor_t visitor);
	SHARD_API int shard_UnaryExpressionSyntax_get_is_postfix(shard_UnaryExpressionSyntax_t self);
	SHARD_API shard_status_t shard_UnaryExpressionSyntax_get_location(shard_UnaryExpressionSyntax_t self, shard_TextLocation_t* out_value);
	SHARD_API shard_ExpressionSyntax_t shard_UnaryExpressionSyntax_get_operand(shard_UnaryExpressionSyntax_t self);
	SHARD_API shard_status_t shard_UnaryExpressionSyntax_get_operator_token(shard_UnaryExpressionSyntax_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_status_t shard_UnaryExpressionSyntax_set_is_postfix(shard_UnaryExpressionSyntax_t self, int isPostfix);
	SHARD_API shard_status_t shard_UnaryExpressionSyntax_set_operand(shard_UnaryExpressionSyntax_t self, shard_ExpressionSyntax_t operand);
	SHARD_API shard_status_t shard_UnaryExpressionSyntax_set_operator_token(shard_UnaryExpressionSyntax_t self, shard_SyntaxToken_t token);
	SHARD_API shard_status_t shard_UnlessStatementSyntax_UnlessStatementSyntax_create(shard_SyntaxNode_t parent, shard_UnlessStatementSyntax_t* out_handle);
	SHARD_API void shard_UnlessStatementSyntax_UnlessStatementSyntax_destroy(shard_UnlessStatementSyntax_t self);
	SHARD_API shard_status_t shard_UnlessStatementSyntax_accept(shard_UnlessStatementSyntax_t self, shard_SyntaxVisitor_t visitor);
	SHARD_API shard_status_t shard_UnlessStatementSyntax_get_location(shard_UnlessStatementSyntax_t self, shard_TextLocation_t* out_value);
	SHARD_API shard_status_t shard_UnlessStatementSyntax_get_unless_keyword(shard_UnlessStatementSyntax_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_status_t shard_UnlessStatementSyntax_set_unless_keyword(shard_UnlessStatementSyntax_t self, shard_SyntaxToken_t token);
	SHARD_API shard_status_t shard_UntilStatementSyntax_UntilStatementSyntax_create(shard_SyntaxNode_t parent, shard_UntilStatementSyntax_t* out_handle);
	SHARD_API void shard_UntilStatementSyntax_UntilStatementSyntax_destroy(shard_UntilStatementSyntax_t self);
	SHARD_API shard_status_t shard_UntilStatementSyntax_accept(shard_UntilStatementSyntax_t self, shard_SyntaxVisitor_t visitor);
	SHARD_API shard_StatementsBlockSyntax_t shard_UntilStatementSyntax_get_block(shard_UntilStatementSyntax_t self);
	SHARD_API shard_ExpressionSyntax_t shard_UntilStatementSyntax_get_condition(shard_UntilStatementSyntax_t self);
	SHARD_API shard_status_t shard_UntilStatementSyntax_get_location(shard_UntilStatementSyntax_t self, shard_TextLocation_t* out_value);
	SHARD_API shard_status_t shard_UntilStatementSyntax_get_until_keyword(shard_UntilStatementSyntax_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_status_t shard_UntilStatementSyntax_set_block(shard_UntilStatementSyntax_t self, shard_StatementsBlockSyntax_t block_);
	SHARD_API shard_status_t shard_UntilStatementSyntax_set_condition(shard_UntilStatementSyntax_t self, shard_ExpressionSyntax_t condition);
	SHARD_API shard_status_t shard_UntilStatementSyntax_set_until_keyword(shard_UntilStatementSyntax_t self, shard_SyntaxToken_t token);
	SHARD_API shard_status_t shard_UsingDirectiveSyntax_UsingDirectiveSyntax_create(shard_SyntaxNode_t parent, shard_UsingDirectiveSyntax_t* out_handle);
	SHARD_API void shard_UsingDirectiveSyntax_UsingDirectiveSyntax_destroy(shard_UsingDirectiveSyntax_t self);
	SHARD_API shard_status_t shard_UsingDirectiveSyntax_accept(shard_UsingDirectiveSyntax_t self, shard_SyntaxVisitor_t visitor);
	SHARD_API shard_status_t shard_UsingDirectiveSyntax_get_location(shard_UsingDirectiveSyntax_t self, shard_TextLocation_t* out_value);
	SHARD_API shard_status_t shard_UsingDirectiveSyntax_get_qualifier(shard_UsingDirectiveSyntax_t self, void** out_value);
	SHARD_API shard_status_t shard_UsingDirectiveSyntax_get_qualifier_string(shard_UsingDirectiveSyntax_t self, wchar_t* buffer, size_t buffer_len, size_t* out_len);
	SHARD_API shard_status_t shard_UsingDirectiveSyntax_get_semicolon(shard_UsingDirectiveSyntax_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_status_t shard_UsingDirectiveSyntax_get_using_keyword(shard_UsingDirectiveSyntax_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_status_t shard_UsingDirectiveSyntax_set_qualifier(shard_UsingDirectiveSyntax_t self, const shard_SyntaxToken_t* qualifier, size_t qualifier_count);
	SHARD_API shard_status_t shard_UsingDirectiveSyntax_set_semicolon(shard_UsingDirectiveSyntax_t self, shard_SyntaxToken_t token);
	SHARD_API shard_status_t shard_UsingDirectiveSyntax_set_using_keyword(shard_UsingDirectiveSyntax_t self, shard_SyntaxToken_t token);
	SHARD_API shard_status_t shard_VariableStatementSyntax_VariableStatementSyntax_create(shard_SyntaxNode_t parent, shard_VariableStatementSyntax_t* out_handle);
	SHARD_API void shard_VariableStatementSyntax_VariableStatementSyntax_destroy(shard_VariableStatementSyntax_t self);
	SHARD_API shard_status_t shard_VariableStatementSyntax_accept(shard_VariableStatementSyntax_t self, shard_SyntaxVisitor_t visitor);
	SHARD_API shard_status_t shard_VariableStatementSyntax_get_assign_token(shard_VariableStatementSyntax_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_ExpressionSyntax_t shard_VariableStatementSyntax_get_expression(shard_VariableStatementSyntax_t self);
	SHARD_API shard_status_t shard_VariableStatementSyntax_get_identifier(shard_VariableStatementSyntax_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_status_t shard_VariableStatementSyntax_get_location(shard_VariableStatementSyntax_t self, shard_TextLocation_t* out_value);
	SHARD_API shard_status_t shard_VariableStatementSyntax_get_semicolon(shard_VariableStatementSyntax_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_TypeSyntax_t shard_VariableStatementSyntax_get_type(shard_VariableStatementSyntax_t self);
	SHARD_API shard_status_t shard_VariableStatementSyntax_set_assign_token(shard_VariableStatementSyntax_t self, shard_SyntaxToken_t token);
	SHARD_API shard_status_t shard_VariableStatementSyntax_set_expression(shard_VariableStatementSyntax_t self, shard_ExpressionSyntax_t expression);
	SHARD_API shard_status_t shard_VariableStatementSyntax_set_identifier(shard_VariableStatementSyntax_t self, shard_SyntaxToken_t token);
	SHARD_API shard_status_t shard_VariableStatementSyntax_set_semicolon(shard_VariableStatementSyntax_t self, shard_SyntaxToken_t token);
	SHARD_API shard_status_t shard_VariableStatementSyntax_set_type(shard_VariableStatementSyntax_t self, shard_TypeSyntax_t type);
	SHARD_API shard_status_t shard_WhereClauseSyntax_WhereClauseSyntax_create(shard_SyntaxNode_t parent, shard_WhereClauseSyntax_t* out_handle);
	SHARD_API void shard_WhereClauseSyntax_WhereClauseSyntax_destroy(shard_WhereClauseSyntax_t self);
	SHARD_API shard_status_t shard_WhereClauseSyntax_accept(shard_WhereClauseSyntax_t self, shard_SyntaxVisitor_t visitor);
	SHARD_API shard_status_t shard_WhereClauseSyntax_get_colon(shard_WhereClauseSyntax_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_status_t shard_WhereClauseSyntax_get_constraint_types(shard_WhereClauseSyntax_t self, shard_TypeSyntax_t* buffer, size_t buffer_len, size_t* out_len);
	SHARD_API shard_status_t shard_WhereClauseSyntax_get_identifier(shard_WhereClauseSyntax_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_status_t shard_WhereClauseSyntax_get_location(shard_WhereClauseSyntax_t self, shard_TextLocation_t* out_value);
	SHARD_API shard_status_t shard_WhereClauseSyntax_get_where_keyword(shard_WhereClauseSyntax_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_status_t shard_WhereClauseSyntax_set_colon(shard_WhereClauseSyntax_t self, shard_SyntaxToken_t token);
	SHARD_API shard_status_t shard_WhereClauseSyntax_set_constraint_types(shard_WhereClauseSyntax_t self, shard_TypeSyntax_t* constraintTypes, size_t constraintTypes_count);
	SHARD_API shard_status_t shard_WhereClauseSyntax_set_identifier(shard_WhereClauseSyntax_t self, shard_SyntaxToken_t token);
	SHARD_API shard_status_t shard_WhereClauseSyntax_set_where_keyword(shard_WhereClauseSyntax_t self, shard_SyntaxToken_t token);
	SHARD_API shard_status_t shard_WhereClausesListSyntax_WhereClausesListSyntax_create(shard_SyntaxNode_t parent, shard_WhereClausesListSyntax_t* out_handle);
	SHARD_API void shard_WhereClausesListSyntax_WhereClausesListSyntax_destroy(shard_WhereClausesListSyntax_t self);
	SHARD_API shard_status_t shard_WhereClausesListSyntax_accept(shard_WhereClausesListSyntax_t self, shard_SyntaxVisitor_t visitor);
	SHARD_API shard_status_t shard_WhereClausesListSyntax_get_clauses(shard_WhereClausesListSyntax_t self, shard_WhereClauseSyntax_t* buffer, size_t buffer_len, size_t* out_len);
	SHARD_API shard_status_t shard_WhereClausesListSyntax_get_location(shard_WhereClausesListSyntax_t self, shard_TextLocation_t* out_value);
	SHARD_API shard_status_t shard_WhereClausesListSyntax_set_clauses(shard_WhereClausesListSyntax_t self, shard_WhereClauseSyntax_t* clauses, size_t clauses_count);
	SHARD_API shard_status_t shard_WhileStatementSyntax_WhileStatementSyntax_create(shard_SyntaxNode_t parent, shard_WhileStatementSyntax_t* out_handle);
	SHARD_API void shard_WhileStatementSyntax_WhileStatementSyntax_destroy(shard_WhileStatementSyntax_t self);
	SHARD_API shard_status_t shard_WhileStatementSyntax_accept(shard_WhileStatementSyntax_t self, shard_SyntaxVisitor_t visitor);
	SHARD_API shard_StatementsBlockSyntax_t shard_WhileStatementSyntax_get_block(shard_WhileStatementSyntax_t self);
	SHARD_API shard_ExpressionSyntax_t shard_WhileStatementSyntax_get_condition(shard_WhileStatementSyntax_t self);
	SHARD_API shard_status_t shard_WhileStatementSyntax_get_location(shard_WhileStatementSyntax_t self, shard_TextLocation_t* out_value);
	SHARD_API shard_status_t shard_WhileStatementSyntax_get_while_keyword(shard_WhileStatementSyntax_t self, shard_SyntaxToken_t* out_value);
	SHARD_API shard_status_t shard_WhileStatementSyntax_set_block(shard_WhileStatementSyntax_t self, shard_StatementsBlockSyntax_t block_);
	SHARD_API shard_status_t shard_WhileStatementSyntax_set_condition(shard_WhileStatementSyntax_t self, shard_ExpressionSyntax_t condition);
	SHARD_API shard_status_t shard_WhileStatementSyntax_set_while_keyword(shard_WhileStatementSyntax_t self, shard_SyntaxToken_t token);
	SHARD_API shard_status_t shard_semver_SemanticVersion_SemanticVersion_create(shard_semver_SemanticVersion_t* out_handle);
	SHARD_API void shard_semver_SemanticVersion_SemanticVersion_destroy(shard_semver_SemanticVersion_t self);
	SHARD_API int shard_semver_SemanticVersion_operator_equal(shard_semver_SemanticVersion_t self, shard_semver_SemanticVersion_t other);
	SHARD_API int shard_semver_SemanticVersion_operator_greater(shard_semver_SemanticVersion_t self, shard_semver_SemanticVersion_t other);
	SHARD_API int shard_semver_SemanticVersion_operator_greater_equal(shard_semver_SemanticVersion_t self, shard_semver_SemanticVersion_t other);
	SHARD_API int shard_semver_SemanticVersion_operator_less(shard_semver_SemanticVersion_t self, shard_semver_SemanticVersion_t other);
	SHARD_API int shard_semver_SemanticVersion_operator_less_equal(shard_semver_SemanticVersion_t self, shard_semver_SemanticVersion_t other);
	SHARD_API int shard_semver_SemanticVersion_operator_not_equal(shard_semver_SemanticVersion_t self, shard_semver_SemanticVersion_t other);
	SHARD_API shard_status_t shard_semver_VersionExpression_Constraint_Constraint_create(shard_semver_VersionExpression_Constraint_t* out_handle);
	SHARD_API void shard_semver_VersionExpression_Constraint_Constraint_destroy(shard_semver_VersionExpression_Constraint_t self);
	SHARD_API int shard_semver_VersionExpression_Constraint_Operator(int value);
	SHARD_API shard_status_t shard_semver_VersionExpression_VersionExpression_create(shard_semver_VersionExpression_t* out_handle);
	SHARD_API void shard_semver_VersionExpression_VersionExpression_destroy(shard_semver_VersionExpression_t self);
	SHARD_API shard_status_t shard_semver_VersionExpression_parse(const void* text, void** out_value);
	SHARD_API int shard_semver_VersionExpression_satisfies(shard_semver_VersionExpression_t self, shard_semver_SemanticVersion_t version);
	SHARD_API void* shard_semver_parse_version(const void* text);
	SHARD_API const wchar_t* shard_severity_to_wstring(shard_DiagnosticSeverity_t severity);

	// ========================================================================
	// semantic
	// ========================================================================
	SHARD_API shard_status_t shard_AccessorSymbol_AccessorSymbol_create_by_name(const wchar_t* name, shard_SyntaxSymbol_t parent, shard_AccessorSymbol_t* out_handle);
	SHARD_API shard_status_t shard_AccessorSymbol_AccessorSymbol_create_by_reference(const void* name, shard_SyntaxSymbol_t parent, shard_AccessorSymbol_t* out_handle);
	SHARD_API void shard_AccessorSymbol_AccessorSymbol_destroy(shard_AccessorSymbol_t self);
	SHARD_API shard_status_t shard_AccessorSymbol_operator_assign_by_accessor_symbol(shard_AccessorSymbol_t self, shard_AccessorSymbol_t other);
	SHARD_API shard_status_t shard_AccessorSymbol_operator_assign_by_accessor_symbol_move(shard_AccessorSymbol_t self, shard_AccessorSymbol_t other);
	SHARD_API shard_status_t shard_ArrayTypeSymbol_ArrayTypeSymbol_create(shard_StructSymbol_t underlaying_type, shard_SyntaxSymbol_t parent, shard_ArrayTypeSymbol_t* out_handle);
	SHARD_API void shard_ArrayTypeSymbol_ArrayTypeSymbol_destroy(shard_ArrayTypeSymbol_t self);
	SHARD_API size_t shard_ArrayTypeSymbol_get_length(shard_ArrayTypeSymbol_t self);
	SHARD_API shard_StructSymbol_t shard_ArrayTypeSymbol_get_underlaying_type(shard_ArrayTypeSymbol_t self);
	SHARD_API shard_status_t shard_ArrayTypeSymbol_operator_assign_by_array_type_symbol(shard_ArrayTypeSymbol_t self, shard_ArrayTypeSymbol_t other);
	SHARD_API shard_status_t shard_ArrayTypeSymbol_operator_assign_by_array_type_symbol_move(shard_ArrayTypeSymbol_t self, shard_ArrayTypeSymbol_t other);
	SHARD_API shard_status_t shard_ArrayTypeSymbol_set_length(shard_ArrayTypeSymbol_t self, size_t length);
	SHARD_API int shard_CallingConvention(int value);
	SHARD_API shard_status_t shard_ConstructorSymbol_ConstructorSymbol_create(shard_SyntaxSymbol_t parent, shard_ConstructorSymbol_t* out_handle);
	SHARD_API void shard_ConstructorSymbol_ConstructorSymbol_destroy(shard_ConstructorSymbol_t self);
	SHARD_API shard_status_t shard_ConstructorSymbol_operator_assign_by_constructor_symbol(shard_ConstructorSymbol_t self, shard_ConstructorSymbol_t other);
	SHARD_API shard_status_t shard_ConstructorSymbol_operator_assign_by_constructor_symbol_move(shard_ConstructorSymbol_t self, shard_ConstructorSymbol_t other);
	SHARD_API int shard_ControlFlowAnalyzer_BodyState(void);
	SHARD_API shard_status_t shard_ControlFlowAnalyzer_BodyState_BodyState_create(void** out_handle);
	SHARD_API void shard_ControlFlowAnalyzer_BodyState_BodyState_destroy(void* self);
	SHARD_API int shard_ControlFlowAnalyzer_CallEdge(void);
	SHARD_API shard_status_t shard_ControlFlowAnalyzer_CallEdge_CallEdge_create(void** out_handle);
	SHARD_API void shard_ControlFlowAnalyzer_CallEdge_CallEdge_destroy(void* self);
	SHARD_API shard_status_t shard_ControlFlowAnalyzer_ControlFlowAnalyzer_create(shard_SemanticModel_t model, shard_DiagnosticsContext_t diagnostics, shard_ControlFlowAnalyzer_t* out_handle);
	SHARD_API void shard_ControlFlowAnalyzer_ControlFlowAnalyzer_destroy(shard_ControlFlowAnalyzer_t self);
	SHARD_API int shard_ControlFlowAnalyzer_FlowState(int value);
	SHARD_API int shard_ControlFlowAnalyzer_TryCatchFrame(void);
	SHARD_API shard_status_t shard_ControlFlowAnalyzer_TryCatchFrame_TryCatchFrame_create(void** out_handle);
	SHARD_API void shard_ControlFlowAnalyzer_TryCatchFrame_TryCatchFrame_destroy(void* self);
	SHARD_API shard_status_t shard_ControlFlowAnalyzer_analyze(shard_ControlFlowAnalyzer_t self, shard_SyntaxTree_t tree);
	SHARD_API int shard_ControlFlowAnalyzer_is_assignment_operator(shard_TokenType_t type);
	SHARD_API shard_status_t shard_DeclarationCollector_DeclarationCollector_create(shard_SemanticModel_t model, shard_DiagnosticsContext_t diagnostics, shard_DeclarationCollector_t* out_handle);
	SHARD_API void shard_DeclarationCollector_DeclarationCollector_destroy(shard_DeclarationCollector_t self);
	SHARD_API shard_status_t shard_DeclarationCollector_visit_accessor_declaration(shard_DeclarationCollector_t self, shard_AccessorDeclarationSyntax_t node);
	SHARD_API shard_status_t shard_DeclarationCollector_visit_constructor_declaration(shard_DeclarationCollector_t self, shard_ConstructorDeclarationSyntax_t node);
	SHARD_API shard_status_t shard_DeclarationCollector_visit_delegate_declaration(shard_DeclarationCollector_t self, shard_DelegateDeclarationSyntax_t node);
	SHARD_API shard_status_t shard_DeclarationCollector_visit_enum_declaration(shard_DeclarationCollector_t self, shard_EnumDeclarationSyntax_t node);
	SHARD_API shard_status_t shard_DeclarationCollector_visit_field_declaration(shard_DeclarationCollector_t self, shard_FieldDeclarationSyntax_t node);
	SHARD_API shard_status_t shard_DeclarationCollector_visit_for_in_statement(shard_DeclarationCollector_t self, shard_ForInStatementSyntax_t node);
	SHARD_API shard_status_t shard_DeclarationCollector_visit_function_declaration(shard_DeclarationCollector_t self, shard_FunctionDeclarationSyntax_t node);
	SHARD_API shard_status_t shard_DeclarationCollector_visit_indexator_declaration(shard_DeclarationCollector_t self, shard_IndexatorDeclarationSyntax_t node);
	SHARD_API shard_status_t shard_DeclarationCollector_visit_interface_declaration(shard_DeclarationCollector_t self, shard_InterfaceDeclarationSyntax_t node);
	SHARD_API shard_status_t shard_DeclarationCollector_visit_lambda_expression(shard_DeclarationCollector_t self, shard_LambdaExpressionSyntax_t node);
	SHARD_API shard_status_t shard_DeclarationCollector_visit_operator_declaration(shard_DeclarationCollector_t self, shard_OperatorDeclarationSyntax_t node);
	SHARD_API shard_status_t shard_DeclarationCollector_visit_property_declaration(shard_DeclarationCollector_t self, shard_PropertyDeclarationSyntax_t node);
	SHARD_API shard_status_t shard_DeclarationCollector_visit_statements_block(shard_DeclarationCollector_t self, shard_StatementsBlockSyntax_t node);
	SHARD_API shard_status_t shard_DeclarationCollector_visit_struct_declaration(shard_DeclarationCollector_t self, shard_StructDeclarationSyntax_t node);
	SHARD_API shard_status_t shard_DeclarationCollector_visit_translation_unit(shard_DeclarationCollector_t self, shard_TranslationUnitSyntax_t node);
	SHARD_API shard_status_t shard_DeclarationCollector_visit_try_statement(shard_DeclarationCollector_t self, shard_TryStatementSyntax_t node);
	SHARD_API shard_status_t shard_DeclarationCollector_visit_variable_statement(shard_DeclarationCollector_t self, shard_VariableStatementSyntax_t node);
	SHARD_API shard_status_t shard_DelegateTypeSymbol_DelegateTypeSymbol_create_by_name(const wchar_t* name, shard_SyntaxSymbol_t parent, shard_DelegateTypeSymbol_t* out_handle);
	SHARD_API shard_status_t shard_DelegateTypeSymbol_DelegateTypeSymbol_create_by_reference(const void* name, shard_SyntaxSymbol_t parent, shard_DelegateTypeSymbol_t* out_handle);
	SHARD_API void shard_DelegateTypeSymbol_DelegateTypeSymbol_destroy(shard_DelegateTypeSymbol_t self);
	SHARD_API int shard_DelegateTypeSymbol_get_is_async(shard_DelegateTypeSymbol_t self);
	SHARD_API shard_status_t shard_DelegateTypeSymbol_get_parameters(shard_DelegateTypeSymbol_t self, shard_ParameterSymbol_t* buffer, size_t buffer_len, size_t* out_len);
	SHARD_API shard_StructSymbol_t shard_DelegateTypeSymbol_get_return_type(shard_DelegateTypeSymbol_t self);
	SHARD_API shard_status_t shard_DelegateTypeSymbol_get_type_parameters(shard_DelegateTypeSymbol_t self, shard_TypeParameterSymbol_t* buffer, size_t buffer_len, size_t* out_len);
	SHARD_API shard_status_t shard_DelegateTypeSymbol_on_symbol_declared(shard_DelegateTypeSymbol_t self, shard_SyntaxSymbol_t symbol);
	SHARD_API shard_status_t shard_DelegateTypeSymbol_operator_assign_by_delegate_type_symbol(shard_DelegateTypeSymbol_t self, shard_DelegateTypeSymbol_t other);
	SHARD_API shard_status_t shard_DelegateTypeSymbol_operator_assign_by_delegate_type_symbol_move(shard_DelegateTypeSymbol_t self, shard_DelegateTypeSymbol_t other);
	SHARD_API shard_status_t shard_DelegateTypeSymbol_set_is_async(shard_DelegateTypeSymbol_t self, int is_async);
	SHARD_API shard_status_t shard_DelegateTypeSymbol_set_parameters(shard_DelegateTypeSymbol_t self, shard_ParameterSymbol_t* parameters, size_t parameters_count);
	SHARD_API shard_status_t shard_DelegateTypeSymbol_set_return_type(shard_DelegateTypeSymbol_t self, shard_StructSymbol_t return_type);
	SHARD_API shard_status_t shard_DelegateTypeSymbol_set_type_parameters(shard_DelegateTypeSymbol_t self, shard_TypeParameterSymbol_t* type_parameters, size_t type_parameters_count);
	SHARD_API shard_status_t shard_EnumSymbol_EnumSymbol_create_by_name(const wchar_t* name, shard_SyntaxSymbol_t parent, shard_EnumSymbol_t* out_handle);
	SHARD_API shard_status_t shard_EnumSymbol_EnumSymbol_create_by_reference(const void* name, shard_SyntaxSymbol_t parent, shard_EnumSymbol_t* out_handle);
	SHARD_API void shard_EnumSymbol_EnumSymbol_destroy(shard_EnumSymbol_t self);
	SHARD_API int shard_EnumSymbol_get_is_flags(shard_EnumSymbol_t self);
	SHARD_API shard_status_t shard_EnumSymbol_operator_assign_by_enum_symbol(shard_EnumSymbol_t self, shard_EnumSymbol_t other);
	SHARD_API shard_status_t shard_EnumSymbol_operator_assign_by_enum_symbol_move(shard_EnumSymbol_t self, shard_EnumSymbol_t other);
	SHARD_API shard_status_t shard_EnumSymbol_set_is_flags(shard_EnumSymbol_t self, int is_flags);
	SHARD_API shard_status_t shard_ExpressionBinder_ExpressionBinder_create(shard_SemanticModel_t model, shard_DiagnosticsContext_t diagnostics, shard_ExpressionBinder_t* out_handle);
	SHARD_API void shard_ExpressionBinder_ExpressionBinder_destroy(shard_ExpressionBinder_t self);
	SHARD_API shard_status_t shard_ExpressionBinder_visit_accessor_declaration(shard_ExpressionBinder_t self, shard_AccessorDeclarationSyntax_t node);
	SHARD_API shard_status_t shard_ExpressionBinder_visit_arrow_clause(shard_ExpressionBinder_t self, shard_ArrowClauseSyntax_t node);
	SHARD_API shard_status_t shard_ExpressionBinder_visit_await_expression(shard_ExpressionBinder_t self, shard_AwaitExpressionSyntax_t node);
	SHARD_API shard_status_t shard_ExpressionBinder_visit_binary_expression(shard_ExpressionBinder_t self, shard_BinaryExpressionSyntax_t node);
	SHARD_API shard_status_t shard_ExpressionBinder_visit_cast_expression(shard_ExpressionBinder_t self, shard_CastExpressionSyntax_t node);
	SHARD_API shard_status_t shard_ExpressionBinder_visit_catch_clause(shard_ExpressionBinder_t self, shard_CatchClauseSyntax_t node);
	SHARD_API shard_status_t shard_ExpressionBinder_visit_collection_expression(shard_ExpressionBinder_t self, shard_CollectionExpressionSyntax_t node);
	SHARD_API shard_status_t shard_ExpressionBinder_visit_constructor_declaration(shard_ExpressionBinder_t self, shard_ConstructorDeclarationSyntax_t node);
	SHARD_API shard_status_t shard_ExpressionBinder_visit_default_expression(shard_ExpressionBinder_t self, shard_DefaultExpressionSyntax_t node);
	SHARD_API shard_status_t shard_ExpressionBinder_visit_defer_block(shard_ExpressionBinder_t self, shard_DeferBlockSyntax_t node);
	SHARD_API shard_status_t shard_ExpressionBinder_visit_defer_statement(shard_ExpressionBinder_t self, shard_DeferStatementSyntax_t node);
	SHARD_API shard_status_t shard_ExpressionBinder_visit_defer_variable(shard_ExpressionBinder_t self, shard_DeferVariableSyntax_t node);
	SHARD_API shard_status_t shard_ExpressionBinder_visit_else_statement(shard_ExpressionBinder_t self, shard_ElseStatementSyntax_t node);
	SHARD_API shard_status_t shard_ExpressionBinder_visit_enum_declaration(shard_ExpressionBinder_t self, shard_EnumDeclarationSyntax_t node);
	SHARD_API shard_status_t shard_ExpressionBinder_visit_expression_statement(shard_ExpressionBinder_t self, shard_ExpressionStatementSyntax_t node);
	SHARD_API shard_status_t shard_ExpressionBinder_visit_field_declaration(shard_ExpressionBinder_t self, shard_FieldDeclarationSyntax_t node);
	SHARD_API shard_status_t shard_ExpressionBinder_visit_for_in_statement(shard_ExpressionBinder_t self, shard_ForInStatementSyntax_t node);
	SHARD_API shard_status_t shard_ExpressionBinder_visit_function_declaration(shard_ExpressionBinder_t self, shard_FunctionDeclarationSyntax_t node);
	SHARD_API shard_status_t shard_ExpressionBinder_visit_generic_type(shard_ExpressionBinder_t self, shard_GenericTypeSyntax_t node);
	SHARD_API shard_status_t shard_ExpressionBinder_visit_identifier_name_type(shard_ExpressionBinder_t self, shard_IdentifierNameTypeSyntax_t node);
	SHARD_API shard_status_t shard_ExpressionBinder_visit_if_expression(shard_ExpressionBinder_t self, shard_IfExpressionSyntax_t node);
	SHARD_API shard_status_t shard_ExpressionBinder_visit_if_statement(shard_ExpressionBinder_t self, shard_IfStatementSyntax_t node);
	SHARD_API shard_status_t shard_ExpressionBinder_visit_indexator_declaration(shard_ExpressionBinder_t self, shard_IndexatorDeclarationSyntax_t node);
	SHARD_API shard_status_t shard_ExpressionBinder_visit_indexator_expression(shard_ExpressionBinder_t self, shard_IndexatorExpressionSyntax_t node);
	SHARD_API shard_status_t shard_ExpressionBinder_visit_interface_declaration(shard_ExpressionBinder_t self, shard_InterfaceDeclarationSyntax_t node);
	SHARD_API shard_status_t shard_ExpressionBinder_visit_invokation_expression(shard_ExpressionBinder_t self, shard_InvokationExpressionSyntax_t node);
	SHARD_API shard_status_t shard_ExpressionBinder_visit_is_expression(shard_ExpressionBinder_t self, shard_IsExpressionSyntax_t node);
	SHARD_API shard_status_t shard_ExpressionBinder_visit_lambda_expression(shard_ExpressionBinder_t self, shard_LambdaExpressionSyntax_t node);
	SHARD_API shard_status_t shard_ExpressionBinder_visit_literal_expression(shard_ExpressionBinder_t self, shard_LiteralExpressionSyntax_t node);
	SHARD_API shard_status_t shard_ExpressionBinder_visit_member_access_expression(shard_ExpressionBinder_t self, shard_MemberAccessExpressionSyntax_t node);
	SHARD_API shard_status_t shard_ExpressionBinder_visit_object_creation_expression(shard_ExpressionBinder_t self, shard_ObjectExpressionSyntax_t node);
	SHARD_API shard_status_t shard_ExpressionBinder_visit_operator_declaration(shard_ExpressionBinder_t self, shard_OperatorDeclarationSyntax_t node);
	SHARD_API shard_status_t shard_ExpressionBinder_visit_property_declaration(shard_ExpressionBinder_t self, shard_PropertyDeclarationSyntax_t node);
	SHARD_API shard_status_t shard_ExpressionBinder_visit_qualified_name_type(shard_ExpressionBinder_t self, shard_QualifiedNameTypeSyntax_t node);
	SHARD_API shard_status_t shard_ExpressionBinder_visit_range_expression(shard_ExpressionBinder_t self, shard_RangeExpressionSyntax_t node);
	SHARD_API shard_status_t shard_ExpressionBinder_visit_return_statement(shard_ExpressionBinder_t self, shard_ReturnStatementSyntax_t node);
	SHARD_API shard_status_t shard_ExpressionBinder_visit_statements_block(shard_ExpressionBinder_t self, shard_StatementsBlockSyntax_t node);
	SHARD_API shard_status_t shard_ExpressionBinder_visit_struct_declaration(shard_ExpressionBinder_t self, shard_StructDeclarationSyntax_t node);
	SHARD_API shard_status_t shard_ExpressionBinder_visit_throw_statement(shard_ExpressionBinder_t self, shard_ThrowStatementSyntax_t node);
	SHARD_API shard_status_t shard_ExpressionBinder_visit_translation_unit(shard_ExpressionBinder_t self, shard_TranslationUnitSyntax_t node);
	SHARD_API shard_status_t shard_ExpressionBinder_visit_try_statement(shard_ExpressionBinder_t self, shard_TryStatementSyntax_t node);
	SHARD_API shard_status_t shard_ExpressionBinder_visit_unary_expression(shard_ExpressionBinder_t self, shard_UnaryExpressionSyntax_t node);
	SHARD_API shard_status_t shard_ExpressionBinder_visit_unless_statement(shard_ExpressionBinder_t self, shard_UnlessStatementSyntax_t node);
	SHARD_API shard_status_t shard_ExpressionBinder_visit_until_statement(shard_ExpressionBinder_t self, shard_UntilStatementSyntax_t node);
	SHARD_API shard_status_t shard_ExpressionBinder_visit_using_directive(shard_ExpressionBinder_t self, shard_UsingDirectiveSyntax_t node);
	SHARD_API shard_status_t shard_ExpressionBinder_visit_variable_statement(shard_ExpressionBinder_t self, shard_VariableStatementSyntax_t node);
	SHARD_API shard_status_t shard_ExpressionBinder_visit_while_statement(shard_ExpressionBinder_t self, shard_WhileStatementSyntax_t node);
	SHARD_API shard_status_t shard_FieldSymbol_FieldSymbol_create_by_name(const wchar_t* name, shard_SyntaxSymbol_t parent, shard_FieldSymbol_t* out_handle);
	SHARD_API shard_status_t shard_FieldSymbol_FieldSymbol_create_by_reference(const void* name, shard_SyntaxSymbol_t parent, shard_FieldSymbol_t* out_handle);
	SHARD_API void shard_FieldSymbol_FieldSymbol_destroy(shard_FieldSymbol_t self);
	SHARD_API int64_t shard_FieldSymbol_get_enum_value(shard_FieldSymbol_t self);
	SHARD_API int shard_FieldSymbol_get_is_enum_value(shard_FieldSymbol_t self);
	SHARD_API int shard_FieldSymbol_get_is_weak(shard_FieldSymbol_t self);
	SHARD_API shard_StructSymbol_t shard_FieldSymbol_get_return_type(shard_FieldSymbol_t self);
	SHARD_API shard_status_t shard_FieldSymbol_operator_assign_by_field_symbol(shard_FieldSymbol_t self, shard_FieldSymbol_t other);
	SHARD_API shard_status_t shard_FieldSymbol_operator_assign_by_field_symbol_move(shard_FieldSymbol_t self, shard_FieldSymbol_t other);
	SHARD_API shard_status_t shard_FieldSymbol_set_enum_value(shard_FieldSymbol_t self, int64_t enum_value);
	SHARD_API shard_status_t shard_FieldSymbol_set_is_enum_value(shard_FieldSymbol_t self, int is_enum_value);
	SHARD_API shard_status_t shard_FieldSymbol_set_is_weak(shard_FieldSymbol_t self, int isWeak);
	SHARD_API shard_status_t shard_FieldSymbol_set_return_type(shard_FieldSymbol_t self, shard_StructSymbol_t return_type);
	SHARD_API shard_status_t shard_GenericMethodSymbol_GenericMethodSymbol_create(shard_MethodSymbol_t underlaying_method, shard_SyntaxSymbol_t parent, shard_GenericMethodSymbol_t* out_handle);
	SHARD_API void shard_GenericMethodSymbol_GenericMethodSymbol_destroy(shard_GenericMethodSymbol_t self);
	SHARD_API int shard_GenericMethodSymbol_get_is_generic_instantiation(shard_GenericMethodSymbol_t self);
	SHARD_API shard_status_t shard_GenericMethodSymbol_get_type_arguments(shard_GenericMethodSymbol_t self, shard_StructSymbol_t* buffer, size_t buffer_len, size_t* out_len);
	SHARD_API shard_MethodSymbol_t shard_GenericMethodSymbol_get_underlaying_method(shard_GenericMethodSymbol_t self);
	SHARD_API shard_status_t shard_GenericMethodSymbol_operator_assign_by_generic_method_symbol(shard_GenericMethodSymbol_t self, shard_GenericMethodSymbol_t other);
	SHARD_API shard_status_t shard_GenericMethodSymbol_operator_assign_by_generic_method_symbol_move(shard_GenericMethodSymbol_t self, shard_GenericMethodSymbol_t other);
	SHARD_API shard_status_t shard_GenericMethodSymbol_set_type_arguments(shard_GenericMethodSymbol_t self, shard_StructSymbol_t* type_arguments, size_t type_arguments_count);
	SHARD_API shard_status_t shard_GenericTypeSymbol_GenericTypeSymbol_create(shard_StructSymbol_t underlaying_type, shard_SyntaxSymbol_t parent, shard_GenericTypeSymbol_t* out_handle);
	SHARD_API void shard_GenericTypeSymbol_GenericTypeSymbol_destroy(shard_GenericTypeSymbol_t self);
	SHARD_API int shard_GenericTypeSymbol_add_type_parameter(shard_GenericTypeSymbol_t self, shard_TypeParameterSymbol_t type_parameter, shard_StructSymbol_t argument_type);
	SHARD_API shard_status_t shard_GenericTypeSymbol_get_type_arguments_size(shard_GenericTypeSymbol_t self, size_t* out_len);
	SHARD_API shard_status_t shard_GenericTypeSymbol_get_type_arguments(shard_GenericTypeSymbol_t self, shard_StructSymbol_t* buffer, size_t buffer_len, size_t* out_len);
	SHARD_API shard_StructSymbol_t shard_GenericTypeSymbol_get_underlaying_type(shard_GenericTypeSymbol_t self);
	SHARD_API shard_status_t shard_GenericTypeSymbol_operator_assign_by_generic_type_symbol(shard_GenericTypeSymbol_t self, shard_GenericTypeSymbol_t other);
	SHARD_API shard_status_t shard_GenericTypeSymbol_operator_assign_by_generic_type_symbol_move(shard_GenericTypeSymbol_t self, shard_GenericTypeSymbol_t other);
	SHARD_API shard_StructSymbol_t shard_GenericTypeSymbol_substitute_type_parameter(shard_GenericTypeSymbol_t self, shard_TypeParameterSymbol_t type_parameter);
	SHARD_API shard_status_t shard_IndexatorSymbol_IndexatorSymbol_create_by_name(const wchar_t* name, shard_SyntaxSymbol_t parent, shard_IndexatorSymbol_t* out_handle);
	SHARD_API shard_status_t shard_IndexatorSymbol_IndexatorSymbol_create_by_reference(const void* name, shard_SyntaxSymbol_t parent, shard_IndexatorSymbol_t* out_handle);
	SHARD_API void shard_IndexatorSymbol_IndexatorSymbol_destroy(shard_IndexatorSymbol_t self);
	SHARD_API shard_status_t shard_IndexatorSymbol_get_parameters(shard_IndexatorSymbol_t self, shard_ParameterSymbol_t* buffer, size_t buffer_len, size_t* out_len);
	SHARD_API shard_status_t shard_IndexatorSymbol_on_symbol_declared(shard_IndexatorSymbol_t self, shard_SyntaxSymbol_t symbol);
	SHARD_API shard_status_t shard_IndexatorSymbol_operator_assign_by_indexator_symbol(shard_IndexatorSymbol_t self, shard_IndexatorSymbol_t other);
	SHARD_API shard_status_t shard_IndexatorSymbol_operator_assign_by_indexator_symbol_move(shard_IndexatorSymbol_t self, shard_IndexatorSymbol_t other);
	SHARD_API shard_status_t shard_InterfaceSymbol_InterfaceSymbol_create_by_name(const wchar_t* name, shard_SyntaxSymbol_t parent, shard_InterfaceSymbol_t* out_handle);
	SHARD_API shard_status_t shard_InterfaceSymbol_InterfaceSymbol_create_by_reference(const void* name, shard_SyntaxSymbol_t parent, shard_InterfaceSymbol_t* out_handle);
	SHARD_API void shard_InterfaceSymbol_InterfaceSymbol_destroy(shard_InterfaceSymbol_t self);
	SHARD_API shard_status_t shard_InterfaceSymbol_operator_assign_by_interface_symbol(shard_InterfaceSymbol_t self, shard_InterfaceSymbol_t other);
	SHARD_API shard_status_t shard_InterfaceSymbol_operator_assign_by_interface_symbol_move(shard_InterfaceSymbol_t self, shard_InterfaceSymbol_t other);
	SHARD_API shard_status_t shard_LeftDenotationSymbol_LeftDenotationSymbol_create(shard_StructSymbol_t expected_type, shard_SyntaxSymbol_t parent, shard_LeftDenotationSymbol_t* out_handle);
	SHARD_API void shard_LeftDenotationSymbol_LeftDenotationSymbol_destroy(shard_LeftDenotationSymbol_t self);
	SHARD_API shard_StructSymbol_t shard_LeftDenotationSymbol_get_expected_type(shard_LeftDenotationSymbol_t self);
	SHARD_API shard_status_t shard_LeftDenotationSymbol_operator_assign_by_left_denotation_symbol(shard_LeftDenotationSymbol_t self, shard_LeftDenotationSymbol_t other);
	SHARD_API shard_status_t shard_LeftDenotationSymbol_operator_assign_by_left_denotation_symbol_move(shard_LeftDenotationSymbol_t self, shard_LeftDenotationSymbol_t other);
	SHARD_API shard_status_t shard_LeftDenotationSymbol_set_expected_type(shard_LeftDenotationSymbol_t self, shard_StructSymbol_t expected_type);
	SHARD_API int shard_LiteralSymbol_(void);
	SHARD_API shard_status_t shard_LiteralSymbol_LiteralSymbol_create(shard_TokenType_t literal_type, shard_SyntaxSymbol_t parent, shard_LiteralSymbol_t* out_handle);
	SHARD_API void shard_LiteralSymbol_LiteralSymbol_destroy(shard_LiteralSymbol_t self);
	SHARD_API shard_status_t shard_LiteralSymbol__create(void** out_handle);
	SHARD_API void shard_LiteralSymbol__destroy(void* self);
	SHARD_API int shard_LiteralSymbol_get_boolean_value(shard_LiteralSymbol_t self);
	SHARD_API shard_StructSymbol_t shard_LiteralSymbol_get_bound_type(shard_LiteralSymbol_t self);
	SHARD_API wchar_t shard_LiteralSymbol_get_char_value(shard_LiteralSymbol_t self);
	SHARD_API double shard_LiteralSymbol_get_float_value(shard_LiteralSymbol_t self);
	SHARD_API int64_t shard_LiteralSymbol_get_integer_value(shard_LiteralSymbol_t self);
	SHARD_API shard_TokenType_t shard_LiteralSymbol_get_literal_type(shard_LiteralSymbol_t self);
	SHARD_API shard_status_t shard_LiteralSymbol_get_string_value(shard_LiteralSymbol_t self, void** out_value);
	SHARD_API shard_status_t shard_LiteralSymbol_operator_assign_by_literal_symbol(shard_LiteralSymbol_t self, shard_LiteralSymbol_t other);
	SHARD_API shard_status_t shard_LiteralSymbol_operator_assign_by_literal_symbol_move(shard_LiteralSymbol_t self, shard_LiteralSymbol_t other);
	SHARD_API shard_status_t shard_LiteralSymbol_set_boolean_value(shard_LiteralSymbol_t self, int value_);
	SHARD_API shard_status_t shard_LiteralSymbol_set_bound_type(shard_LiteralSymbol_t self, shard_StructSymbol_t bound_type);
	SHARD_API shard_status_t shard_LiteralSymbol_set_char_value(shard_LiteralSymbol_t self, wchar_t value_);
	SHARD_API shard_status_t shard_LiteralSymbol_set_float_value(shard_LiteralSymbol_t self, double value_);
	SHARD_API shard_status_t shard_LiteralSymbol_set_integer_value(shard_LiteralSymbol_t self, int64_t value_);
	SHARD_API shard_status_t shard_LiteralSymbol_set_string_value(shard_LiteralSymbol_t self, const void* value_);
	SHARD_API shard_status_t shard_MemberSymbol_MemberSymbol_create_by_name(const wchar_t* name, shard_SyntaxKind_t kind, shard_SyntaxSymbol_t parent, shard_MemberSymbol_t* out_handle);
	SHARD_API shard_status_t shard_MemberSymbol_MemberSymbol_create_by_reference(const void* name, shard_SyntaxKind_t kind, shard_SyntaxSymbol_t parent, shard_MemberSymbol_t* out_handle);
	SHARD_API void shard_MemberSymbol_MemberSymbol_destroy(shard_MemberSymbol_t self);
	SHARD_API shard_SymbolAccesibility_t shard_MemberSymbol_get_accesibility(shard_MemberSymbol_t self);
	SHARD_API shard_SymbolLinking_t shard_MemberSymbol_get_linking(shard_MemberSymbol_t self);
	SHARD_API int shard_MemberSymbol_is_member(shard_MemberSymbol_t self);
	SHARD_API shard_status_t shard_MemberSymbol_operator_assign_by_member_symbol(shard_MemberSymbol_t self, shard_MemberSymbol_t other);
	SHARD_API shard_status_t shard_MemberSymbol_operator_assign_by_member_symbol_move(shard_MemberSymbol_t self, shard_MemberSymbol_t other);
	SHARD_API shard_status_t shard_MemberSymbol_set_accesibility(shard_MemberSymbol_t self, shard_SymbolAccesibility_t accesibility);
	SHARD_API shard_status_t shard_MemberSymbol_set_linking(shard_MemberSymbol_t self, shard_SymbolLinking_t linking);
	SHARD_API shard_status_t shard_MethodEffectSummary_MethodEffectSummary_create(shard_MethodEffectSummary_t* out_handle);
	SHARD_API void shard_MethodEffectSummary_MethodEffectSummary_destroy(shard_MethodEffectSummary_t self);
	SHARD_API shard_status_t shard_MethodEffectSummary_merge(shard_MethodEffectSummary_t self, shard_MethodEffectSummary_t other);
	SHARD_API int shard_MethodEffectSummary_operator_equal(shard_MethodEffectSummary_t self, shard_MethodEffectSummary_t other);
	SHARD_API int shard_MethodEffectSummary_operator_not_equal(shard_MethodEffectSummary_t self, shard_MethodEffectSummary_t other);
	SHARD_API shard_status_t shard_MethodSymbol_MethodSymbol_create_by_name(const wchar_t* name, shard_SyntaxSymbol_t parent, shard_MethodSymbol_t* out_handle);
	SHARD_API shard_status_t shard_MethodSymbol_MethodSymbol_create_by_reference(const void* name, shard_SyntaxSymbol_t parent, shard_MethodSymbol_t* out_handle);
	SHARD_API void shard_MethodSymbol_MethodSymbol_destroy(shard_MethodSymbol_t self);
	SHARD_API shard_CallingConvention_t shard_MethodSymbol_get_calling_convention(shard_MethodSymbol_t self);
	SHARD_API shard_MethodEffectSummary_t shard_MethodSymbol_get_effect_summary(shard_MethodSymbol_t self);
	SHARD_API shard_MethodEffectSummary_t shard_MethodSymbol_get_effect_summary_const(shard_MethodSymbol_t self);
	SHARD_API int shard_MethodSymbol_get_effects_computed(shard_MethodSymbol_t self);
	SHARD_API void* shard_MethodSymbol_get_function_pointer(shard_MethodSymbol_t self);
	SHARD_API shard_EscapeContract_t shard_MethodSymbol_get_instance_escape_contract(shard_MethodSymbol_t self);
	SHARD_API int shard_MethodSymbol_get_is_async(shard_MethodSymbol_t self);
	SHARD_API int shard_MethodSymbol_get_is_generic_instantiation(shard_MethodSymbol_t self);
	SHARD_API int shard_MethodSymbol_get_is_virtual(shard_MethodSymbol_t self);
	SHARD_API shard_status_t shard_MethodSymbol_get_parameters(shard_MethodSymbol_t self, shard_ParameterSymbol_t* buffer, size_t buffer_len, size_t* out_len);
	SHARD_API shard_StructSymbol_t shard_MethodSymbol_get_return_type(shard_MethodSymbol_t self);
	SHARD_API shard_status_t shard_MethodSymbol_get_type_parameters(shard_MethodSymbol_t self, shard_TypeParameterSymbol_t* buffer, size_t buffer_len, size_t* out_len);
	SHARD_API int shard_MethodSymbol_is_method(shard_MethodSymbol_t self);
	SHARD_API shard_status_t shard_MethodSymbol_on_symbol_declared(shard_MethodSymbol_t self, shard_SyntaxSymbol_t symbol);
	SHARD_API shard_status_t shard_MethodSymbol_operator_assign_by_method_symbol(shard_MethodSymbol_t self, shard_MethodSymbol_t other);
	SHARD_API shard_status_t shard_MethodSymbol_operator_assign_by_method_symbol_move(shard_MethodSymbol_t self, shard_MethodSymbol_t other);
	SHARD_API shard_status_t shard_MethodSymbol_set_calling_convention(shard_MethodSymbol_t self, shard_CallingConvention_t calling_convention);
	SHARD_API shard_status_t shard_MethodSymbol_set_effects_computed(shard_MethodSymbol_t self, int effects_computed);
	SHARD_API shard_status_t shard_MethodSymbol_set_function_pointer(shard_MethodSymbol_t self, void* function_pointer);
	SHARD_API shard_status_t shard_MethodSymbol_set_instance_escape_contract(shard_MethodSymbol_t self, shard_EscapeContract_t escapeContract);
	SHARD_API shard_status_t shard_MethodSymbol_set_is_async(shard_MethodSymbol_t self, int is_async);
	SHARD_API shard_status_t shard_MethodSymbol_set_is_virtual(shard_MethodSymbol_t self, int is_virtual);
	SHARD_API shard_status_t shard_MethodSymbol_set_return_type(shard_MethodSymbol_t self, shard_StructSymbol_t return_type);
	SHARD_API shard_status_t shard_NamespaceSymbol_NamespaceSymbol_create_by_name(const wchar_t* name, shard_NamespaceSymbol_t parent, shard_NamespaceSymbol_t* out_handle);
	SHARD_API shard_status_t shard_NamespaceSymbol_NamespaceSymbol_create_by_reference(const void* name, shard_NamespaceSymbol_t parent, shard_NamespaceSymbol_t* out_handle);
	SHARD_API void shard_NamespaceSymbol_NamespaceSymbol_destroy(shard_NamespaceSymbol_t self);
	SHARD_API shard_status_t shard_NamespaceSymbol_get_children_size(shard_NamespaceSymbol_t self, size_t* out_len);
	SHARD_API shard_status_t shard_NamespaceSymbol_get_children(shard_NamespaceSymbol_t self, shard_SyntaxSymbol_t* buffer, size_t buffer_len, size_t* out_len);
	SHARD_API shard_NamespaceSymbol_t shard_NamespaceSymbol_lookup_by_name(shard_NamespaceSymbol_t self, const wchar_t* name);
	SHARD_API shard_NamespaceSymbol_t shard_NamespaceSymbol_lookup_by_reference(shard_NamespaceSymbol_t self, const void* name);
	SHARD_API shard_NamespaceSymbol_t shard_NamespaceSymbol_lookup_or_create_by_name(shard_NamespaceSymbol_t self, const wchar_t* name, shard_SymbolTable_t table);
	SHARD_API shard_NamespaceSymbol_t shard_NamespaceSymbol_lookup_or_create_by_reference(shard_NamespaceSymbol_t self, const void* StringReference, shard_SymbolTable_t table);
	SHARD_API shard_status_t shard_NamespaceSymbol_on_symbol_declared(shard_NamespaceSymbol_t self, shard_SyntaxSymbol_t symbol);
	SHARD_API shard_status_t shard_NamespaceSymbol_operator_assign_by_namespace_symbol(shard_NamespaceSymbol_t self, shard_NamespaceSymbol_t other);
	SHARD_API shard_status_t shard_NamespaceSymbol_operator_assign_by_namespace_symbol_move(shard_NamespaceSymbol_t self, shard_NamespaceSymbol_t other);
	SHARD_API int shard_NullableConversionKind(int value);
	SHARD_API shard_status_t shard_NullableConversion_NullableConversion_create(shard_NullableConversion_t* out_handle);
	SHARD_API void shard_NullableConversion_NullableConversion_destroy(shard_NullableConversion_t self);
	SHARD_API shard_status_t shard_NullableTypeSymbol_NullableTypeSymbol_create(shard_StructSymbol_t underlaying_type, shard_SyntaxSymbol_t parent, shard_NullableTypeSymbol_t* out_handle);
	SHARD_API void shard_NullableTypeSymbol_NullableTypeSymbol_destroy(shard_NullableTypeSymbol_t self);
	SHARD_API shard_StructSymbol_t shard_NullableTypeSymbol_get_underlaying_type(shard_NullableTypeSymbol_t self);
	SHARD_API shard_status_t shard_NullableTypeSymbol_operator_assign_by_nullable_type_symbol(shard_NullableTypeSymbol_t self, shard_NullableTypeSymbol_t other);
	SHARD_API shard_status_t shard_NullableTypeSymbol_operator_assign_by_nullable_type_symbol_move(shard_NullableTypeSymbol_t self, shard_NullableTypeSymbol_t other);
	SHARD_API shard_status_t shard_OperatorSymbol_OperatorSymbol_create_by_name(const wchar_t* name, shard_TokenType_t operator_token, shard_SyntaxSymbol_t parent, shard_OperatorSymbol_t* out_handle);
	SHARD_API shard_status_t shard_OperatorSymbol_OperatorSymbol_create_by_reference(const void* name, shard_TokenType_t operator_token, shard_SyntaxSymbol_t parent, shard_OperatorSymbol_t* out_handle);
	SHARD_API void shard_OperatorSymbol_OperatorSymbol_destroy(shard_OperatorSymbol_t self);
	SHARD_API shard_TokenType_t shard_OperatorSymbol_get_operator_token(shard_OperatorSymbol_t self);
	SHARD_API shard_status_t shard_OperatorSymbol_operator_assign_by_operator_symbol(shard_OperatorSymbol_t self, shard_OperatorSymbol_t other);
	SHARD_API shard_status_t shard_OperatorSymbol_operator_assign_by_operator_symbol_move(shard_OperatorSymbol_t self, shard_OperatorSymbol_t other);
	SHARD_API shard_status_t shard_OperatorSymbol_set_operator_token(shard_OperatorSymbol_t self, shard_TokenType_t operator_token);
	SHARD_API shard_status_t shard_ParameterSymbol_ParameterSymbol_create_by_name(const wchar_t* name, shard_SyntaxSymbol_t parent, shard_ParameterSymbol_t* out_handle);
	SHARD_API shard_status_t shard_ParameterSymbol_ParameterSymbol_create_by_overload_with_escape_contract(const void* name, shard_SyntaxSymbol_t parent, shard_EscapeContract_t escapeContract, shard_ParameterSymbol_t* out_handle);
	SHARD_API shard_status_t shard_ParameterSymbol_ParameterSymbol_create_by_reference(const void* name, shard_SyntaxSymbol_t parent, shard_ParameterSymbol_t* out_handle);
	SHARD_API void shard_ParameterSymbol_ParameterSymbol_destroy(shard_ParameterSymbol_t self);
	SHARD_API shard_EscapeContract_t shard_ParameterSymbol_get_escape_contract(shard_ParameterSymbol_t self);
	SHARD_API shard_StructSymbol_t shard_ParameterSymbol_get_type(shard_ParameterSymbol_t self);
	SHARD_API shard_status_t shard_ParameterSymbol_operator_assign_by_parameter_symbol(shard_ParameterSymbol_t self, shard_ParameterSymbol_t other);
	SHARD_API shard_status_t shard_ParameterSymbol_operator_assign_by_parameter_symbol_move(shard_ParameterSymbol_t self, shard_ParameterSymbol_t other);
	SHARD_API shard_status_t shard_ParameterSymbol_set_escape_contract(shard_ParameterSymbol_t self, shard_EscapeContract_t escapeContract);
	SHARD_API shard_status_t shard_ParameterSymbol_set_type(shard_ParameterSymbol_t self, shard_StructSymbol_t type);
	SHARD_API shard_status_t shard_PropertySymbol_PropertySymbol_create_by_name(const wchar_t* name, shard_SyntaxKind_t kind, shard_SyntaxSymbol_t parent, shard_PropertySymbol_t* out_handle);
	SHARD_API shard_status_t shard_PropertySymbol_PropertySymbol_create_by_reference(const void* name, shard_SyntaxKind_t kind, shard_SyntaxSymbol_t parent, shard_PropertySymbol_t* out_handle);
	SHARD_API void shard_PropertySymbol_PropertySymbol_destroy(shard_PropertySymbol_t self);
	SHARD_API shard_FieldSymbol_t shard_PropertySymbol_get_backing_field(shard_PropertySymbol_t self);
	SHARD_API shard_AccessorSymbol_t shard_PropertySymbol_get_getter(shard_PropertySymbol_t self);
	SHARD_API shard_StructSymbol_t shard_PropertySymbol_get_return_type(shard_PropertySymbol_t self);
	SHARD_API shard_AccessorSymbol_t shard_PropertySymbol_get_setter(shard_PropertySymbol_t self);
	SHARD_API shard_status_t shard_PropertySymbol_operator_assign_by_property_symbol(shard_PropertySymbol_t self, shard_PropertySymbol_t other);
	SHARD_API shard_status_t shard_PropertySymbol_operator_assign_by_property_symbol_move(shard_PropertySymbol_t self, shard_PropertySymbol_t other);
	SHARD_API shard_status_t shard_PropertySymbol_set_backing_field(shard_PropertySymbol_t self, shard_FieldSymbol_t backing_field);
	SHARD_API shard_status_t shard_PropertySymbol_set_getter(shard_PropertySymbol_t self, shard_AccessorSymbol_t getter);
	SHARD_API shard_status_t shard_PropertySymbol_set_return_type(shard_PropertySymbol_t self, shard_StructSymbol_t return_type);
	SHARD_API shard_status_t shard_PropertySymbol_set_setter(shard_PropertySymbol_t self, shard_AccessorSymbol_t setter);
	SHARD_API shard_status_t shard_SemanticAnalyzer_SemanticAnalyzer_create(shard_DiagnosticsContext_t diagnostics, shard_SemanticAnalyzer_t* out_handle);
	SHARD_API void shard_SemanticAnalyzer_SemanticAnalyzer_destroy(shard_SemanticAnalyzer_t self);
	SHARD_API shard_status_t shard_SemanticAnalyzer_analyze(shard_SemanticAnalyzer_t self, shard_SyntaxTree_t tree, shard_SemanticModel_t model);
	SHARD_API shard_status_t shard_SemanticModel_SemanticModel_create(shard_SyntaxTree_t tree, shard_SemanticModel_t* out_handle);
	SHARD_API void shard_SemanticModel_SemanticModel_destroy(shard_SemanticModel_t self);
	SHARD_API int shard_SemanticModel_are_types_equal(shard_StructSymbol_t left, shard_StructSymbol_t right);
	SHARD_API int shard_SemanticModel_contains_type_parameter(shard_SemanticModel_t self, shard_StructSymbol_t type);
	SHARD_API shard_FieldSymbol_t shard_SemanticModel_find_field_by_name(shard_SemanticModel_t self, shard_StructSymbol_t type, const wchar_t* name);
	SHARD_API shard_MethodSymbol_t shard_SemanticModel_find_interface_implementation(shard_SemanticModel_t self, shard_StructSymbol_t receiverType, shard_MethodSymbol_t interfaceMethod, shard_GenericTypeSymbol_t interfaceWithin);
	SHARD_API shard_StructSymbol_t shard_SemanticModel_find_type_by_name(shard_SemanticModel_t self, const wchar_t* fullName);
	SHARD_API shard_StructSymbol_t shard_SemanticModel_get_async_call_type(shard_SemanticModel_t self, shard_StructSymbol_t resultType);
	SHARD_API shard_StructSymbol_t shard_SemanticModel_get_await_result_type(shard_SemanticModel_t self, shard_StructSymbol_t type);
	SHARD_API shard_StructSymbol_t shard_SemanticModel_get_constructor_return_type(shard_SemanticModel_t self, shard_ConstructorSymbol_t constructor, shard_GenericTypeSymbol_t within);
	SHARD_API shard_StructSymbol_t shard_SemanticModel_get_expression_type(shard_SemanticModel_t self, shard_ExpressionSyntax_t expression);
	SHARD_API shard_StructSymbol_t shard_SemanticModel_get_field_type(shard_SemanticModel_t self, shard_FieldSymbol_t field, shard_GenericTypeSymbol_t within);
	SHARD_API shard_StructSymbol_t shard_SemanticModel_get_method_return_type(shard_SemanticModel_t self, shard_MethodSymbol_t method, shard_GenericTypeSymbol_t within);
	SHARD_API shard_status_t shard_SemanticModel_get_nullable_conversion(shard_SemanticModel_t self, shard_ExpressionSyntax_t expression, shard_NullableConversion_t* out_value);
	SHARD_API shard_StructSymbol_t shard_SemanticModel_get_property_type(shard_SemanticModel_t self, shard_PropertySymbol_t property, shard_GenericTypeSymbol_t within);
	SHARD_API shard_SymbolTable_t shard_SemanticModel_get_table(shard_SemanticModel_t self);
	SHARD_API shard_SyntaxTree_t shard_SemanticModel_get_tree(shard_SemanticModel_t self);
	SHARD_API shard_status_t shard_SemanticModel_get_type_display_name(shard_SemanticModel_t self, shard_StructSymbol_t type, wchar_t* buffer, size_t buffer_len, size_t* out_len);
	SHARD_API int shard_SemanticModel_is_assignable_to(shard_SemanticModel_t self, shard_StructSymbol_t target, shard_StructSymbol_t source);
	SHARD_API int shard_SemanticModel_is_null_type(shard_SemanticModel_t self, shard_StructSymbol_t type);
	SHARD_API int shard_SemanticModel_is_primitive_type(shard_SemanticModel_t self, shard_StructSymbol_t type);
	SHARD_API int shard_SemanticModel_is_reference_shaped(shard_SemanticModel_t self, shard_StructSymbol_t type);
	SHARD_API int shard_SemanticModel_is_task_or_task_like(shard_SemanticModel_t self, shard_StructSymbol_t type);
	SHARD_API shard_status_t shard_SemanticModel_operator_assign(shard_SemanticModel_t self, shard_SemanticModel_t SemanticModel);
	SHARD_API shard_GenericTypeSymbol_t shard_SemanticModel_resolve_enumerable(shard_SemanticModel_t self, shard_StructSymbol_t type);
	SHARD_API int shard_SemanticModel_resolve_indexable(shard_SemanticModel_t self, shard_StructSymbol_t type, void* outCount, void* outIndexator);
	SHARD_API shard_StructSymbol_t shard_SemanticModel_resolve_runtime_type_argument(shard_SemanticModel_t self, shard_StructSymbol_t type, const shard_TypeArgumentResolver_t resolveParameter);
	SHARD_API shard_IndexatorSymbol_t shard_SemanticModel_resolve_virtual_indexator(shard_SemanticModel_t self, shard_StructSymbol_t type, shard_IndexatorSymbol_t interfaceMember, shard_GenericTypeSymbol_t within);
	SHARD_API shard_PropertySymbol_t shard_SemanticModel_resolve_virtual_property(shard_SemanticModel_t self, shard_StructSymbol_t type, shard_PropertySymbol_t interfaceMember, shard_GenericTypeSymbol_t within);
	SHARD_API shard_status_t shard_SemanticModel_set_expression_type(shard_SemanticModel_t self, shard_ExpressionSyntax_t expression, shard_StructSymbol_t type);
	SHARD_API shard_status_t shard_SemanticModel_set_nullable_conversion(shard_SemanticModel_t self, shard_ExpressionSyntax_t expression, shard_NullableConversion_t conversion);
	SHARD_API shard_StructSymbol_t shard_SemanticModel_substitute_type_by_generic_type_symbol(shard_SemanticModel_t self, shard_StructSymbol_t type, shard_GenericTypeSymbol_t within);
	SHARD_API shard_StructSymbol_t shard_SemanticModel_substitute_type_by_span_struct_symbol_const(shard_SemanticModel_t self, shard_StructSymbol_t type, shard_StructSymbol_t* typeArguments, size_t typeArguments_count);
	SHARD_API int shard_SemanticModel_try_resolve_generic_arguments(shard_SemanticModel_t self, shard_StructSymbol_t type, const shard_TypeArgumentResolver_t resolveParameter, shard_StructSymbol_t* outBaseType, shard_StructSymbol_t* outGenericArgs, size_t bufferLen, size_t* outLen);
	SHARD_API int shard_SemanticModel_type_implements_interface(shard_SemanticModel_t self, shard_StructSymbol_t type, shard_InterfaceSymbol_t interface);
	SHARD_API int shard_SemanticModel_type_satisfies_constraint(shard_SemanticModel_t self, shard_StructSymbol_t typeArgument, shard_StructSymbol_t constraint);
	SHARD_API shard_status_t shard_SemanticScope_SemanticScope_create(shard_SyntaxSymbol_t owner, shard_SemanticScope_t parent, shard_SemanticScope_t* out_handle);
	SHARD_API void shard_SemanticScope_SemanticScope_destroy(shard_SemanticScope_t self);
	SHARD_API shard_status_t shard_SemanticScope_add_imported_namespace(shard_SemanticScope_t self, shard_NamespaceSymbol_t namespaceSymbol);
	SHARD_API shard_status_t shard_SemanticScope_declare_symbol(shard_SemanticScope_t self, shard_SyntaxSymbol_t symbol);
	SHARD_API shard_SyntaxSymbol_t shard_SemanticScope_find_local_by_name(shard_SemanticScope_t self, const wchar_t* name);
	SHARD_API shard_SyntaxSymbol_t shard_SemanticScope_find_local_by_reference(shard_SemanticScope_t self, const void* name);
	SHARD_API shard_status_t shard_SemanticScope_find_overloads(shard_SemanticScope_t self, const wchar_t* name, shard_SyntaxSymbol_t* buffer, size_t buffer_len, size_t* out_len);
	SHARD_API shard_status_t shard_SemanticScope_get_imported_namespaces(shard_SemanticScope_t self, shard_NamespaceSymbol_t* buffer, size_t buffer_len, size_t* out_len);
	SHARD_API shard_NamespaceSymbol_t shard_SemanticScope_get_namespace(shard_SemanticScope_t self);
	SHARD_API shard_SyntaxSymbol_t shard_SemanticScope_get_owner(shard_SemanticScope_t self);
	SHARD_API shard_SemanticScope_t shard_SemanticScope_get_parent(shard_SemanticScope_t self);
	SHARD_API shard_SyntaxSymbol_t shard_SemanticScope_lookup_by_name(shard_SemanticScope_t self, const wchar_t* name);
	SHARD_API shard_SyntaxSymbol_t shard_SemanticScope_lookup_by_reference(shard_SemanticScope_t self, const void* name);
	SHARD_API shard_status_t shard_SemanticScope_operator_assign(shard_SemanticScope_t self, shard_SemanticScope_t other);
	SHARD_API shard_status_t shard_SemanticScope_set_namespace(shard_SemanticScope_t self, shard_NamespaceSymbol_t namespaceSymbol);
	SHARD_API shard_status_t shard_SemanticVisitor_SemanticVisitor_create(shard_SemanticModel_t model, shard_DiagnosticsContext_t diagnostics, shard_SemanticVisitor_t* out_handle);
	SHARD_API void shard_SemanticVisitor_SemanticVisitor_destroy(shard_SemanticVisitor_t self);
	SHARD_API shard_SemanticScope_t shard_SemanticVisitor_get_current_scope(shard_SemanticVisitor_t self);
	SHARD_API shard_status_t shard_SemanticVisitor_operator_assign_by_semantic_visitor(shard_SemanticVisitor_t self, shard_SemanticVisitor_t other);
	SHARD_API shard_status_t shard_SemanticVisitor_operator_assign_by_semantic_visitor_move(shard_SemanticVisitor_t self, shard_SemanticVisitor_t other);
	SHARD_API shard_status_t shard_SemanticVisitor_pop_scope(shard_SemanticVisitor_t self);
	SHARD_API shard_status_t shard_SemanticVisitor_pop_scope_stack(shard_SemanticVisitor_t self);
	SHARD_API shard_status_t shard_SemanticVisitor_push_scope(shard_SemanticVisitor_t self, shard_SyntaxSymbol_t symbol);
	SHARD_API int shard_StandardTypes(int value);
	SHARD_API shard_status_t shard_StructSymbol_StructSymbol_create_by_name(const wchar_t* name, shard_SyntaxKind_t kind, shard_SyntaxSymbol_t parent, shard_StructSymbol_t* out_handle);
	SHARD_API shard_status_t shard_StructSymbol_StructSymbol_create_by_reference(const void* name, shard_SyntaxKind_t kind, shard_SyntaxSymbol_t parent, shard_StructSymbol_t* out_handle);
	SHARD_API void shard_StructSymbol_StructSymbol_destroy(shard_StructSymbol_t self);
	SHARD_API int shard_StructSymbol_is_type(shard_StructSymbol_t self);
	SHARD_API shard_status_t shard_StructSymbol_on_symbol_declared(shard_StructSymbol_t self, shard_SyntaxSymbol_t symbol);
	SHARD_API shard_status_t shard_StructSymbol_operator_assign_by_struct_symbol(shard_StructSymbol_t self, shard_StructSymbol_t other);
	SHARD_API shard_status_t shard_StructSymbol_operator_assign_by_struct_symbol_move(shard_StructSymbol_t self, shard_StructSymbol_t other);
	SHARD_API int shard_SymbolAccesibility(int value);
	SHARD_API shard_status_t shard_SymbolBuilder_AccessorSymbol_SymbolBuilder_create_from_context(shard_CompilationContext_t context, shard_AccessorSymbol_t symbol, shard_SymbolBuilder_AccessorSymbol_t* out_handle);
	SHARD_API shard_status_t shard_SymbolBuilder_AccessorSymbol_SymbolBuilder_create_from_context_with_symbol_accesibility_and_property_symbol(shard_CompilationContext_t context, int isGetter, shard_SymbolAccesibility_t access, shard_PropertySymbol_t property, shard_SymbolBuilder_AccessorSymbol_t* out_handle);
	SHARD_API shard_status_t shard_SymbolBuilder_AccessorSymbol_SymbolBuilder_create_from_table(shard_SymbolTable_t table, shard_AccessorSymbol_t symbol, shard_SymbolBuilder_AccessorSymbol_t* out_handle);
	SHARD_API shard_status_t shard_SymbolBuilder_AccessorSymbol_SymbolBuilder_create_from_table_with_symbol_accesibility_and_property_symbol(shard_SymbolTable_t table, int isGetter, shard_SymbolAccesibility_t access, shard_PropertySymbol_t property, shard_SymbolBuilder_AccessorSymbol_t* out_handle);
	SHARD_API void shard_SymbolBuilder_AccessorSymbol_SymbolBuilder_destroy(shard_SymbolBuilder_AccessorSymbol_t self);
	SHARD_API shard_SymbolBuilder_AccessorSymbol_t shard_SymbolBuilder_AccessorSymbol_add_parameter(shard_SymbolBuilder_AccessorSymbol_t self, const wchar_t* name, shard_StructSymbol_t type, shard_EscapeContract_t escapeContract);
	SHARD_API shard_SymbolBuilder_AccessorSymbol_t shard_SymbolBuilder_AccessorSymbol_promise_pure_function(shard_SymbolBuilder_AccessorSymbol_t self, int value_);
	SHARD_API shard_SymbolBuilder_AccessorSymbol_t shard_SymbolBuilder_AccessorSymbol_set_callback(shard_SymbolBuilder_AccessorSymbol_t self, shard_func_handler_t callback);
	SHARD_API shard_SymbolBuilder_AccessorSymbol_t shard_SymbolBuilder_AccessorSymbol_set_has_unknown_side_effects(shard_SymbolBuilder_AccessorSymbol_t self, int value_);
	SHARD_API shard_SymbolBuilder_AccessorSymbol_t shard_SymbolBuilder_AccessorSymbol_set_instance_escape(shard_SymbolBuilder_AccessorSymbol_t self, shard_EscapeContract_t escapeContract);
	SHARD_API shard_SymbolBuilder_AccessorSymbol_t shard_SymbolBuilder_AccessorSymbol_set_may_throw(shard_SymbolBuilder_AccessorSymbol_t self, int value_);
	SHARD_API shard_SymbolBuilder_AccessorSymbol_t shard_SymbolBuilder_AccessorSymbol_set_mutates_arguments(shard_SymbolBuilder_AccessorSymbol_t self, int value_);
	SHARD_API shard_SymbolBuilder_AccessorSymbol_t shard_SymbolBuilder_AccessorSymbol_set_mutates_instance(shard_SymbolBuilder_AccessorSymbol_t self, int value_);
	SHARD_API shard_SymbolBuilder_AccessorSymbol_t shard_SymbolBuilder_AccessorSymbol_set_mutates_static(shard_SymbolBuilder_AccessorSymbol_t self, int value_);
	SHARD_API shard_SymbolBuilder_AccessorSymbol_t shard_SymbolBuilder_AccessorSymbol_set_throws_type(shard_SymbolBuilder_AccessorSymbol_t self, shard_StructSymbol_t type);
	SHARD_API shard_status_t shard_SymbolBuilder_ConstructorSymbol_SymbolBuilder_create_from_context(shard_CompilationContext_t context, shard_SymbolAccesibility_t access, shard_SyntaxSymbol_t parent, shard_SymbolBuilder_ConstructorSymbol_t* out_handle);
	SHARD_API shard_status_t shard_SymbolBuilder_ConstructorSymbol_SymbolBuilder_create_from_table(shard_SymbolTable_t table, shard_SymbolAccesibility_t access, shard_SyntaxSymbol_t parent, shard_SymbolBuilder_ConstructorSymbol_t* out_handle);
	SHARD_API void shard_SymbolBuilder_ConstructorSymbol_SymbolBuilder_destroy(shard_SymbolBuilder_ConstructorSymbol_t self);
	SHARD_API shard_SymbolBuilder_ConstructorSymbol_t shard_SymbolBuilder_ConstructorSymbol_add_parameter(shard_SymbolBuilder_ConstructorSymbol_t self, const wchar_t* name, shard_StructSymbol_t type, shard_EscapeContract_t escapeContract);
	SHARD_API shard_SymbolBuilder_ConstructorSymbol_t shard_SymbolBuilder_ConstructorSymbol_promise_pure_function(shard_SymbolBuilder_ConstructorSymbol_t self, int value_);
	SHARD_API shard_SymbolBuilder_ConstructorSymbol_t shard_SymbolBuilder_ConstructorSymbol_set_callback(shard_SymbolBuilder_ConstructorSymbol_t self, shard_func_handler_t callback);
	SHARD_API shard_SymbolBuilder_ConstructorSymbol_t shard_SymbolBuilder_ConstructorSymbol_set_has_unknown_side_effects(shard_SymbolBuilder_ConstructorSymbol_t self, int value_);
	SHARD_API shard_SymbolBuilder_ConstructorSymbol_t shard_SymbolBuilder_ConstructorSymbol_set_instance_escape(shard_SymbolBuilder_ConstructorSymbol_t self, shard_EscapeContract_t escapeContract);
	SHARD_API shard_SymbolBuilder_ConstructorSymbol_t shard_SymbolBuilder_ConstructorSymbol_set_may_throw(shard_SymbolBuilder_ConstructorSymbol_t self, int value_);
	SHARD_API shard_SymbolBuilder_ConstructorSymbol_t shard_SymbolBuilder_ConstructorSymbol_set_mutates_arguments(shard_SymbolBuilder_ConstructorSymbol_t self, int value_);
	SHARD_API shard_SymbolBuilder_ConstructorSymbol_t shard_SymbolBuilder_ConstructorSymbol_set_mutates_instance(shard_SymbolBuilder_ConstructorSymbol_t self, int value_);
	SHARD_API shard_SymbolBuilder_ConstructorSymbol_t shard_SymbolBuilder_ConstructorSymbol_set_mutates_static(shard_SymbolBuilder_ConstructorSymbol_t self, int value_);
	SHARD_API shard_SymbolBuilder_ConstructorSymbol_t shard_SymbolBuilder_ConstructorSymbol_set_throws_type(shard_SymbolBuilder_ConstructorSymbol_t self, shard_StructSymbol_t type);
	SHARD_API shard_status_t shard_SymbolBuilder_DelegateTypeSymbol_SymbolBuilder_create_from_context(shard_CompilationContext_t context, const wchar_t* name, shard_StructSymbol_t returnType, shard_SyntaxSymbol_t parent, shard_SymbolBuilder_DelegateTypeSymbol_t* out_handle);
	SHARD_API shard_status_t shard_SymbolBuilder_DelegateTypeSymbol_SymbolBuilder_create_from_table(shard_SymbolTable_t table, const wchar_t* name, shard_StructSymbol_t returnType, shard_SyntaxSymbol_t parent, shard_SymbolBuilder_DelegateTypeSymbol_t* out_handle);
	SHARD_API void shard_SymbolBuilder_DelegateTypeSymbol_SymbolBuilder_destroy(shard_SymbolBuilder_DelegateTypeSymbol_t self);
	SHARD_API shard_SymbolBuilder_DelegateTypeSymbol_t shard_SymbolBuilder_DelegateTypeSymbol_add_parameter(shard_SymbolBuilder_DelegateTypeSymbol_t self, const wchar_t* name, shard_StructSymbol_t type);
	SHARD_API shard_status_t shard_SymbolBuilder_DelegateTypeSymbol_add_type_parameter(shard_SymbolBuilder_DelegateTypeSymbol_t self, const wchar_t* name, shard_SymbolBuilder_TypeParameterSymbol_t* out_value);
	SHARD_API shard_SymbolBuilder_DelegateTypeSymbol_t shard_SymbolBuilder_DelegateTypeSymbol_declare_global(shard_SymbolBuilder_DelegateTypeSymbol_t self);
	SHARD_API shard_SymbolBuilder_DelegateTypeSymbol_t shard_SymbolBuilder_DelegateTypeSymbol_set_is_async(shard_SymbolBuilder_DelegateTypeSymbol_t self, int value_);
	SHARD_API shard_status_t shard_SymbolBuilder_EnumSymbol_SymbolBuilder_create_from_context(shard_CompilationContext_t context, const wchar_t* name, int isFlags, shard_SyntaxSymbol_t parent, shard_SymbolBuilder_EnumSymbol_t* out_handle);
	SHARD_API shard_status_t shard_SymbolBuilder_EnumSymbol_SymbolBuilder_create_from_table(shard_SymbolTable_t table, const wchar_t* name, int isFlags, shard_SyntaxSymbol_t parent, shard_SymbolBuilder_EnumSymbol_t* out_handle);
	SHARD_API void shard_SymbolBuilder_EnumSymbol_SymbolBuilder_destroy(shard_SymbolBuilder_EnumSymbol_t self);
	SHARD_API shard_SymbolBuilder_EnumSymbol_t shard_SymbolBuilder_EnumSymbol_add_value(shard_SymbolBuilder_EnumSymbol_t self, const wchar_t* name, int64_t value_);
	SHARD_API shard_SymbolBuilder_EnumSymbol_t shard_SymbolBuilder_EnumSymbol_set_flags(shard_SymbolBuilder_EnumSymbol_t self, int value_);
	SHARD_API shard_status_t shard_SymbolBuilder_FieldSymbol_SymbolBuilder_create_from_context(shard_CompilationContext_t context, shard_FieldSymbol_t symbol, shard_SymbolBuilder_FieldSymbol_t* out_handle);
	SHARD_API shard_status_t shard_SymbolBuilder_FieldSymbol_SymbolBuilder_create_from_context_with_struct_symbol_and_symbol_linking_and_symbol_accesibility_and_syntax_symbol(shard_CompilationContext_t context, const wchar_t* name, shard_StructSymbol_t type, shard_SymbolLinking_t linking, shard_SymbolAccesibility_t access, shard_SyntaxSymbol_t parent, shard_SymbolBuilder_FieldSymbol_t* out_handle);
	SHARD_API shard_status_t shard_SymbolBuilder_FieldSymbol_SymbolBuilder_create_from_table(shard_SymbolTable_t table, shard_FieldSymbol_t symbol, shard_SymbolBuilder_FieldSymbol_t* out_handle);
	SHARD_API shard_status_t shard_SymbolBuilder_FieldSymbol_SymbolBuilder_create_from_table_with_struct_symbol_and_symbol_linking_and_symbol_accesibility_and_syntax_symbol(shard_SymbolTable_t table, const wchar_t* name, shard_StructSymbol_t type, shard_SymbolLinking_t linking, shard_SymbolAccesibility_t access, shard_SyntaxSymbol_t parent, shard_SymbolBuilder_FieldSymbol_t* out_handle);
	SHARD_API void shard_SymbolBuilder_FieldSymbol_SymbolBuilder_destroy(shard_SymbolBuilder_FieldSymbol_t self);
	SHARD_API shard_status_t shard_SymbolBuilder_IndexatorSymbol_SymbolBuilder_create_from_context(shard_CompilationContext_t context, const wchar_t* name, shard_StructSymbol_t type, shard_SymbolLinking_t linking, shard_SymbolAccesibility_t access, shard_SyntaxSymbol_t parent, shard_SymbolBuilder_IndexatorSymbol_t* out_handle);
	SHARD_API shard_status_t shard_SymbolBuilder_IndexatorSymbol_SymbolBuilder_create_from_table(shard_SymbolTable_t table, const wchar_t* name, shard_StructSymbol_t type, shard_SymbolLinking_t linking, shard_SymbolAccesibility_t access, shard_SyntaxSymbol_t parent, shard_SymbolBuilder_IndexatorSymbol_t* out_handle);
	SHARD_API void shard_SymbolBuilder_IndexatorSymbol_SymbolBuilder_destroy(shard_SymbolBuilder_IndexatorSymbol_t self);
	SHARD_API shard_status_t shard_SymbolBuilder_IndexatorSymbol_add_getter(shard_SymbolBuilder_IndexatorSymbol_t self, shard_SymbolAccesibility_t access, shard_SymbolBuilder_AccessorSymbol_t* out_value);
	SHARD_API shard_SymbolBuilder_IndexatorSymbol_t shard_SymbolBuilder_IndexatorSymbol_add_parameter(shard_SymbolBuilder_IndexatorSymbol_t self, const wchar_t* name, shard_StructSymbol_t type, shard_EscapeContract_t escapeContract);
	SHARD_API shard_status_t shard_SymbolBuilder_IndexatorSymbol_add_setter(shard_SymbolBuilder_IndexatorSymbol_t self, shard_SymbolAccesibility_t access, shard_SymbolBuilder_AccessorSymbol_t* out_value);
	SHARD_API shard_status_t shard_SymbolBuilder_InterfaceSymbol_SymbolBuilder_create_from_context(shard_CompilationContext_t context, const wchar_t* name, shard_SyntaxSymbol_t parent, shard_SymbolBuilder_InterfaceSymbol_t* out_handle);
	SHARD_API shard_status_t shard_SymbolBuilder_InterfaceSymbol_SymbolBuilder_create_from_table(shard_SymbolTable_t table, const wchar_t* name, shard_SyntaxSymbol_t parent, shard_SymbolBuilder_InterfaceSymbol_t* out_handle);
	SHARD_API void shard_SymbolBuilder_InterfaceSymbol_SymbolBuilder_destroy(shard_SymbolBuilder_InterfaceSymbol_t self);
	SHARD_API shard_status_t shard_SymbolBuilder_InterfaceSymbol_add_indexator(shard_SymbolBuilder_InterfaceSymbol_t self, shard_StructSymbol_t type, shard_SymbolLinking_t linking, shard_SymbolAccesibility_t access, shard_SymbolBuilder_IndexatorSymbol_t* out_value);
	SHARD_API shard_status_t shard_SymbolBuilder_InterfaceSymbol_add_method(shard_SymbolBuilder_InterfaceSymbol_t self, const wchar_t* name, shard_StructSymbol_t returnType, shard_SymbolLinking_t linking, shard_SymbolAccesibility_t access, shard_SymbolBuilder_MethodSymbol_t* out_value);
	SHARD_API shard_status_t shard_SymbolBuilder_InterfaceSymbol_add_property(shard_SymbolBuilder_InterfaceSymbol_t self, const wchar_t* name, shard_StructSymbol_t type, shard_SymbolLinking_t linking, shard_SymbolAccesibility_t access, shard_SymbolBuilder_PropertySymbol_t* out_value);
	SHARD_API shard_status_t shard_SymbolBuilder_InterfaceSymbol_add_type_parameter(shard_SymbolBuilder_InterfaceSymbol_t self, const wchar_t* name, shard_SymbolBuilder_TypeParameterSymbol_t* out_value);
	SHARD_API shard_SymbolBuilder_InterfaceSymbol_t shard_SymbolBuilder_InterfaceSymbol_declare_global(shard_SymbolBuilder_InterfaceSymbol_t self);
	SHARD_API shard_SymbolBuilder_InterfaceSymbol_t shard_SymbolBuilder_InterfaceSymbol_implements(shard_SymbolBuilder_InterfaceSymbol_t self, shard_StructSymbol_t interface);
	SHARD_API shard_status_t shard_SymbolBuilder_MethodSymbol_SymbolBuilder_create_from_context(shard_CompilationContext_t context, shard_MethodSymbol_t symbol, shard_SymbolBuilder_MethodSymbol_t* out_handle);
	SHARD_API shard_status_t shard_SymbolBuilder_MethodSymbol_SymbolBuilder_create_from_context_with_struct_symbol_and_symbol_linking_and_symbol_accesibility_and_syntax_symbol(shard_CompilationContext_t context, const wchar_t* name, shard_StructSymbol_t returnType, shard_SymbolLinking_t linking, shard_SymbolAccesibility_t access, shard_SyntaxSymbol_t parent, shard_SymbolBuilder_MethodSymbol_t* out_handle);
	SHARD_API shard_status_t shard_SymbolBuilder_MethodSymbol_SymbolBuilder_create_from_table(shard_SymbolTable_t table, shard_MethodSymbol_t symbol, shard_SymbolBuilder_MethodSymbol_t* out_handle);
	SHARD_API shard_status_t shard_SymbolBuilder_MethodSymbol_SymbolBuilder_create_from_table_with_struct_symbol_and_symbol_linking_and_symbol_accesibility_and_syntax_symbol(shard_SymbolTable_t table, const wchar_t* name, shard_StructSymbol_t returnType, shard_SymbolLinking_t linking, shard_SymbolAccesibility_t access, shard_SyntaxSymbol_t parent, shard_SymbolBuilder_MethodSymbol_t* out_handle);
	SHARD_API void shard_SymbolBuilder_MethodSymbol_SymbolBuilder_destroy(shard_SymbolBuilder_MethodSymbol_t self);
	SHARD_API shard_SymbolBuilder_MethodSymbol_t shard_SymbolBuilder_MethodSymbol_add_parameter(shard_SymbolBuilder_MethodSymbol_t self, const wchar_t* name, shard_StructSymbol_t type, shard_EscapeContract_t escapeContract);
	SHARD_API shard_status_t shard_SymbolBuilder_MethodSymbol_add_type_parameter(shard_SymbolBuilder_MethodSymbol_t self, const wchar_t* name, shard_SymbolBuilder_TypeParameterSymbol_t* out_value);
	SHARD_API shard_SymbolBuilder_MethodSymbol_t shard_SymbolBuilder_MethodSymbol_declare_global(shard_SymbolBuilder_MethodSymbol_t self);
	SHARD_API shard_SymbolBuilder_MethodSymbol_t shard_SymbolBuilder_MethodSymbol_promise_pure_function(shard_SymbolBuilder_MethodSymbol_t self, int value_);
	SHARD_API shard_SymbolBuilder_MethodSymbol_t shard_SymbolBuilder_MethodSymbol_set_async_handler(shard_SymbolBuilder_MethodSymbol_t self, shard_async_func_handler_t handler);
	SHARD_API shard_SymbolBuilder_MethodSymbol_t shard_SymbolBuilder_MethodSymbol_set_callback_async(shard_SymbolBuilder_MethodSymbol_t self, shard_async_func_handler_t callback);
	SHARD_API shard_SymbolBuilder_MethodSymbol_t shard_SymbolBuilder_MethodSymbol_set_callback_sync(shard_SymbolBuilder_MethodSymbol_t self, shard_func_handler_t callback);
	SHARD_API shard_SymbolBuilder_MethodSymbol_t shard_SymbolBuilder_MethodSymbol_set_handler(shard_SymbolBuilder_MethodSymbol_t self, shard_func_handler_t handler);
	SHARD_API shard_SymbolBuilder_MethodSymbol_t shard_SymbolBuilder_MethodSymbol_set_has_unknown_side_effects(shard_SymbolBuilder_MethodSymbol_t self, int value_);
	SHARD_API shard_SymbolBuilder_MethodSymbol_t shard_SymbolBuilder_MethodSymbol_set_instance_escape(shard_SymbolBuilder_MethodSymbol_t self, shard_EscapeContract_t escapeContract);
	SHARD_API shard_SymbolBuilder_MethodSymbol_t shard_SymbolBuilder_MethodSymbol_set_may_throw(shard_SymbolBuilder_MethodSymbol_t self, int value_);
	SHARD_API shard_SymbolBuilder_MethodSymbol_t shard_SymbolBuilder_MethodSymbol_set_mutates_arguments(shard_SymbolBuilder_MethodSymbol_t self, int value_);
	SHARD_API shard_SymbolBuilder_MethodSymbol_t shard_SymbolBuilder_MethodSymbol_set_mutates_instance(shard_SymbolBuilder_MethodSymbol_t self, int value_);
	SHARD_API shard_SymbolBuilder_MethodSymbol_t shard_SymbolBuilder_MethodSymbol_set_mutates_static(shard_SymbolBuilder_MethodSymbol_t self, int value_);
	SHARD_API shard_SymbolBuilder_MethodSymbol_t shard_SymbolBuilder_MethodSymbol_set_throws_type(shard_SymbolBuilder_MethodSymbol_t self, shard_StructSymbol_t type);
	SHARD_API shard_status_t shard_SymbolBuilder_NamespaceSymbol_SymbolBuilder_create_from_context(shard_CompilationContext_t context, const wchar_t* name, shard_NamespaceSymbol_t parent, shard_SymbolBuilder_NamespaceSymbol_t* out_handle);
	SHARD_API shard_status_t shard_SymbolBuilder_NamespaceSymbol_SymbolBuilder_create_from_table(shard_SymbolTable_t table, const wchar_t* name, shard_NamespaceSymbol_t parent, shard_SymbolBuilder_NamespaceSymbol_t* out_handle);
	SHARD_API void shard_SymbolBuilder_NamespaceSymbol_SymbolBuilder_destroy(shard_SymbolBuilder_NamespaceSymbol_t self);
	SHARD_API shard_status_t shard_SymbolBuilder_NamespaceSymbol_add_delegate(shard_SymbolBuilder_NamespaceSymbol_t self, const wchar_t* name, shard_StructSymbol_t returnType, shard_SymbolAccesibility_t access, shard_SymbolBuilder_DelegateTypeSymbol_t* out_value);
	SHARD_API shard_status_t shard_SymbolBuilder_NamespaceSymbol_add_enum(shard_SymbolBuilder_NamespaceSymbol_t self, const wchar_t* name, int isFlags, shard_SymbolAccesibility_t access, shard_SymbolBuilder_EnumSymbol_t* out_value);
	SHARD_API shard_status_t shard_SymbolBuilder_NamespaceSymbol_add_interface(shard_SymbolBuilder_NamespaceSymbol_t self, const wchar_t* name, shard_SymbolAccesibility_t access, shard_SymbolBuilder_InterfaceSymbol_t* out_value);
	SHARD_API shard_status_t shard_SymbolBuilder_NamespaceSymbol_add_method(shard_SymbolBuilder_NamespaceSymbol_t self, const wchar_t* name, shard_StructSymbol_t returnType, shard_SymbolLinking_t linking, shard_SymbolAccesibility_t access, shard_SymbolBuilder_MethodSymbol_t* out_value);
	SHARD_API shard_status_t shard_SymbolBuilder_NamespaceSymbol_add_namespace(shard_SymbolBuilder_NamespaceSymbol_t self, const wchar_t* name, shard_SymbolBuilder_NamespaceSymbol_t* out_value);
	SHARD_API shard_status_t shard_SymbolBuilder_NamespaceSymbol_add_struct(shard_SymbolBuilder_NamespaceSymbol_t self, const wchar_t* name, shard_SymbolLinking_t linking, shard_SymbolAccesibility_t access, shard_SymbolBuilder_StructSymbol_t* out_value);
	SHARD_API shard_status_t shard_SymbolBuilder_OperatorSymbol_SymbolBuilder_create_from_context(shard_CompilationContext_t context, shard_TokenType_t operatorToken, shard_StructSymbol_t returnType, shard_SymbolLinking_t linking, shard_SymbolAccesibility_t access, shard_SyntaxSymbol_t parent, shard_SymbolBuilder_OperatorSymbol_t* out_handle);
	SHARD_API shard_status_t shard_SymbolBuilder_OperatorSymbol_SymbolBuilder_create_from_table(shard_SymbolTable_t table, shard_TokenType_t operatorToken, shard_StructSymbol_t returnType, shard_SymbolLinking_t linking, shard_SymbolAccesibility_t access, shard_SyntaxSymbol_t parent, shard_SymbolBuilder_OperatorSymbol_t* out_handle);
	SHARD_API void shard_SymbolBuilder_OperatorSymbol_SymbolBuilder_destroy(shard_SymbolBuilder_OperatorSymbol_t self);
	SHARD_API shard_SymbolBuilder_OperatorSymbol_t shard_SymbolBuilder_OperatorSymbol_add_parameter(shard_SymbolBuilder_OperatorSymbol_t self, const wchar_t* name, shard_StructSymbol_t type, shard_EscapeContract_t escapeContract);
	SHARD_API shard_SymbolBuilder_OperatorSymbol_t shard_SymbolBuilder_OperatorSymbol_promise_pure_function(shard_SymbolBuilder_OperatorSymbol_t self, int value_);
	SHARD_API shard_SymbolBuilder_OperatorSymbol_t shard_SymbolBuilder_OperatorSymbol_set_callback(shard_SymbolBuilder_OperatorSymbol_t self, shard_func_handler_t callback);
	SHARD_API shard_SymbolBuilder_OperatorSymbol_t shard_SymbolBuilder_OperatorSymbol_set_has_unknown_side_effects(shard_SymbolBuilder_OperatorSymbol_t self, int value_);
	SHARD_API shard_SymbolBuilder_OperatorSymbol_t shard_SymbolBuilder_OperatorSymbol_set_instance_escape(shard_SymbolBuilder_OperatorSymbol_t self, shard_EscapeContract_t escapeContract);
	SHARD_API shard_SymbolBuilder_OperatorSymbol_t shard_SymbolBuilder_OperatorSymbol_set_may_throw(shard_SymbolBuilder_OperatorSymbol_t self, int value_);
	SHARD_API shard_SymbolBuilder_OperatorSymbol_t shard_SymbolBuilder_OperatorSymbol_set_mutates_arguments(shard_SymbolBuilder_OperatorSymbol_t self, int value_);
	SHARD_API shard_SymbolBuilder_OperatorSymbol_t shard_SymbolBuilder_OperatorSymbol_set_mutates_instance(shard_SymbolBuilder_OperatorSymbol_t self, int value_);
	SHARD_API shard_SymbolBuilder_OperatorSymbol_t shard_SymbolBuilder_OperatorSymbol_set_mutates_static(shard_SymbolBuilder_OperatorSymbol_t self, int value_);
	SHARD_API shard_SymbolBuilder_OperatorSymbol_t shard_SymbolBuilder_OperatorSymbol_set_throws_type(shard_SymbolBuilder_OperatorSymbol_t self, shard_StructSymbol_t type);
	SHARD_API shard_status_t shard_SymbolBuilder_PropertySymbol_SymbolBuilder_create_from_context(shard_CompilationContext_t context, const wchar_t* name, shard_StructSymbol_t type, shard_SymbolLinking_t linking, shard_SymbolAccesibility_t access, shard_SyntaxSymbol_t parent, shard_SymbolBuilder_PropertySymbol_t* out_handle);
	SHARD_API shard_status_t shard_SymbolBuilder_PropertySymbol_SymbolBuilder_create_from_table(shard_SymbolTable_t table, const wchar_t* name, shard_StructSymbol_t type, shard_SymbolLinking_t linking, shard_SymbolAccesibility_t access, shard_SyntaxSymbol_t parent, shard_SymbolBuilder_PropertySymbol_t* out_handle);
	SHARD_API void shard_SymbolBuilder_PropertySymbol_SymbolBuilder_destroy(shard_SymbolBuilder_PropertySymbol_t self);
	SHARD_API shard_status_t shard_SymbolBuilder_PropertySymbol_add_backing_field(shard_SymbolBuilder_PropertySymbol_t self, shard_SymbolBuilder_FieldSymbol_t* out_value);
	SHARD_API shard_status_t shard_SymbolBuilder_PropertySymbol_add_getter(shard_SymbolBuilder_PropertySymbol_t self, shard_SymbolAccesibility_t access, shard_SymbolBuilder_AccessorSymbol_t* out_value);
	SHARD_API shard_status_t shard_SymbolBuilder_PropertySymbol_add_setter(shard_SymbolBuilder_PropertySymbol_t self, shard_SymbolAccesibility_t access, shard_SymbolBuilder_AccessorSymbol_t* out_value);
	SHARD_API shard_status_t shard_SymbolBuilder_StructSymbol_SymbolBuilder_create_from_context(shard_CompilationContext_t context, shard_StructSymbol_t symbol, shard_SymbolBuilder_StructSymbol_t* out_handle);
	SHARD_API shard_status_t shard_SymbolBuilder_StructSymbol_SymbolBuilder_create_from_context_with_parent(shard_CompilationContext_t context, const wchar_t* name, shard_SyntaxSymbol_t parent, shard_SymbolBuilder_StructSymbol_t* out_handle);
	SHARD_API shard_status_t shard_SymbolBuilder_StructSymbol_SymbolBuilder_create_from_table(shard_SymbolTable_t table, shard_StructSymbol_t symbol, shard_SymbolBuilder_StructSymbol_t* out_handle);
	SHARD_API shard_status_t shard_SymbolBuilder_StructSymbol_SymbolBuilder_create_from_table_with_parent(shard_SymbolTable_t table, const wchar_t* name, shard_SyntaxSymbol_t parent, shard_SymbolBuilder_StructSymbol_t* out_handle);
	SHARD_API void shard_SymbolBuilder_StructSymbol_SymbolBuilder_destroy(shard_SymbolBuilder_StructSymbol_t self);
	SHARD_API shard_status_t shard_SymbolBuilder_StructSymbol_add_cast_operator(shard_SymbolBuilder_StructSymbol_t self, shard_StructSymbol_t targetType, shard_SymbolLinking_t linking, shard_SymbolAccesibility_t access, shard_SymbolBuilder_OperatorSymbol_t* out_value);
	SHARD_API shard_status_t shard_SymbolBuilder_StructSymbol_add_constructor(shard_SymbolBuilder_StructSymbol_t self, shard_SymbolAccesibility_t access, shard_SymbolBuilder_ConstructorSymbol_t* out_value);
	SHARD_API shard_status_t shard_SymbolBuilder_StructSymbol_add_delegate(shard_SymbolBuilder_StructSymbol_t self, const wchar_t* name, shard_StructSymbol_t returnType, shard_SymbolAccesibility_t access, shard_SymbolBuilder_DelegateTypeSymbol_t* out_value);
	SHARD_API shard_status_t shard_SymbolBuilder_StructSymbol_add_field(shard_SymbolBuilder_StructSymbol_t self, const wchar_t* name, shard_StructSymbol_t type, shard_SymbolLinking_t linking, shard_SymbolAccesibility_t access, shard_SymbolBuilder_FieldSymbol_t* out_value);
	SHARD_API shard_status_t shard_SymbolBuilder_StructSymbol_add_indexator(shard_SymbolBuilder_StructSymbol_t self, shard_StructSymbol_t type, shard_SymbolLinking_t linking, shard_SymbolAccesibility_t access, shard_SymbolBuilder_IndexatorSymbol_t* out_value);
	SHARD_API shard_status_t shard_SymbolBuilder_StructSymbol_add_method(shard_SymbolBuilder_StructSymbol_t self, const wchar_t* name, shard_StructSymbol_t returnType, shard_SymbolLinking_t linking, shard_SymbolAccesibility_t access, shard_SymbolBuilder_MethodSymbol_t* out_value);
	SHARD_API shard_status_t shard_SymbolBuilder_StructSymbol_add_operator(shard_SymbolBuilder_StructSymbol_t self, shard_TokenType_t operatorToken, shard_StructSymbol_t returnType, shard_SymbolLinking_t linking, shard_SymbolAccesibility_t access, shard_SymbolBuilder_OperatorSymbol_t* out_value);
	SHARD_API shard_status_t shard_SymbolBuilder_StructSymbol_add_property(shard_SymbolBuilder_StructSymbol_t self, const wchar_t* name, shard_StructSymbol_t type, shard_SymbolLinking_t linking, shard_SymbolAccesibility_t access, shard_SymbolBuilder_PropertySymbol_t* out_value);
	SHARD_API shard_status_t shard_SymbolBuilder_StructSymbol_add_type_parameter(shard_SymbolBuilder_StructSymbol_t self, const wchar_t* name, shard_SymbolBuilder_TypeParameterSymbol_t* out_value);
	SHARD_API shard_SymbolBuilder_StructSymbol_t shard_SymbolBuilder_StructSymbol_declare_global(shard_SymbolBuilder_StructSymbol_t self);
	SHARD_API shard_SymbolBuilder_StructSymbol_t shard_SymbolBuilder_StructSymbol_implements(shard_SymbolBuilder_StructSymbol_t self, shard_StructSymbol_t interface);
	SHARD_API shard_status_t shard_SymbolBuilder_TypeParameterSymbol_SymbolBuilder_create_from_context(shard_CompilationContext_t context, const wchar_t* name, shard_SyntaxSymbol_t parent, shard_SymbolBuilder_TypeParameterSymbol_t* out_handle);
	SHARD_API shard_status_t shard_SymbolBuilder_TypeParameterSymbol_SymbolBuilder_create_from_table(shard_SymbolTable_t table, const wchar_t* name, shard_SyntaxSymbol_t parent, shard_SymbolBuilder_TypeParameterSymbol_t* out_handle);
	SHARD_API void shard_SymbolBuilder_TypeParameterSymbol_SymbolBuilder_destroy(shard_SymbolBuilder_TypeParameterSymbol_t self);
	SHARD_API shard_SymbolBuilder_TypeParameterSymbol_t shard_SymbolBuilder_TypeParameterSymbol_add_constraint(shard_SymbolBuilder_TypeParameterSymbol_t self, shard_StructSymbol_t constraint);
	SHARD_API shard_status_t shard_SymbolFactory_SymbolFactory_create(shard_SymbolTable_t table, shard_SymbolFactory_t* out_handle);
	SHARD_API void shard_SymbolFactory_SymbolFactory_destroy(shard_SymbolFactory_t self);
	SHARD_API shard_AccessorSymbol_t shard_SymbolFactory_create_accessor(shard_SymbolFactory_t self, shard_AccessorDeclarationSyntax_t node, shard_PropertySymbol_t property);
	SHARD_API shard_ArrayTypeSymbol_t shard_SymbolFactory_create_array_type(shard_SymbolFactory_t self, shard_StructSymbol_t underlayingType);
	SHARD_API shard_ArrayTypeSymbol_t shard_SymbolFactory_create_array_type_by_array_type_syntax_with_struct_symbol(shard_SymbolFactory_t self, shard_ArrayTypeSyntax_t node, shard_StructSymbol_t underlayingType);
	SHARD_API shard_ArrayTypeSymbol_t shard_SymbolFactory_create_array_type_by_struct_symbol_with_size(shard_SymbolFactory_t self, shard_StructSymbol_t underlayingType, size_t size);
	SHARD_API shard_FieldSymbol_t shard_SymbolFactory_create_backing_field(shard_SymbolFactory_t self, shard_PropertySymbol_t property, shard_SyntaxSymbol_t parent);
	SHARD_API shard_ConstructorSymbol_t shard_SymbolFactory_create_constructor_by_constructor_declaration_syntax_and_syntax_symbol(shard_SymbolFactory_t self, shard_ConstructorDeclarationSyntax_t node, shard_SyntaxSymbol_t parent);
	SHARD_API shard_ConstructorSymbol_t shard_SymbolFactory_create_constructor_by_syntax_symbol_and_symbol_accesibility(shard_SymbolFactory_t self, shard_SyntaxSymbol_t parent, shard_SymbolAccesibility_t accesibility);
	SHARD_API shard_DelegateTypeSymbol_t shard_SymbolFactory_create_delegate_by_delegate_declaration_syntax(shard_SymbolFactory_t self, shard_DelegateDeclarationSyntax_t node, shard_SyntaxSymbol_t parent);
	SHARD_API shard_DelegateTypeSymbol_t shard_SymbolFactory_create_delegate_by_method_symbol(shard_SymbolFactory_t self, shard_MethodSymbol_t method, shard_SyntaxSymbol_t parent);
	SHARD_API shard_DelegateTypeSymbol_t shard_SymbolFactory_create_delegate_by_overload_with_struct_symbol_and_vector_parameter_symbol(shard_SymbolFactory_t self, const wchar_t* name, shard_SyntaxSymbol_t parent, shard_StructSymbol_t returnType, shard_ParameterSymbol_t* parameters, size_t parameters_count);
	SHARD_API shard_EnumSymbol_t shard_SymbolFactory_create_enum(shard_SymbolFactory_t self, shard_EnumDeclarationSyntax_t node, shard_SyntaxSymbol_t parent);
	SHARD_API shard_EnumSymbol_t shard_SymbolFactory_create_enum_by_overload_with_boolean(shard_SymbolFactory_t self, const wchar_t* name, shard_SyntaxSymbol_t parent, int isFlags);
	SHARD_API shard_FieldSymbol_t shard_SymbolFactory_create_enum_field(shard_SymbolFactory_t self, const wchar_t* name, shard_SyntaxSymbol_t parent, shard_StructSymbol_t enumType, int64_t value_);
	SHARD_API shard_FieldSymbol_t shard_SymbolFactory_create_field(shard_SymbolFactory_t self, shard_FieldDeclarationSyntax_t node, shard_SyntaxSymbol_t parent);
	SHARD_API shard_FieldSymbol_t shard_SymbolFactory_create_field_by_overload_with_struct_symbol_and_symbol_linking(shard_SymbolFactory_t self, const wchar_t* name, shard_SyntaxSymbol_t parent, shard_StructSymbol_t type, shard_SymbolLinking_t linking);
	SHARD_API shard_GenericTypeSymbol_t shard_SymbolFactory_create_generic_type(shard_SymbolFactory_t self, shard_StructSymbol_t underlayingType);
	SHARD_API shard_GenericTypeSymbol_t shard_SymbolFactory_create_generic_type_by_generic_type_syntax_with_struct_symbol(shard_SymbolFactory_t self, shard_GenericTypeSyntax_t node, shard_StructSymbol_t underlayingType);
	SHARD_API shard_GenericTypeSymbol_t shard_SymbolFactory_create_generic_type_by_struct_symbol_with_span_struct_symbol_const(shard_SymbolFactory_t self, shard_StructSymbol_t underlayingType, shard_StructSymbol_t* typeArguments, size_t typeArguments_count);
	SHARD_API shard_AccessorSymbol_t shard_SymbolFactory_create_getter(shard_SymbolFactory_t self, shard_PropertySymbol_t property);
	SHARD_API shard_IndexatorSymbol_t shard_SymbolFactory_create_indexator(shard_SymbolFactory_t self, shard_IndexatorDeclarationSyntax_t node, shard_SyntaxSymbol_t parent);
	SHARD_API shard_IndexatorSymbol_t shard_SymbolFactory_create_indexator_by_overload_with_struct_symbol(shard_SymbolFactory_t self, const wchar_t* name, shard_SyntaxSymbol_t parent, shard_StructSymbol_t returnType);
	SHARD_API shard_IndexatorSymbol_t shard_SymbolFactory_create_indexator_by_overload_with_struct_symbol_and_vector_parameter_symbol(shard_SymbolFactory_t self, const wchar_t* name, shard_SyntaxSymbol_t parent, shard_StructSymbol_t returnType, shard_ParameterSymbol_t* parameters, size_t parameters_count);
	SHARD_API shard_InterfaceSymbol_t shard_SymbolFactory_create_interface(shard_SymbolFactory_t self, shard_InterfaceDeclarationSyntax_t node, shard_SyntaxSymbol_t parent);
	SHARD_API shard_InterfaceSymbol_t shard_SymbolFactory_create_interface_by_overload_with_symbol_accesibility(shard_SymbolFactory_t self, const wchar_t* name, shard_SyntaxSymbol_t parent, shard_SymbolAccesibility_t accesibility);
	SHARD_API shard_MethodSymbol_t shard_SymbolFactory_create_method(shard_SymbolFactory_t self, shard_FunctionDeclarationSyntax_t node, shard_SyntaxSymbol_t parent);
	SHARD_API shard_MethodSymbol_t shard_SymbolFactory_create_method_by_overload_with_struct_symbol_and_symbol_linking(shard_SymbolFactory_t self, const wchar_t* name, shard_SyntaxSymbol_t parent, shard_StructSymbol_t returnType, shard_SymbolLinking_t linking);
	SHARD_API shard_NamespaceSymbol_t shard_SymbolFactory_create_namespace_by_name(shard_SymbolFactory_t self, const wchar_t* qualifiedName);
	SHARD_API shard_NamespaceSymbol_t shard_SymbolFactory_create_namespace_by_namespace_directive_syntax(shard_SymbolFactory_t self, shard_NamespaceDirectiveSyntax_t node);
	SHARD_API shard_NullableTypeSymbol_t shard_SymbolFactory_create_nullable_type(shard_SymbolFactory_t self, shard_StructSymbol_t underlayingType);
	SHARD_API shard_NullableTypeSymbol_t shard_SymbolFactory_create_nullable_type_by_overload_with_struct_symbol(shard_SymbolFactory_t self, shard_NullableTypeSyntax_t node, shard_StructSymbol_t underlayingType);
	SHARD_API shard_OperatorSymbol_t shard_SymbolFactory_create_operator(shard_SymbolFactory_t self, shard_OperatorDeclarationSyntax_t node, shard_SyntaxSymbol_t parent);
	SHARD_API shard_ParameterSymbol_t shard_SymbolFactory_create_parameter_by_name(shard_SymbolFactory_t self, const wchar_t* name, shard_SyntaxSymbol_t parent);
	SHARD_API shard_ParameterSymbol_t shard_SymbolFactory_create_parameter_by_overload_with_struct_symbol(shard_SymbolFactory_t self, const wchar_t* name, shard_SyntaxSymbol_t parent, shard_StructSymbol_t type);
	SHARD_API shard_ParameterSymbol_t shard_SymbolFactory_create_parameter_by_overload_with_struct_symbol_and_escape_contract(shard_SymbolFactory_t self, const wchar_t* name, shard_SyntaxSymbol_t parent, shard_StructSymbol_t type, shard_EscapeContract_t escapeContract);
	SHARD_API shard_ParameterSymbol_t shard_SymbolFactory_create_parameter_by_parameter_syntax(shard_SymbolFactory_t self, shard_ParameterSyntax_t node, shard_SyntaxSymbol_t parent);
	SHARD_API shard_PropertySymbol_t shard_SymbolFactory_create_property(shard_SymbolFactory_t self, shard_PropertyDeclarationSyntax_t node, shard_SyntaxSymbol_t parent);
	SHARD_API shard_PropertySymbol_t shard_SymbolFactory_create_property_by_overload_with_struct_symbol_and_symbol_linking(shard_SymbolFactory_t self, const wchar_t* name, shard_SyntaxSymbol_t parent, shard_StructSymbol_t returnType, shard_SymbolLinking_t linking);
	SHARD_API shard_AccessorSymbol_t shard_SymbolFactory_create_setter(shard_SymbolFactory_t self, shard_PropertySymbol_t property);
	SHARD_API shard_StructSymbol_t shard_SymbolFactory_create_struct_by_name(shard_SymbolFactory_t self, const wchar_t* name, shard_SyntaxSymbol_t parent);
	SHARD_API shard_StructSymbol_t shard_SymbolFactory_create_struct_from_node(shard_SymbolFactory_t self, shard_StructDeclarationSyntax_t node, shard_SyntaxSymbol_t parent);
	SHARD_API shard_TypeParameterSymbol_t shard_SymbolFactory_create_type_parameter_by_method_symbol(shard_SymbolFactory_t self, const wchar_t* name, shard_MethodSymbol_t parent);
	SHARD_API shard_TypeParameterSymbol_t shard_SymbolFactory_create_type_parameter_by_struct_symbol(shard_SymbolFactory_t self, const wchar_t* name, shard_StructSymbol_t parent);
	SHARD_API shard_VariableSymbol_t shard_SymbolFactory_create_variable_by_for_in_statement_syntax(shard_SymbolFactory_t self, shard_ForInStatementSyntax_t node, shard_SyntaxSymbol_t parent);
	SHARD_API shard_VariableSymbol_t shard_SymbolFactory_create_variable_by_name(shard_SymbolFactory_t self, const wchar_t* name, shard_SyntaxSymbol_t parent);
	SHARD_API shard_VariableSymbol_t shard_SymbolFactory_create_variable_by_overload_with_struct_symbol(shard_SymbolFactory_t self, const wchar_t* name, shard_SyntaxSymbol_t parent, shard_StructSymbol_t type);
	SHARD_API shard_VariableSymbol_t shard_SymbolFactory_create_variable_by_variable_statement_syntax(shard_SymbolFactory_t self, shard_VariableStatementSyntax_t node, shard_SyntaxSymbol_t parent);
	SHARD_API shard_status_t shard_SymbolInterner_Entry_Entry_create(shard_SymbolInterner_Entry_t* out_handle);
	SHARD_API void shard_SymbolInterner_Entry_Entry_destroy(shard_SymbolInterner_Entry_t self);
	SHARD_API int shard_SymbolInterner_KeyChunk(void);
	SHARD_API shard_status_t shard_SymbolInterner_KeyChunk_KeyChunk_create(void** out_handle);
	SHARD_API void shard_SymbolInterner_KeyChunk_KeyChunk_destroy(void* self);
	SHARD_API shard_status_t shard_SymbolInterner_KeyChunk_operator_assign_by_key_chunk(void* self, void* KeyChunk);
	SHARD_API shard_status_t shard_SymbolInterner_KeyChunk_operator_assign_by_key_chunk_move(void* self, void* other);
	SHARD_API shard_status_t shard_SymbolInterner_SymbolInterner_create(shard_SymbolInterner_t* out_handle);
	SHARD_API void shard_SymbolInterner_SymbolInterner_destroy(shard_SymbolInterner_t self);
	SHARD_API shard_SyntaxSymbol_t shard_SymbolInterner_find(shard_SymbolInterner_t self, uint64_t* words, uint16_t count);
	SHARD_API shard_status_t shard_SymbolInterner_insert(shard_SymbolInterner_t self, uint64_t* words, uint16_t count, shard_SyntaxSymbol_t symbol);
	SHARD_API shard_status_t shard_SymbolInterner_operator_assign(shard_SymbolInterner_t self, shard_SymbolInterner_t SymbolInterner);
	SHARD_API int shard_SymbolLinking(int value);
	SHARD_API shard_status_t shard_SymbolTable_SymbolTable_create(shard_SymbolTable_t* out_handle);
	SHARD_API void shard_SymbolTable_SymbolTable_destroy(shard_SymbolTable_t self);
	SHARD_API shard_status_t shard_SymbolTable_bind_type_arguments(shard_SymbolTable_t self, shard_SyntaxNode_t node, shard_StructSymbol_t* typeArguments, size_t typeArguments_count);
	SHARD_API shard_ArrayTypeSymbol_t shard_SymbolTable_find_array_type(shard_SymbolTable_t self, shard_StructSymbol_t underlaying);
	SHARD_API shard_ArrayTypeSymbol_t shard_SymbolTable_find_array_type_by_overload_with_size(shard_SymbolTable_t self, shard_StructSymbol_t underlaying, size_t size);
	SHARD_API shard_GenericMethodSymbol_t shard_SymbolTable_find_generic_method(shard_SymbolTable_t self, shard_MethodSymbol_t underlaying, shard_StructSymbol_t* typeArguments, size_t typeArguments_count);
	SHARD_API shard_GenericTypeSymbol_t shard_SymbolTable_find_generic_type(shard_SymbolTable_t self, shard_StructSymbol_t underlaying, shard_StructSymbol_t* typeArguments, size_t typeArguments_count);
	SHARD_API shard_NullableTypeSymbol_t shard_SymbolTable_find_nullable_type(shard_SymbolTable_t self, shard_StructSymbol_t underlaying);
	SHARD_API shard_ArrayTypeSymbol_t shard_SymbolTable_find_or_create_array_type(shard_SymbolTable_t self, shard_StructSymbol_t underlaying);
	SHARD_API shard_ArrayTypeSymbol_t shard_SymbolTable_find_or_create_array_type_by_overload_with_size(shard_SymbolTable_t self, shard_StructSymbol_t underlaying, size_t size);
	SHARD_API shard_GenericMethodSymbol_t shard_SymbolTable_find_or_create_generic_method(shard_SymbolTable_t self, shard_MethodSymbol_t underlaying, shard_StructSymbol_t* typeArguments, size_t typeArguments_count, shard_StructSymbol_t returnType);
	SHARD_API shard_GenericTypeSymbol_t shard_SymbolTable_find_or_create_generic_type(shard_SymbolTable_t self, shard_StructSymbol_t underlaying, shard_StructSymbol_t* typeArguments, size_t typeArguments_count);
	SHARD_API shard_NullableTypeSymbol_t shard_SymbolTable_find_or_create_nullable_type(shard_SymbolTable_t self, shard_StructSymbol_t underlaying);
	SHARD_API shard_status_t shard_SymbolTable_find_root_functions(shard_SymbolTable_t self, const wchar_t* name, shard_MethodSymbol_t* buffer, size_t buffer_len, size_t* out_len);
	SHARD_API gmt_Arena_t shard_SymbolTable_get_arena(shard_SymbolTable_t self);
	SHARD_API shard_StructSymbol_t shard_SymbolTable_get_array_primitive(shard_SymbolTable_t self);
	SHARD_API shard_StructSymbol_t shard_SymbolTable_get_boolean_primitive(shard_SymbolTable_t self);
	SHARD_API shard_StructSymbol_t shard_SymbolTable_get_byte_primitive(shard_SymbolTable_t self);
	SHARD_API shard_StructSymbol_t shard_SymbolTable_get_char_primitive(shard_SymbolTable_t self);
	SHARD_API shard_StructSymbol_t shard_SymbolTable_get_float_primitive(shard_SymbolTable_t self);
	SHARD_API shard_StructSymbol_t shard_SymbolTable_get_integer_primitive(shard_SymbolTable_t self);
	SHARD_API shard_StructSymbol_t shard_SymbolTable_get_nint_primitive(shard_SymbolTable_t self);
	SHARD_API shard_StructSymbol_t shard_SymbolTable_get_null_primitive(shard_SymbolTable_t self);
	SHARD_API shard_NamespaceSymbol_t shard_SymbolTable_get_root_namespace(shard_SymbolTable_t self);
	SHARD_API shard_SyntaxSymbol_t shard_SymbolTable_get_standard_type(shard_SymbolTable_t self, shard_StandardTypes_t type);
	SHARD_API shard_StructSymbol_t shard_SymbolTable_get_string_primitive(shard_SymbolTable_t self);
	SHARD_API shard_StructSymbol_t shard_SymbolTable_get_void_primitive(shard_SymbolTable_t self);
	SHARD_API shard_SyntaxNode_t shard_SymbolTable_lookup_node(shard_SymbolTable_t self, shard_SyntaxSymbol_t symbol);
	SHARD_API shard_SyntaxSymbol_t shard_SymbolTable_lookup_symbol(shard_SymbolTable_t self, shard_SyntaxNode_t node);
	SHARD_API shard_status_t shard_SymbolTable_lookup_type_arguments(shard_SymbolTable_t self, shard_SyntaxNode_t node, shard_StructSymbol_t* buffer, size_t buffer_len, size_t* out_len);
	SHARD_API shard_status_t shard_SymbolTable_operator_assign(shard_SymbolTable_t self, shard_SymbolTable_t SymbolTable);
	SHARD_API shard_status_t shard_SymbolTable_set_standard_type(shard_SymbolTable_t self, shard_StandardTypes_t type, shard_SyntaxSymbol_t symbol);
	SHARD_API shard_status_t shard_SyntaxSymbol_SyntaxSymbol_create_by_name(const wchar_t* name, shard_SyntaxKind_t kind, shard_SyntaxSymbol_t parent, shard_SyntaxSymbol_t* out_handle);
	SHARD_API shard_status_t shard_SyntaxSymbol_SyntaxSymbol_create_by_reference(const void* name, shard_SyntaxKind_t kind, shard_SyntaxSymbol_t parent, shard_SyntaxSymbol_t* out_handle);
	SHARD_API void shard_SyntaxSymbol_SyntaxSymbol_destroy(shard_SyntaxSymbol_t self);
	SHARD_API shard_status_t shard_SyntaxSymbol_get_full_name(shard_SyntaxSymbol_t self, wchar_t* buffer, size_t buffer_len, size_t* out_len);
	SHARD_API shard_SyntaxKind_t shard_SyntaxSymbol_get_kind(shard_SyntaxSymbol_t self);
	SHARD_API shard_status_t shard_SyntaxSymbol_get_name(shard_SyntaxSymbol_t self, wchar_t* buffer, size_t buffer_len, size_t* out_len);
	SHARD_API shard_status_t shard_SyntaxSymbol_get_name_reference(shard_SyntaxSymbol_t self, void** out_value);
	SHARD_API shard_SyntaxSymbol_t shard_SyntaxSymbol_get_parent(shard_SyntaxSymbol_t self);
	SHARD_API int shard_SyntaxSymbol_is_member(shard_SyntaxSymbol_t self);
	SHARD_API int shard_SyntaxSymbol_is_method(shard_SyntaxSymbol_t self);
	SHARD_API int shard_SyntaxSymbol_is_type(shard_SyntaxSymbol_t self);
	SHARD_API shard_status_t shard_SyntaxSymbol_on_symbol_declared(shard_SyntaxSymbol_t self, shard_SyntaxSymbol_t symbol);
	SHARD_API shard_status_t shard_SyntaxSymbol_operator_assign_by_syntax_symbol(shard_SyntaxSymbol_t self, shard_SyntaxSymbol_t other);
	SHARD_API shard_status_t shard_SyntaxSymbol_operator_assign_by_syntax_symbol_move(shard_SyntaxSymbol_t self, shard_SyntaxSymbol_t other);
	SHARD_API shard_status_t shard_SyntaxSymbol_set_name(shard_SyntaxSymbol_t self, const wchar_t* name);
	SHARD_API shard_status_t shard_TypeBinder_TypeBinder_create(shard_SemanticModel_t model, shard_DiagnosticsContext_t diagnostics, shard_TypeBinder_t* out_handle);
	SHARD_API void shard_TypeBinder_TypeBinder_destroy(shard_TypeBinder_t self);
	SHARD_API shard_status_t shard_TypeBinder_visit_accessor_declaration(shard_TypeBinder_t self, shard_AccessorDeclarationSyntax_t node);
	SHARD_API shard_status_t shard_TypeBinder_visit_array_type(shard_TypeBinder_t self, shard_ArrayTypeSyntax_t node);
	SHARD_API shard_status_t shard_TypeBinder_visit_arrow_clause(shard_TypeBinder_t self, shard_ArrowClauseSyntax_t node);
	SHARD_API shard_status_t shard_TypeBinder_visit_constructor_declaration(shard_TypeBinder_t self, shard_ConstructorDeclarationSyntax_t node);
	SHARD_API shard_status_t shard_TypeBinder_visit_default_expression(shard_TypeBinder_t self, shard_DefaultExpressionSyntax_t node);
	SHARD_API shard_status_t shard_TypeBinder_visit_defer_statement(shard_TypeBinder_t self, shard_DeferStatementSyntax_t node);
	SHARD_API shard_status_t shard_TypeBinder_visit_delegate_declaration(shard_TypeBinder_t self, shard_DelegateDeclarationSyntax_t node);
	SHARD_API shard_status_t shard_TypeBinder_visit_else_statement(shard_TypeBinder_t self, shard_ElseStatementSyntax_t node);
	SHARD_API shard_status_t shard_TypeBinder_visit_enum_declaration(shard_TypeBinder_t self, shard_EnumDeclarationSyntax_t node);
	SHARD_API shard_status_t shard_TypeBinder_visit_expression_statement(shard_TypeBinder_t self, shard_ExpressionStatementSyntax_t node);
	SHARD_API shard_status_t shard_TypeBinder_visit_field_declaration(shard_TypeBinder_t self, shard_FieldDeclarationSyntax_t node);
	SHARD_API shard_status_t shard_TypeBinder_visit_for_in_statement(shard_TypeBinder_t self, shard_ForInStatementSyntax_t node);
	SHARD_API shard_status_t shard_TypeBinder_visit_function_declaration(shard_TypeBinder_t self, shard_FunctionDeclarationSyntax_t node);
	SHARD_API shard_status_t shard_TypeBinder_visit_generic_type(shard_TypeBinder_t self, shard_GenericTypeSyntax_t node);
	SHARD_API shard_status_t shard_TypeBinder_visit_identifier_name_type(shard_TypeBinder_t self, shard_IdentifierNameTypeSyntax_t node);
	SHARD_API shard_status_t shard_TypeBinder_visit_if_statement(shard_TypeBinder_t self, shard_IfStatementSyntax_t node);
	SHARD_API shard_status_t shard_TypeBinder_visit_indexator_declaration(shard_TypeBinder_t self, shard_IndexatorDeclarationSyntax_t node);
	SHARD_API shard_status_t shard_TypeBinder_visit_interface_declaration(shard_TypeBinder_t self, shard_InterfaceDeclarationSyntax_t node);
	SHARD_API shard_status_t shard_TypeBinder_visit_lambda_expression(shard_TypeBinder_t self, shard_LambdaExpressionSyntax_t node);
	SHARD_API shard_status_t shard_TypeBinder_visit_nullable_type(shard_TypeBinder_t self, shard_NullableTypeSyntax_t node);
	SHARD_API shard_status_t shard_TypeBinder_visit_object_creation_expression(shard_TypeBinder_t self, shard_ObjectExpressionSyntax_t node);
	SHARD_API shard_status_t shard_TypeBinder_visit_operator_declaration(shard_TypeBinder_t self, shard_OperatorDeclarationSyntax_t node);
	SHARD_API shard_status_t shard_TypeBinder_visit_parameter(shard_TypeBinder_t self, shard_ParameterSyntax_t node);
	SHARD_API shard_status_t shard_TypeBinder_visit_predefined_type(shard_TypeBinder_t self, shard_PredefinedTypeSyntax_t node);
	SHARD_API shard_status_t shard_TypeBinder_visit_property_declaration(shard_TypeBinder_t self, shard_PropertyDeclarationSyntax_t node);
	SHARD_API shard_status_t shard_TypeBinder_visit_qualified_name_type(shard_TypeBinder_t self, shard_QualifiedNameTypeSyntax_t node);
	SHARD_API shard_status_t shard_TypeBinder_visit_return_statement(shard_TypeBinder_t self, shard_ReturnStatementSyntax_t node);
	SHARD_API shard_status_t shard_TypeBinder_visit_statements_block(shard_TypeBinder_t self, shard_StatementsBlockSyntax_t node);
	SHARD_API shard_status_t shard_TypeBinder_visit_struct_declaration(shard_TypeBinder_t self, shard_StructDeclarationSyntax_t node);
	SHARD_API shard_status_t shard_TypeBinder_visit_throw_statement(shard_TypeBinder_t self, shard_ThrowStatementSyntax_t node);
	SHARD_API shard_status_t shard_TypeBinder_visit_translation_unit(shard_TypeBinder_t self, shard_TranslationUnitSyntax_t node);
	SHARD_API shard_status_t shard_TypeBinder_visit_try_statement(shard_TypeBinder_t self, shard_TryStatementSyntax_t node);
	SHARD_API shard_status_t shard_TypeBinder_visit_unless_statement(shard_TypeBinder_t self, shard_UnlessStatementSyntax_t node);
	SHARD_API shard_status_t shard_TypeBinder_visit_until_statement(shard_TypeBinder_t self, shard_UntilStatementSyntax_t node);
	SHARD_API shard_status_t shard_TypeBinder_visit_using_directive(shard_TypeBinder_t self, shard_UsingDirectiveSyntax_t node);
	SHARD_API shard_status_t shard_TypeBinder_visit_variable_statement(shard_TypeBinder_t self, shard_VariableStatementSyntax_t node);
	SHARD_API shard_status_t shard_TypeBinder_visit_while_statement(shard_TypeBinder_t self, shard_WhileStatementSyntax_t node);
	SHARD_API shard_status_t shard_TypeParameterSymbol_TypeParameterSymbol_create_by_name(const wchar_t* name, shard_SyntaxSymbol_t parent, shard_TypeParameterSymbol_t* out_handle);
	SHARD_API shard_status_t shard_TypeParameterSymbol_TypeParameterSymbol_create_by_reference(const void* name, shard_SyntaxSymbol_t parent, shard_TypeParameterSymbol_t* out_handle);
	SHARD_API void shard_TypeParameterSymbol_TypeParameterSymbol_destroy(shard_TypeParameterSymbol_t self);
	SHARD_API shard_status_t shard_TypeParameterSymbol_add_constraint(shard_TypeParameterSymbol_t self, shard_StructSymbol_t constraint);
	SHARD_API shard_status_t shard_TypeParameterSymbol_get_constraints(shard_TypeParameterSymbol_t self, shard_StructSymbol_t* buffer, size_t buffer_len, size_t* out_len);
	SHARD_API uint16_t shard_TypeParameterSymbol_get_type_argument_index(shard_TypeParameterSymbol_t self);
	SHARD_API shard_status_t shard_TypeParameterSymbol_operator_assign_by_type_parameter_symbol(shard_TypeParameterSymbol_t self, shard_TypeParameterSymbol_t other);
	SHARD_API shard_status_t shard_TypeParameterSymbol_operator_assign_by_type_parameter_symbol_move(shard_TypeParameterSymbol_t self, shard_TypeParameterSymbol_t other);
	SHARD_API shard_status_t shard_TypeParameterSymbol_set_type_argument_index(shard_TypeParameterSymbol_t self, uint16_t index);
	SHARD_API shard_status_t shard_VariableSymbol_VariableSymbol_create_by_name(const wchar_t* name, shard_SyntaxSymbol_t parent, shard_VariableSymbol_t* out_handle);
	SHARD_API shard_status_t shard_VariableSymbol_VariableSymbol_create_by_reference(const void* name, shard_SyntaxSymbol_t parent, shard_VariableSymbol_t* out_handle);
	SHARD_API void shard_VariableSymbol_VariableSymbol_destroy(shard_VariableSymbol_t self);
	SHARD_API shard_StructSymbol_t shard_VariableSymbol_get_type(shard_VariableSymbol_t self);
	SHARD_API shard_status_t shard_VariableSymbol_operator_assign_by_variable_symbol(shard_VariableSymbol_t self, shard_VariableSymbol_t other);
	SHARD_API shard_status_t shard_VariableSymbol_operator_assign_by_variable_symbol_move(shard_VariableSymbol_t self, shard_VariableSymbol_t other);
	SHARD_API shard_status_t shard_VariableSymbol_set_type(shard_VariableSymbol_t self, shard_StructSymbol_t type);
	SHARD_API int shard_operator_bit_and(void* a, void* b);
	SHARD_API int shard_operator_bit_not(void* a);

	// ========================================================================
	// pragmatic
	// ========================================================================
	SHARD_API shard_status_t shard_FrameLayout_FrameLayout_create(shard_FrameLayout_t* out_handle);
	SHARD_API void shard_FrameLayout_FrameLayout_destroy(shard_FrameLayout_t self);
	SHARD_API shard_status_t shard_FrameLayout_add_argument(shard_FrameLayout_t self, shard_StructSymbol_t type);
	SHARD_API uint16_t shard_FrameLayout_add_temporary(shard_FrameLayout_t self, shard_StructSymbol_t type, shard_TypeShape_t shape, shard_PlacementVerdict_t verdict);
	SHARD_API uint16_t shard_FrameLayout_add_variable(shard_FrameLayout_t self, shard_StructSymbol_t type, shard_PlacementVerdict_t verdict);
	SHARD_API size_t shard_FrameLayout_compute_locals_bytes(shard_FrameLayout_t self, const shard_TypeShape_t* argumentShapes, size_t argumentShapes_count, const shard_TypeShape_t* variableShapes, size_t variableShapes_count);
	SHARD_API size_t shard_FrameLayout_entry_bytes(size_t payload);
	SHARD_API uint16_t shard_FrameLayout_get_argument_count(shard_FrameLayout_t self);
	SHARD_API shard_TypeShape_t shard_FrameLayout_get_argument_shape(shard_FrameLayout_t self, size_t index);
	SHARD_API size_t shard_FrameLayout_get_argument_shape_count(shard_FrameLayout_t self);
	SHARD_API shard_status_t shard_FrameLayout_get_argument_types(shard_FrameLayout_t self, shard_StructSymbol_t* buffer, size_t buffer_len, size_t* out_len);
	SHARD_API size_t shard_FrameLayout_get_eval_slot_payload(shard_FrameLayout_t self);
	SHARD_API uint16_t shard_FrameLayout_get_local_count(shard_FrameLayout_t self);
	SHARD_API size_t shard_FrameLayout_get_locals_bytes(shard_FrameLayout_t self);
	SHARD_API uint32_t shard_FrameLayout_get_max_eval_depth(shard_FrameLayout_t self);
	SHARD_API shard_TypeShape_t shard_FrameLayout_get_return_shape(shard_FrameLayout_t self);
	SHARD_API uint16_t shard_FrameLayout_get_variable_count(shard_FrameLayout_t self);
	SHARD_API shard_TypeShape_t shard_FrameLayout_get_variable_shape(shard_FrameLayout_t self, size_t index);
	SHARD_API size_t shard_FrameLayout_get_variable_shape_count(shard_FrameLayout_t self);
	SHARD_API shard_status_t shard_FrameLayout_get_variable_slots(shard_FrameLayout_t self, shard_FrameSlotRecipe_t* buffer, size_t buffer_len, size_t* out_len);
	SHARD_API int shard_FrameLayout_has_return_shape(shard_FrameLayout_t self);
	SHARD_API int shard_FrameLayout_is_complete(shard_FrameLayout_t self);
	SHARD_API shard_status_t shard_FrameLayout_operator_assign(shard_FrameLayout_t self, shard_FrameLayout_t FrameLayout);
	SHARD_API shard_status_t shard_FrameLayout_publish_eval_layout(shard_FrameLayout_t self, uint32_t maxDepth, size_t maxPayload, int poisoned);
	SHARD_API size_t shard_FrameLayout_resolve_payload(shard_TypeShape_t shape, shard_PlacementVerdict_t verdict);
	SHARD_API int shard_FrameLayout_seal_variable(shard_FrameLayout_t self, uint16_t variableIndex, shard_StructSymbol_t type, shard_PlacementVerdict_t verdict);
	SHARD_API shard_status_t shard_FrameLayout_set_argument_count(shard_FrameLayout_t self, uint16_t count);
	SHARD_API shard_status_t shard_FrameLayout_set_argument_shapes(shard_FrameLayout_t self, shard_TypeShape_t* shapes, size_t shapes_count);
	SHARD_API shard_status_t shard_FrameLayout_set_locals_bytes(shard_FrameLayout_t self, size_t bytes);
	SHARD_API shard_status_t shard_FrameLayout_set_return_shape(shard_FrameLayout_t self, shard_TypeShape_t shape);
	SHARD_API shard_status_t shard_FrameLayout_set_variable_shapes(shard_FrameLayout_t self, shard_TypeShape_t* shapes, size_t shapes_count);
	SHARD_API int shard_FrameLayout_set_variable_verdict(shard_FrameLayout_t self, uint16_t variableIndex, shard_PlacementVerdict_t verdict);
	SHARD_API int shard_FrameSlotFlag(int value);
	SHARD_API shard_status_t shard_FrameSlotPlan_FrameSlotPlan_create(shard_FrameSlotPlan_t* out_handle);
	SHARD_API void shard_FrameSlotPlan_FrameSlotPlan_destroy(shard_FrameSlotPlan_t self);
	SHARD_API shard_status_t shard_FrameSlotRecipe_FrameSlotRecipe_create(shard_FrameSlotRecipe_t* out_handle);
	SHARD_API void shard_FrameSlotRecipe_FrameSlotRecipe_destroy(shard_FrameSlotRecipe_t self);
	SHARD_API shard_status_t shard_LayoutGenerator_LayoutGenerator_create(shard_SemanticModel_t model, shard_PragmaticModel_t pragmatic, shard_DiagnosticsContext_t diagnostics, shard_LayoutGenerator_t* out_handle);
	SHARD_API void shard_LayoutGenerator_LayoutGenerator_destroy(shard_LayoutGenerator_t self);
	SHARD_API shard_status_t shard_LayoutGenerator_analyze(shard_LayoutGenerator_t self, shard_SyntaxTree_t tree);
	SHARD_API shard_status_t shard_LayoutGenerator_operator_assign(shard_LayoutGenerator_t self, shard_LayoutGenerator_t other);
	SHARD_API int shard_PlacementAnalyzer_CallSite(void);
	SHARD_API shard_status_t shard_PlacementAnalyzer_CallSite_CallSite_create(void** out_handle);
	SHARD_API void shard_PlacementAnalyzer_CallSite_CallSite_destroy(void* self);
	SHARD_API int shard_PlacementAnalyzer_CaptureEdge(void);
	SHARD_API shard_status_t shard_PlacementAnalyzer_CaptureEdge_CaptureEdge_create(void** out_handle);
	SHARD_API void shard_PlacementAnalyzer_CaptureEdge_CaptureEdge_destroy(void* self);
	SHARD_API int shard_PlacementAnalyzer_Frame(void);
	SHARD_API shard_status_t shard_PlacementAnalyzer_Frame_Frame_create(void** out_handle);
	SHARD_API void shard_PlacementAnalyzer_Frame_Frame_destroy(void* self);
	SHARD_API int shard_PlacementAnalyzer_Node(void);
	SHARD_API shard_status_t shard_PlacementAnalyzer_Node_Node_create(void** out_handle);
	SHARD_API void shard_PlacementAnalyzer_Node_Node_destroy(void* self);
	SHARD_API shard_status_t shard_PlacementAnalyzer_PlacementAnalyzer_create(shard_SemanticModel_t model, shard_PragmaticModel_t pragmatic, shard_DiagnosticsContext_t diagnostics, shard_PlacementAnalyzer_t* out_handle);
	SHARD_API void shard_PlacementAnalyzer_PlacementAnalyzer_destroy(shard_PlacementAnalyzer_t self);
	SHARD_API int shard_PlacementAnalyzer_State(int value);
	SHARD_API shard_status_t shard_PlacementAnalyzer_analyze(shard_PlacementAnalyzer_t self, shard_SyntaxTree_t tree);
	SHARD_API int shard_PlacementVerdict(int value);
	SHARD_API shard_status_t shard_PragmaticAnalyzer_PragmaticAnalyzer_create(shard_DiagnosticsContext_t diagnostics, shard_PragmaticAnalyzer_t* out_handle);
	SHARD_API void shard_PragmaticAnalyzer_PragmaticAnalyzer_destroy(shard_PragmaticAnalyzer_t self);
	SHARD_API shard_status_t shard_PragmaticAnalyzer_analyze(shard_PragmaticAnalyzer_t self, shard_SyntaxTree_t tree, shard_SemanticModel_t model, shard_PragmaticModel_t pragmatic);
	SHARD_API shard_status_t shard_PragmaticModel_PragmaticModel_create(shard_PragmaticModel_t* out_handle);
	SHARD_API void shard_PragmaticModel_PragmaticModel_destroy(shard_PragmaticModel_t self);
	SHARD_API shard_status_t shard_PragmaticModel_declare_native_layout(shard_PragmaticModel_t self, shard_StructSymbol_t type, uint32_t declaredBytes);
	SHARD_API shard_FrameLayout_t shard_PragmaticModel_find_frame_layout(shard_PragmaticModel_t self, shard_MethodSymbol_t method);
	SHARD_API shard_TypeShape_t shard_PragmaticModel_find_or_create_type_shape(shard_PragmaticModel_t self, shard_SemanticModel_t model, shard_StructSymbol_t baseType, shard_StructSymbol_t* genericArgs, size_t genericArgs_count);
	SHARD_API shard_TypeShape_t shard_PragmaticModel_find_type_shape(shard_PragmaticModel_t self, shard_SemanticModel_t model, shard_StructSymbol_t baseType, shard_StructSymbol_t* genericArgs, size_t genericArgs_count);
	SHARD_API shard_status_t shard_PragmaticModel_get_allocation_site_verdict(shard_PragmaticModel_t self, shard_ExpressionSyntax_t site, void** out_value);
	SHARD_API shard_status_t shard_PragmaticModel_get_interface_slot(shard_PragmaticModel_t self, shard_MethodSymbol_t member, void** out_value);
	SHARD_API uint32_t shard_PragmaticModel_get_interface_slot_count(shard_PragmaticModel_t self);
	SHARD_API shard_status_t shard_PragmaticModel_get_lambda_captures(shard_PragmaticModel_t self, shard_MethodSymbol_t method, shard_SyntaxSymbol_t* buffer, size_t buffer_len, size_t* out_len);
	SHARD_API shard_status_t shard_PragmaticModel_get_local_order(shard_PragmaticModel_t self, shard_MethodSymbol_t method, shard_SyntaxSymbol_t* buffer, size_t buffer_len, size_t* out_len);
	SHARD_API shard_status_t shard_PragmaticModel_get_local_slot(shard_PragmaticModel_t self, shard_MethodSymbol_t method, shard_SyntaxSymbol_t local, void** out_value);
	SHARD_API shard_PlacementVerdict_t shard_PragmaticModel_get_local_verdict(shard_PragmaticModel_t self, shard_MethodSymbol_t method, shard_SyntaxSymbol_t local);
	SHARD_API shard_FrameLayout_t shard_PragmaticModel_get_or_create_dispatch_layout(shard_PragmaticModel_t self, size_t argumentCount);
	SHARD_API shard_FrameLayout_t shard_PragmaticModel_get_or_create_frame_layout(shard_PragmaticModel_t self, shard_MethodSymbol_t method);
	SHARD_API shard_FrameLayout_t shard_PragmaticModel_get_or_create_frame_layout_by_overload_with_method_symbol(shard_PragmaticModel_t self, shard_SemanticModel_t model, shard_MethodSymbol_t method);
	SHARD_API shard_FrameLayout_t shard_PragmaticModel_get_or_create_native_layout(shard_PragmaticModel_t self, shard_SemanticModel_t model, shard_MethodSymbol_t method);
	SHARD_API shard_status_t shard_PragmaticModel_get_sink_summary(shard_PragmaticModel_t self, shard_MethodSymbol_t method, shard_SinkSummary_t* out_value);
	SHARD_API shard_TypeShapeCache_t shard_PragmaticModel_get_type_shape_cache(shard_PragmaticModel_t self);
	SHARD_API int shard_PragmaticModel_is_native_layout(shard_PragmaticModel_t self, shard_StructSymbol_t type);
	SHARD_API shard_status_t shard_PragmaticModel_lambda_captures_for(shard_PragmaticModel_t self, shard_MethodSymbol_t method, shard_SyntaxSymbol_t* buffer, size_t buffer_len, size_t* out_len);
	SHARD_API shard_status_t shard_PragmaticModel_operator_assign(shard_PragmaticModel_t self, shard_PragmaticModel_t PragmaticModel);
	SHARD_API shard_status_t shard_PragmaticModel_reserve_interface_slot(shard_PragmaticModel_t self, shard_MethodSymbol_t member);
	SHARD_API shard_status_t shard_PragmaticModel_set_allocation_site_verdict(shard_PragmaticModel_t self, shard_ExpressionSyntax_t site, shard_PlacementVerdict_t verdict);
	SHARD_API shard_status_t shard_PragmaticModel_set_local_order(shard_PragmaticModel_t self, shard_MethodSymbol_t method, shard_SyntaxSymbol_t* locals, size_t locals_count);
	SHARD_API shard_status_t shard_PragmaticModel_set_local_slot(shard_PragmaticModel_t self, shard_MethodSymbol_t method, shard_SyntaxSymbol_t local, uint16_t slot);
	SHARD_API shard_status_t shard_PragmaticModel_set_local_verdict(shard_PragmaticModel_t self, shard_MethodSymbol_t method, shard_SyntaxSymbol_t local, shard_PlacementVerdict_t verdict);
	SHARD_API shard_status_t shard_PragmaticModel_set_sink_summary(shard_PragmaticModel_t self, shard_MethodSymbol_t method, shard_SinkSummary_t summary);
	SHARD_API int shard_SinkAnalyzer_CallSite(void);
	SHARD_API shard_status_t shard_SinkAnalyzer_CallSite_CallSite_create(void** out_handle);
	SHARD_API void shard_SinkAnalyzer_CallSite_CallSite_destroy(void* self);
	SHARD_API int shard_SinkAnalyzer_Graph(void);
	SHARD_API shard_status_t shard_SinkAnalyzer_Graph_Graph_create(void** out_handle);
	SHARD_API void shard_SinkAnalyzer_Graph_Graph_destroy(void* self);
	SHARD_API shard_status_t shard_SinkAnalyzer_SinkAnalyzer_create(shard_SemanticModel_t model, shard_PragmaticModel_t pragmatic, shard_DiagnosticsContext_t diagnostics, shard_SinkAnalyzer_t* out_handle);
	SHARD_API void shard_SinkAnalyzer_SinkAnalyzer_destroy(shard_SinkAnalyzer_t self);
	SHARD_API int shard_SinkAnalyzer_ValueNode(void);
	SHARD_API shard_status_t shard_SinkAnalyzer_ValueNode_ValueNode_create(void** out_handle);
	SHARD_API void shard_SinkAnalyzer_ValueNode_ValueNode_destroy(void* self);
	SHARD_API shard_status_t shard_SinkAnalyzer_analyze(shard_SinkAnalyzer_t self, shard_SyntaxTree_t tree);
	SHARD_API shard_status_t shard_SinkSet_SinkSet_create(shard_SinkSet_t* out_handle);
	SHARD_API void shard_SinkSet_SinkSet_destroy(shard_SinkSet_t self);
	SHARD_API int shard_SinkSet_empty(shard_SinkSet_t self);
	SHARD_API int shard_SinkSet_has_parameter(shard_SinkSet_t self, uint32_t index);
	SHARD_API int shard_SinkSet_has_receiver(shard_SinkSet_t self);
	SHARD_API int shard_SinkSet_has_top(shard_SinkSet_t self);
	SHARD_API shard_status_t shard_SinkSet_none(shard_SinkSet_t* out_value);
	SHARD_API shard_status_t shard_SinkSet_operator_bit_or(shard_SinkSet_t self, shard_SinkSet_t other, shard_SinkSet_t* out_value);
	SHARD_API shard_SinkSet_t shard_SinkSet_operator_bit_or_assign(shard_SinkSet_t self, shard_SinkSet_t other);
	SHARD_API int shard_SinkSet_operator_equal(shard_SinkSet_t self, shard_SinkSet_t other);
	SHARD_API int shard_SinkSet_operator_not_equal(shard_SinkSet_t self, shard_SinkSet_t other);
	SHARD_API shard_status_t shard_SinkSet_parameter(uint32_t index, shard_SinkSet_t* out_value);
	SHARD_API shard_status_t shard_SinkSet_receiver(shard_SinkSet_t* out_value);
	SHARD_API shard_status_t shard_SinkSet_top(shard_SinkSet_t* out_value);
	SHARD_API shard_status_t shard_SinkSummary_SinkSummary_create(shard_SinkSummary_t* out_handle);
	SHARD_API void shard_SinkSummary_SinkSummary_destroy(shard_SinkSummary_t self);
	SHARD_API shard_status_t shard_TypeShapeCache_TypeShapeCache_create(shard_TypeShapeCache_t* out_handle);
	SHARD_API void shard_TypeShapeCache_TypeShapeCache_destroy(shard_TypeShapeCache_t self);
	SHARD_API shard_status_t shard_TypeShapeCache_declare_native_layout(shard_TypeShapeCache_t self, shard_StructSymbol_t type, uint32_t declaredBytes);
	SHARD_API shard_TypeShape_t shard_TypeShapeCache_find_or_create_type_shape(shard_TypeShapeCache_t self, shard_SemanticModel_t model, shard_StructSymbol_t baseType, shard_StructSymbol_t* genericArgs, size_t genericArgs_count);
	SHARD_API shard_TypeShape_t shard_TypeShapeCache_find_type_shape(shard_TypeShapeCache_t self, shard_SemanticModel_t model, shard_StructSymbol_t baseType, shard_StructSymbol_t* genericArgs, size_t genericArgs_count);
	SHARD_API uint32_t shard_TypeShapeCache_get_declared_native_bytes(shard_TypeShapeCache_t self, shard_StructSymbol_t type);
	SHARD_API int shard_TypeShapeCache_is_native_layout(shard_TypeShapeCache_t self, shard_StructSymbol_t type);
	SHARD_API shard_status_t shard_TypeShapeCache_operator_assign(shard_TypeShapeCache_t self, shard_TypeShapeCache_t TypeShapeCache);
	SHARD_API int shard_TypeShape_ShapeFlag(int value);
	SHARD_API shard_status_t shard_TypeShape_SlotInfo_SlotInfo_create(shard_TypeShape_SlotInfo_t* out_handle);
	SHARD_API void shard_TypeShape_SlotInfo_SlotInfo_destroy(shard_TypeShape_SlotInfo_t self);
	SHARD_API shard_status_t shard_TypeShape_TypeShape_create(shard_StructSymbol_t baseType, const shard_StructSymbol_t* genericArguments, size_t genericArguments_count, shard_TypeShape_t* out_handle);
	SHARD_API void shard_TypeShape_TypeShape_destroy(shard_TypeShape_t self);
	SHARD_API int shard_TypeShape_ValueKind(int value);
	SHARD_API shard_StructSymbol_t shard_TypeShape_get_base_type(shard_TypeShape_t self);
	SHARD_API shard_MethodSymbol_t shard_TypeShape_get_drop_method(shard_TypeShape_t self);
	SHARD_API shard_TypeShape_t shard_TypeShape_get_element_shape(shard_TypeShape_t self);
	SHARD_API shard_status_t shard_TypeShape_get_generic_arguments(shard_TypeShape_t self, shard_StructSymbol_t* buffer, size_t buffer_len, size_t* out_len);
	SHARD_API size_t shard_TypeShape_get_object_bytes(shard_TypeShape_t self);
	SHARD_API size_t shard_TypeShape_get_size(shard_TypeShape_t self);
	SHARD_API shard_TypeShape_SlotInfo_t shard_TypeShape_get_slot(shard_TypeShape_t self, uint32_t slotIndex);
	SHARD_API size_t shard_TypeShape_get_slot_count(shard_TypeShape_t self);
	SHARD_API shard_TypeShape_ValueKind_t shard_TypeShape_get_value_kind(shard_TypeShape_t self);
	SHARD_API shard_MethodSymbol_t shard_TypeShape_get_vtable_entry(shard_TypeShape_t self, uint32_t slot);
	SHARD_API size_t shard_TypeShape_get_vtable_size(shard_TypeShape_t self);
	SHARD_API int shard_TypeShape_has_drop(shard_TypeShape_t self);
	SHARD_API int shard_TypeShape_has_nullable_elements(shard_TypeShape_t self);
	SHARD_API int shard_TypeShape_has_vtable(shard_TypeShape_t self);
	SHARD_API int shard_TypeShape_is_array(shard_TypeShape_t self);
	SHARD_API int shard_TypeShape_is_enum(shard_TypeShape_t self);
	SHARD_API int shard_TypeShape_is_native_layout(shard_TypeShape_t self);
	SHARD_API int shard_TypeShape_is_reference(shard_TypeShape_t self);
	SHARD_API shard_status_t shard_TypeShape_operator_assign(shard_TypeShape_t self, shard_TypeShape_t TypeShape);
	SHARD_API shard_status_t shard_TypeShape_set_drop_method(shard_TypeShape_t self, shard_MethodSymbol_t method);
	SHARD_API shard_status_t shard_TypeShape_set_vtable(shard_TypeShape_t self, shard_MethodSymbol_t* entries, size_t entries_count);
	SHARD_API int shard_has_flag(shard_FrameSlotFlag_t value_, shard_FrameSlotFlag_t bit);
	SHARD_API int shard_is_frame_storage(shard_PlacementVerdict_t verdict);
	SHARD_API shard_FrameSlotFlag_t shard_operator_bit_or(shard_FrameSlotFlag_t left, shard_FrameSlotFlag_t right);

	// ========================================================================
	// compilation
	// ========================================================================
	SHARD_API shard_status_t shard_ByteCodeDecoder_ByteCodeDecoder_create(const void* code, shard_ByteCodeDecoder_t* out_handle);
	SHARD_API shard_status_t shard_ByteCodeDecoder_ByteCodeDecoder_create_by_overload_with_size(const void* code, size_t start, shard_ByteCodeDecoder_t* out_handle);
	SHARD_API shard_status_t shard_ByteCodeDecoder_ByteCodeDecoder_create_by_overload_with_size_t_and_size_t(const void* code, size_t start, size_t length, shard_ByteCodeDecoder_t* out_handle);
	SHARD_API void shard_ByteCodeDecoder_ByteCodeDecoder_destroy(shard_ByteCodeDecoder_t self);
	SHARD_API shard_ArrayTypeSymbol_t shard_ByteCodeDecoder_absorb_array_symbol(shard_ByteCodeDecoder_t self);
	SHARD_API int shard_ByteCodeDecoder_absorb_boolean(shard_ByteCodeDecoder_t self);
	SHARD_API wchar_t shard_ByteCodeDecoder_absorb_char16(shard_ByteCodeDecoder_t self);
	SHARD_API shard_ConstructorSymbol_t shard_ByteCodeDecoder_absorb_constructor_symbol(shard_ByteCodeDecoder_t self);
	SHARD_API shard_DelegateTypeSymbol_t shard_ByteCodeDecoder_absorb_delegate_type_symbol(shard_ByteCodeDecoder_t self);
	SHARD_API uint32_t shard_ByteCodeDecoder_absorb_field_slot(shard_ByteCodeDecoder_t self);
	SHARD_API shard_FieldSymbol_t shard_ByteCodeDecoder_absorb_field_symbol(shard_ByteCodeDecoder_t self);
	SHARD_API double shard_ByteCodeDecoder_absorb_float64(shard_ByteCodeDecoder_t self);
	SHARD_API int64_t shard_ByteCodeDecoder_absorb_int64(shard_ByteCodeDecoder_t self);
	SHARD_API intptr_t shard_ByteCodeDecoder_absorb_int_ptr(shard_ByteCodeDecoder_t self);
	SHARD_API size_t shard_ByteCodeDecoder_absorb_jump(shard_ByteCodeDecoder_t self);
	SHARD_API shard_MethodSymbol_t shard_ByteCodeDecoder_absorb_method_symbol(shard_ByteCodeDecoder_t self);
	SHARD_API shard_OpCode_t shard_ByteCodeDecoder_absorb_opcode(shard_ByteCodeDecoder_t self);
	SHARD_API size_t shard_ByteCodeDecoder_absorb_string(shard_ByteCodeDecoder_t self);
	SHARD_API shard_SyntaxSymbol_t shard_ByteCodeDecoder_absorb_symbol(shard_ByteCodeDecoder_t self);
	SHARD_API shard_StructSymbol_t shard_ByteCodeDecoder_absorb_type_symbol(shard_ByteCodeDecoder_t self);
	SHARD_API uint16_t shard_ByteCodeDecoder_absorb_uint16(shard_ByteCodeDecoder_t self);
	SHARD_API uint32_t shard_ByteCodeDecoder_absorb_uint32(shard_ByteCodeDecoder_t self);
	SHARD_API uint8_t shard_ByteCodeDecoder_absorb_uint8(shard_ByteCodeDecoder_t self);
	SHARD_API uint16_t shard_ByteCodeDecoder_absorb_variable_slot(shard_ByteCodeDecoder_t self);
	SHARD_API size_t shard_ByteCodeDecoder_get_cursor(shard_ByteCodeDecoder_t self);
	SHARD_API size_t shard_ByteCodeDecoder_index(shard_ByteCodeDecoder_t self);
	SHARD_API int shard_ByteCodeDecoder_is_eof(shard_ByteCodeDecoder_t self);
	SHARD_API size_t shard_ByteCodeDecoder_peek_jump_at(shard_ByteCodeDecoder_t self, size_t offset);
	SHARD_API shard_status_t shard_ByteCodeDecoder_set_cursor(shard_ByteCodeDecoder_t self, int64_t amount);
	SHARD_API shard_status_t shard_ByteCodeDecoder_skip_to_end(shard_ByteCodeDecoder_t self);
	SHARD_API shard_status_t shard_ByteCodeEmitter_ByteCodeEmitter_create(shard_VirtualProgramImage_t image, shard_SemanticModel_t model, shard_PragmaticModel_t pragmatic, shard_DiagnosticsContext_t diagnostics, shard_ByteCodeEmitter_t* out_handle);
	SHARD_API void shard_ByteCodeEmitter_ByteCodeEmitter_destroy(shard_ByteCodeEmitter_t self);
	SHARD_API shard_status_t shard_ByteCodeEmitter_emit(shard_ByteCodeEmitter_t self, shard_SyntaxTree_t tree);
	SHARD_API shard_status_t shard_ByteCodeEmitter_emit_conditional_chain(shard_ByteCodeEmitter_t self, shard_ConditionalClauseBaseSyntax_t head);
	SHARD_API int shard_ByteCodeEmitter_loop_scope(void);
	SHARD_API shard_status_t shard_ByteCodeEmitter_loop_scope_loop_scope_create(void** out_handle);
	SHARD_API void shard_ByteCodeEmitter_loop_scope_loop_scope_destroy(void* self);
	SHARD_API shard_status_t shard_ByteCodeEmitter_visit_accessor_declaration(shard_ByteCodeEmitter_t self, shard_AccessorDeclarationSyntax_t node);
	SHARD_API shard_status_t shard_ByteCodeEmitter_visit_await_expression(shard_ByteCodeEmitter_t self, shard_AwaitExpressionSyntax_t node);
	SHARD_API shard_status_t shard_ByteCodeEmitter_visit_binary_expression(shard_ByteCodeEmitter_t self, shard_BinaryExpressionSyntax_t node);
	SHARD_API shard_status_t shard_ByteCodeEmitter_visit_break_statement(shard_ByteCodeEmitter_t self, shard_BreakStatementSyntax_t node);
	SHARD_API shard_status_t shard_ByteCodeEmitter_visit_cast_expression(shard_ByteCodeEmitter_t self, shard_CastExpressionSyntax_t node);
	SHARD_API shard_status_t shard_ByteCodeEmitter_visit_collection_expression(shard_ByteCodeEmitter_t self, shard_CollectionExpressionSyntax_t node);
	SHARD_API shard_status_t shard_ByteCodeEmitter_visit_constructor_declaration(shard_ByteCodeEmitter_t self, shard_ConstructorDeclarationSyntax_t node);
	SHARD_API shard_status_t shard_ByteCodeEmitter_visit_continue_statement(shard_ByteCodeEmitter_t self, shard_ContinueStatementSyntax_t node);
	SHARD_API shard_status_t shard_ByteCodeEmitter_visit_default_expression(shard_ByteCodeEmitter_t self, shard_DefaultExpressionSyntax_t node);
	SHARD_API shard_status_t shard_ByteCodeEmitter_visit_defer_block(shard_ByteCodeEmitter_t self, shard_DeferBlockSyntax_t node);
	SHARD_API shard_status_t shard_ByteCodeEmitter_visit_defer_statement(shard_ByteCodeEmitter_t self, shard_DeferStatementSyntax_t node);
	SHARD_API shard_status_t shard_ByteCodeEmitter_visit_defer_variable(shard_ByteCodeEmitter_t self, shard_DeferVariableSyntax_t node);
	SHARD_API shard_status_t shard_ByteCodeEmitter_visit_expression_statement(shard_ByteCodeEmitter_t self, shard_ExpressionStatementSyntax_t node);
	SHARD_API shard_status_t shard_ByteCodeEmitter_visit_for_in_statement(shard_ByteCodeEmitter_t self, shard_ForInStatementSyntax_t node);
	SHARD_API shard_status_t shard_ByteCodeEmitter_visit_function_declaration(shard_ByteCodeEmitter_t self, shard_FunctionDeclarationSyntax_t node);
	SHARD_API shard_status_t shard_ByteCodeEmitter_visit_identifier_name_type(shard_ByteCodeEmitter_t self, shard_IdentifierNameTypeSyntax_t node);
	SHARD_API shard_status_t shard_ByteCodeEmitter_visit_if_expression(shard_ByteCodeEmitter_t self, shard_IfExpressionSyntax_t node);
	SHARD_API shard_status_t shard_ByteCodeEmitter_visit_if_statement(shard_ByteCodeEmitter_t self, shard_IfStatementSyntax_t node);
	SHARD_API shard_status_t shard_ByteCodeEmitter_visit_indexator_expression(shard_ByteCodeEmitter_t self, shard_IndexatorExpressionSyntax_t node);
	SHARD_API shard_status_t shard_ByteCodeEmitter_visit_invokation_expression(shard_ByteCodeEmitter_t self, shard_InvokationExpressionSyntax_t node);
	SHARD_API shard_status_t shard_ByteCodeEmitter_visit_is_expression(shard_ByteCodeEmitter_t self, shard_IsExpressionSyntax_t node);
	SHARD_API shard_status_t shard_ByteCodeEmitter_visit_lambda_expression(shard_ByteCodeEmitter_t self, shard_LambdaExpressionSyntax_t node);
	SHARD_API shard_status_t shard_ByteCodeEmitter_visit_literal_expression(shard_ByteCodeEmitter_t self, shard_LiteralExpressionSyntax_t node);
	SHARD_API shard_status_t shard_ByteCodeEmitter_visit_member_access_expression(shard_ByteCodeEmitter_t self, shard_MemberAccessExpressionSyntax_t node);
	SHARD_API shard_status_t shard_ByteCodeEmitter_visit_object_creation_expression(shard_ByteCodeEmitter_t self, shard_ObjectExpressionSyntax_t node);
	SHARD_API shard_status_t shard_ByteCodeEmitter_visit_operator_declaration(shard_ByteCodeEmitter_t self, shard_OperatorDeclarationSyntax_t node);
	SHARD_API shard_status_t shard_ByteCodeEmitter_visit_qualified_name_type(shard_ByteCodeEmitter_t self, shard_QualifiedNameTypeSyntax_t node);
	SHARD_API shard_status_t shard_ByteCodeEmitter_visit_range_expression(shard_ByteCodeEmitter_t self, shard_RangeExpressionSyntax_t node);
	SHARD_API shard_status_t shard_ByteCodeEmitter_visit_return_statement(shard_ByteCodeEmitter_t self, shard_ReturnStatementSyntax_t node);
	SHARD_API shard_status_t shard_ByteCodeEmitter_visit_statements_block(shard_ByteCodeEmitter_t self, shard_StatementsBlockSyntax_t node);
	SHARD_API shard_status_t shard_ByteCodeEmitter_visit_struct_declaration(shard_ByteCodeEmitter_t self, shard_StructDeclarationSyntax_t node);
	SHARD_API shard_status_t shard_ByteCodeEmitter_visit_throw_statement(shard_ByteCodeEmitter_t self, shard_ThrowStatementSyntax_t node);
	SHARD_API shard_status_t shard_ByteCodeEmitter_visit_try_statement(shard_ByteCodeEmitter_t self, shard_TryStatementSyntax_t node);
	SHARD_API shard_status_t shard_ByteCodeEmitter_visit_unary_expression(shard_ByteCodeEmitter_t self, shard_UnaryExpressionSyntax_t node);
	SHARD_API shard_status_t shard_ByteCodeEmitter_visit_unless_statement(shard_ByteCodeEmitter_t self, shard_UnlessStatementSyntax_t node);
	SHARD_API shard_status_t shard_ByteCodeEmitter_visit_until_statement(shard_ByteCodeEmitter_t self, shard_UntilStatementSyntax_t node);
	SHARD_API shard_status_t shard_ByteCodeEmitter_visit_variable_statement(shard_ByteCodeEmitter_t self, shard_VariableStatementSyntax_t node);
	SHARD_API shard_status_t shard_ByteCodeEmitter_visit_while_statement(shard_ByteCodeEmitter_t self, shard_WhileStatementSyntax_t node);
	SHARD_API shard_status_t shard_ByteCodeEncoder_ByteCodeEncoder_create(shard_VirtualProgramImage_t image, shard_ByteCodeEncoder_t* out_handle);
	SHARD_API void shard_ByteCodeEncoder_ByteCodeEncoder_destroy(shard_ByteCodeEncoder_t self);
	SHARD_API int shard_ByteCodeEncoder_FieldStoreKind(int value);
	SHARD_API shard_status_t shard_ByteCodeEncoder_append_data(void* code, const void* data, size_t size);
	SHARD_API shard_status_t shard_ByteCodeEncoder_emit_alloc_heap(shard_ByteCodeEncoder_t self, shard_StructSymbol_t type);
	SHARD_API shard_status_t shard_ByteCodeEncoder_emit_array_length(shard_ByteCodeEncoder_t self);
	SHARD_API shard_status_t shard_ByteCodeEncoder_emit_assert_nonnull(shard_ByteCodeEncoder_t self);
	SHARD_API shard_status_t shard_ByteCodeEncoder_emit_await(shard_ByteCodeEncoder_t self);
	SHARD_API shard_status_t shard_ByteCodeEncoder_emit_branch_null(shard_ByteCodeEncoder_t self, size_t jump);
	SHARD_API shard_status_t shard_ByteCodeEncoder_emit_call_delegate(shard_ByteCodeEncoder_t self, shard_DelegateTypeSymbol_t type);
	SHARD_API shard_status_t shard_ByteCodeEncoder_emit_call_method_into(shard_ByteCodeEncoder_t self, shard_MethodSymbol_t method, uint16_t slot);
	SHARD_API shard_status_t shard_ByteCodeEncoder_emit_call_method_symbol(shard_ByteCodeEncoder_t self, shard_MethodSymbol_t method, uint32_t interfaceSlot, uint16_t returnSlot);
	SHARD_API shard_status_t shard_ByteCodeEncoder_emit_cast(shard_ByteCodeEncoder_t self, shard_StructSymbol_t type);
	SHARD_API shard_status_t shard_ByteCodeEncoder_emit_cast_as(shard_ByteCodeEncoder_t self, shard_StructSymbol_t type);
	SHARD_API shard_status_t shard_ByteCodeEncoder_emit_cast_primitive(shard_ByteCodeEncoder_t self, shard_StructSymbol_t type);
	SHARD_API shard_status_t shard_ByteCodeEncoder_emit_compare_equal(shard_ByteCodeEncoder_t self);
	SHARD_API shard_status_t shard_ByteCodeEncoder_emit_compare_greater(shard_ByteCodeEncoder_t self);
	SHARD_API shard_status_t shard_ByteCodeEncoder_emit_compare_greater_or_equal(shard_ByteCodeEncoder_t self);
	SHARD_API shard_status_t shard_ByteCodeEncoder_emit_compare_less(shard_ByteCodeEncoder_t self);
	SHARD_API shard_status_t shard_ByteCodeEncoder_emit_compare_less_or_equal(shard_ByteCodeEncoder_t self);
	SHARD_API shard_status_t shard_ByteCodeEncoder_emit_compare_not_equal(shard_ByteCodeEncoder_t self);
	SHARD_API shard_status_t shard_ByteCodeEncoder_emit_create_range(shard_ByteCodeEncoder_t self, shard_StructSymbol_t type);
	SHARD_API shard_status_t shard_ByteCodeEncoder_emit_default_value(shard_ByteCodeEncoder_t self, shard_StructSymbol_t elementType, shard_SymbolTable_t table);
	SHARD_API shard_status_t shard_ByteCodeEncoder_emit_defer(shard_ByteCodeEncoder_t self, size_t target);
	SHARD_API shard_status_t shard_ByteCodeEncoder_emit_defer_break(shard_ByteCodeEncoder_t self);
	SHARD_API shard_status_t shard_ByteCodeEncoder_emit_defer_drain(shard_ByteCodeEncoder_t self, size_t count);
	SHARD_API shard_status_t shard_ByteCodeEncoder_emit_duplicate(shard_ByteCodeEncoder_t self);
	SHARD_API shard_status_t shard_ByteCodeEncoder_emit_end_catch(shard_ByteCodeEncoder_t self);
	SHARD_API shard_status_t shard_ByteCodeEncoder_emit_enter_try(shard_ByteCodeEncoder_t self, size_t handlerOffset);
	SHARD_API shard_status_t shard_ByteCodeEncoder_emit_finalize(shard_ByteCodeEncoder_t self);
	SHARD_API shard_status_t shard_ByteCodeEncoder_emit_halt(shard_ByteCodeEncoder_t self);
	SHARD_API shard_status_t shard_ByteCodeEncoder_emit_is_instance(shard_ByteCodeEncoder_t self, shard_StructSymbol_t type);
	SHARD_API shard_status_t shard_ByteCodeEncoder_emit_is_not_null(shard_ByteCodeEncoder_t self);
	SHARD_API shard_status_t shard_ByteCodeEncoder_emit_jump(shard_ByteCodeEncoder_t self, size_t jump);
	SHARD_API shard_status_t shard_ByteCodeEncoder_emit_jump_false(shard_ByteCodeEncoder_t self, size_t jump);
	SHARD_API shard_status_t shard_ByteCodeEncoder_emit_jump_table(shard_ByteCodeEncoder_t self, const void* targets);
	SHARD_API shard_status_t shard_ByteCodeEncoder_emit_jump_true(shard_ByteCodeEncoder_t self, size_t jump);
	SHARD_API shard_status_t shard_ByteCodeEncoder_emit_leave_try(shard_ByteCodeEncoder_t self);
	SHARD_API shard_status_t shard_ByteCodeEncoder_emit_load_arg(shard_ByteCodeEncoder_t self, uint16_t index);
	SHARD_API shard_status_t shard_ByteCodeEncoder_emit_load_array_element(shard_ByteCodeEncoder_t self);
	SHARD_API shard_status_t shard_ByteCodeEncoder_emit_load_const_bool(shard_ByteCodeEncoder_t self, int value_);
	SHARD_API shard_status_t shard_ByteCodeEncoder_emit_load_const_char16(shard_ByteCodeEncoder_t self, wchar_t value_);
	SHARD_API shard_status_t shard_ByteCodeEncoder_emit_load_const_float64(shard_ByteCodeEncoder_t self, double value_);
	SHARD_API shard_status_t shard_ByteCodeEncoder_emit_load_const_int64(shard_ByteCodeEncoder_t self, int64_t value_);
	SHARD_API shard_status_t shard_ByteCodeEncoder_emit_load_const_int8(shard_ByteCodeEncoder_t self, int8_t value_);
	SHARD_API shard_status_t shard_ByteCodeEncoder_emit_load_const_native_int(shard_ByteCodeEncoder_t self, intptr_t value_);
	SHARD_API shard_status_t shard_ByteCodeEncoder_emit_load_const_null(shard_ByteCodeEncoder_t self);
	SHARD_API shard_status_t shard_ByteCodeEncoder_emit_load_const_string(shard_ByteCodeEncoder_t self, const wchar_t* value_);
	SHARD_API shard_status_t shard_ByteCodeEncoder_emit_load_current_exception(shard_ByteCodeEncoder_t self);
	SHARD_API shard_status_t shard_ByteCodeEncoder_emit_load_enum_field(shard_ByteCodeEncoder_t self, shard_FieldSymbol_t field);
	SHARD_API shard_status_t shard_ByteCodeEncoder_emit_load_field(shard_ByteCodeEncoder_t self, uint32_t slot);
	SHARD_API shard_status_t shard_ByteCodeEncoder_emit_load_local(shard_ByteCodeEncoder_t self, uint16_t index);
	SHARD_API shard_status_t shard_ByteCodeEncoder_emit_load_slot_addr(shard_ByteCodeEncoder_t self, uint16_t slot);
	SHARD_API shard_status_t shard_ByteCodeEncoder_emit_load_static_field(shard_ByteCodeEncoder_t self, shard_FieldSymbol_t field);
	SHARD_API shard_status_t shard_ByteCodeEncoder_emit_load_type_argument(shard_ByteCodeEncoder_t self, uint16_t index, shard_StructSymbol_t type);
	SHARD_API shard_status_t shard_ByteCodeEncoder_emit_logical_and(shard_ByteCodeEncoder_t self);
	SHARD_API shard_status_t shard_ByteCodeEncoder_emit_logical_not(shard_ByteCodeEncoder_t self);
	SHARD_API shard_status_t shard_ByteCodeEncoder_emit_logical_or(shard_ByteCodeEncoder_t self);
	SHARD_API shard_status_t shard_ByteCodeEncoder_emit_math_add(shard_ByteCodeEncoder_t self);
	SHARD_API shard_status_t shard_ByteCodeEncoder_emit_math_and(shard_ByteCodeEncoder_t self);
	SHARD_API shard_status_t shard_ByteCodeEncoder_emit_math_div(shard_ByteCodeEncoder_t self);
	SHARD_API shard_status_t shard_ByteCodeEncoder_emit_math_mod(shard_ByteCodeEncoder_t self);
	SHARD_API shard_status_t shard_ByteCodeEncoder_emit_math_mult(shard_ByteCodeEncoder_t self);
	SHARD_API shard_status_t shard_ByteCodeEncoder_emit_math_negative(shard_ByteCodeEncoder_t self);
	SHARD_API shard_status_t shard_ByteCodeEncoder_emit_math_or(shard_ByteCodeEncoder_t self);
	SHARD_API shard_status_t shard_ByteCodeEncoder_emit_math_pow(shard_ByteCodeEncoder_t self);
	SHARD_API shard_status_t shard_ByteCodeEncoder_emit_math_shl(shard_ByteCodeEncoder_t self);
	SHARD_API shard_status_t shard_ByteCodeEncoder_emit_math_shr(shard_ByteCodeEncoder_t self);
	SHARD_API shard_status_t shard_ByteCodeEncoder_emit_math_sub(shard_ByteCodeEncoder_t self);
	SHARD_API shard_status_t shard_ByteCodeEncoder_emit_new_array(shard_ByteCodeEncoder_t self, shard_ArrayTypeSymbol_t type);
	SHARD_API shard_status_t shard_ByteCodeEncoder_emit_new_array_dynamic(shard_ByteCodeEncoder_t self, shard_ArrayTypeSymbol_t type);
	SHARD_API shard_status_t shard_ByteCodeEncoder_emit_new_delegate(shard_ByteCodeEncoder_t self, shard_DelegateTypeSymbol_t type, shard_MethodSymbol_t method);
	SHARD_API shard_status_t shard_ByteCodeEncoder_emit_nop(shard_ByteCodeEncoder_t self);
	SHARD_API shard_status_t shard_ByteCodeEncoder_emit_pop(shard_ByteCodeEncoder_t self);
	SHARD_API shard_status_t shard_ByteCodeEncoder_emit_rethrow(shard_ByteCodeEncoder_t self);
	SHARD_API shard_status_t shard_ByteCodeEncoder_emit_return(shard_ByteCodeEncoder_t self);
	SHARD_API shard_status_t shard_ByteCodeEncoder_emit_return_placed(shard_ByteCodeEncoder_t self);
	SHARD_API shard_status_t shard_ByteCodeEncoder_emit_store_arg(shard_ByteCodeEncoder_t self, uint16_t index);
	SHARD_API shard_status_t shard_ByteCodeEncoder_emit_store_array_element(shard_ByteCodeEncoder_t self);
	SHARD_API shard_status_t shard_ByteCodeEncoder_emit_store_current_exception(shard_ByteCodeEncoder_t self);
	SHARD_API shard_status_t shard_ByteCodeEncoder_emit_store_field(shard_ByteCodeEncoder_t self, uint32_t slot, shard_ByteCodeEncoder_FieldStoreKind_t kind);
	SHARD_API shard_status_t shard_ByteCodeEncoder_emit_store_local(shard_ByteCodeEncoder_t self, uint16_t index);
	SHARD_API shard_status_t shard_ByteCodeEncoder_emit_store_static_field(shard_ByteCodeEncoder_t self, shard_FieldSymbol_t field);
	SHARD_API shard_status_t shard_ByteCodeEncoder_emit_throw(shard_ByteCodeEncoder_t self);
	SHARD_API shard_status_t shard_ByteCodeEncoder_paste_data(void* code, size_t at, const void* data, size_t size);
	SHARD_API int shard_OpCode(int value);
	SHARD_API shard_status_t shard_ProgramDisassembler_ProgramDisassembler_create(shard_ApplicationDomain_t domain, shard_ProgramDisassembler_t* out_handle);
	SHARD_API void shard_ProgramDisassembler_ProgramDisassembler_destroy(shard_ProgramDisassembler_t self);
	SHARD_API shard_status_t shard_ProgramDisassembler_disassemble(shard_ProgramDisassembler_t self, void* out);
	SHARD_API shard_status_t shard_ProgramDisassembler_visit_accessor_declaration(shard_ProgramDisassembler_t self, shard_AccessorDeclarationSyntax_t node);
	SHARD_API shard_status_t shard_ProgramDisassembler_visit_constructor_declaration(shard_ProgramDisassembler_t self, shard_ConstructorDeclarationSyntax_t node);
	SHARD_API shard_status_t shard_ProgramDisassembler_visit_function_declaration(shard_ProgramDisassembler_t self, shard_FunctionDeclarationSyntax_t node);
	SHARD_API shard_status_t shard_ProgramDisassembler_visit_lambda_expression(shard_ProgramDisassembler_t self, shard_LambdaExpressionSyntax_t node);
	SHARD_API shard_status_t shard_ProgramDisassembler_visit_operator_declaration(shard_ProgramDisassembler_t self, shard_OperatorDeclarationSyntax_t node);
	SHARD_API shard_status_t shard_VirtualProgramImage_StringLiteral_StringLiteral_create(shard_VirtualProgramImage_StringLiteral_t* out_handle);
	SHARD_API void shard_VirtualProgramImage_StringLiteral_StringLiteral_destroy(shard_VirtualProgramImage_StringLiteral_t self);
	SHARD_API shard_status_t shard_VirtualProgramImage_VirtualProgramImage_create(shard_VirtualProgramImage_t* out_handle);
	SHARD_API void shard_VirtualProgramImage_VirtualProgramImage_destroy(shard_VirtualProgramImage_t self);
	SHARD_API uint32_t shard_VirtualProgramImage_add_string_literal(shard_VirtualProgramImage_t self, size_t offset, size_t length);
	SHARD_API shard_status_t shard_VirtualProgramImage_get_data_section(shard_VirtualProgramImage_t self, unsigned char* buffer, size_t buffer_len, size_t* out_len);
	SHARD_API shard_status_t shard_VirtualProgramImage_get_data_section_const(shard_VirtualProgramImage_t self, unsigned char* buffer, size_t buffer_len, size_t* out_len);
	SHARD_API shard_MethodSymbol_t shard_VirtualProgramImage_get_entry_point(shard_VirtualProgramImage_t self);
	SHARD_API shard_VirtualProgramImage_StringLiteral_t shard_VirtualProgramImage_get_string_literal(shard_VirtualProgramImage_t self, uint32_t index);
	SHARD_API size_t shard_VirtualProgramImage_get_string_literal_count(shard_VirtualProgramImage_t self);
	SHARD_API shard_status_t shard_VirtualProgramImage_get_text_section(shard_VirtualProgramImage_t self, unsigned char* buffer, size_t buffer_len, size_t* out_len);
	SHARD_API shard_status_t shard_VirtualProgramImage_get_text_section_const(shard_VirtualProgramImage_t self, unsigned char* buffer, size_t buffer_len, size_t* out_len);
	SHARD_API shard_status_t shard_VirtualProgramImage_operator_assign(shard_VirtualProgramImage_t self, shard_VirtualProgramImage_t other);
	SHARD_API shard_status_t shard_VirtualProgramImage_set_entry_point(shard_VirtualProgramImage_t self, shard_MethodSymbol_t method);

	// ========================================================================
	// runtime
	// ========================================================================
	SHARD_API shard_status_t shard_AsyncRuntime_AsyncRuntime_create(shard_VirtualMachine_t virtualMachine, shard_AsyncRuntime_t* out_handle);
	SHARD_API void shard_AsyncRuntime_AsyncRuntime_destroy(shard_AsyncRuntime_t self);
	SHARD_API shard_NativeAsyncResource_t shard_AsyncRuntime_add_resource(shard_AsyncRuntime_t self, shard_NativeAsyncResource_t resource);
	SHARD_API shard_status_t shard_AsyncRuntime_await(shard_AsyncRuntime_t self, shard_ObjectInstance_t task, shard_ObjectInstance_t* out_value);
	SHARD_API shard_status_t shard_AsyncRuntime_complete(shard_AsyncRuntime_t self, shard_ObjectInstance_t task);
	SHARD_API shard_status_t shard_AsyncRuntime_complete_by_overload_with_value(shard_AsyncRuntime_t self, shard_ObjectInstance_t task, shard_ObjectInstance_t result_);
	SHARD_API shard_status_t shard_AsyncRuntime_complete_state(shard_AsyncRuntime_t self, shard_ObjectInstance_t state, shard_ObjectInstance_t result_);
	SHARD_API shard_status_t shard_AsyncRuntime_complete_status(shard_AsyncRuntime_t self, shard_ObjectInstance_t state, int status, shard_ObjectInstance_t result_, shard_ObjectInstance_t exception);
	SHARD_API shard_status_t shard_AsyncRuntime_continue_with(shard_AsyncRuntime_t self, shard_ObjectInstance_t task, shard_ObjectInstance_t continuation, shard_ObjectInstance_t* out_value);
	SHARD_API shard_status_t shard_AsyncRuntime_create_wrapper(shard_AsyncRuntime_t self, shard_ObjectInstance_t state, shard_ObjectInstance_t* out_value);
	SHARD_API shard_status_t shard_AsyncRuntime_delay(shard_AsyncRuntime_t self, int64_t milliseconds, shard_ObjectInstance_t* out_value);
	SHARD_API shard_TaskRuntime_t shard_AsyncRuntime_ensure_record(shard_AsyncRuntime_t self, shard_ObjectInstance_t state);
	SHARD_API shard_status_t shard_AsyncRuntime_fail(shard_AsyncRuntime_t self, shard_ObjectInstance_t task, shard_ObjectInstance_t exception);
	SHARD_API shard_status_t shard_AsyncRuntime_fail_state(shard_AsyncRuntime_t self, shard_ObjectInstance_t state, shard_ObjectInstance_t exception);
	SHARD_API shard_EventLoop_t shard_AsyncRuntime_get_event_loop(shard_AsyncRuntime_t self);
	SHARD_API int shard_AsyncRuntime_is_completed(shard_AsyncRuntime_t self, shard_ObjectInstance_t task);
	SHARD_API shard_status_t shard_AsyncRuntime_launch(shard_AsyncRuntime_t self, shard_MethodSymbol_t method, const shard_ObjectInstance_t* arguments, size_t arguments_count, shard_ObjectInstance_t* out_value);
	SHARD_API shard_status_t shard_AsyncRuntime_operator_assign(shard_AsyncRuntime_t self, shard_AsyncRuntime_t AsyncRuntime);
	SHARD_API shard_status_t shard_CallStackFrame_CallStackFrame_create(shard_CallStackFrame_t* out_handle);
	SHARD_API void shard_CallStackFrame_CallStackFrame_destroy(shard_CallStackFrame_t self);
	SHARD_API int shard_CallStackFrame_LocalSlot(void);
	SHARD_API shard_status_t shard_CallStackFrame_LocalSlot_LocalSlot_create(void** out_handle);
	SHARD_API void shard_CallStackFrame_LocalSlot_LocalSlot_destroy(void* self);
	SHARD_API shard_status_t shard_CallStackFrame_complete_return(shard_CallStackFrame_t self, shard_ObjectInstance_t value_);
	SHARD_API shard_CallStackFrame_t shard_CallStackFrame_create(shard_MethodSymbol_t method, shard_FrameLayout_t layout, shard_SemanticModel_t model, shard_PragmaticModel_t pragmatic, shard_CallStackFrame_t previous, shard_GarbageCollector_t collector, unsigned char* externalReturnDestination, size_t externalReturnPayload, shard_FrameBlockPool_t pool);
	SHARD_API shard_status_t shard_CallStackFrame_decrement_pending_children(shard_CallStackFrame_t self);
	SHARD_API shard_status_t shard_CallStackFrame_destroy(shard_CallStackFrame_t frame, shard_FrameBlockPool_t pool);
	SHARD_API shard_status_t shard_CallStackFrame_ensure_local_storage(shard_CallStackFrame_t self, uint16_t slot, shard_ObjectInstance_t* out_value);
	SHARD_API shard_CallStackFrame_t shard_CallStackFrame_get_active_next(shard_CallStackFrame_t self);
	SHARD_API shard_CallStackFrame_t shard_CallStackFrame_get_active_previous(shard_CallStackFrame_t self);
	SHARD_API uint16_t shard_CallStackFrame_get_argument_count(shard_CallStackFrame_t self);
	SHARD_API unsigned char* shard_CallStackFrame_get_async_state(shard_CallStackFrame_t self);
	SHARD_API unsigned char* shard_CallStackFrame_get_awaited_state(shard_CallStackFrame_t self);
	SHARD_API shard_status_t shard_CallStackFrame_get_current_exception(shard_CallStackFrame_t self, shard_ObjectInstance_t* out_value);
	SHARD_API shard_status_t shard_CallStackFrame_get_defer_stack(shard_CallStackFrame_t self, size_t* buffer, size_t buffer_len, size_t* out_len);
	SHARD_API size_t shard_CallStackFrame_get_eval_depth(shard_CallStackFrame_t self);
	SHARD_API shard_status_t shard_CallStackFrame_get_exception_handlers(shard_CallStackFrame_t self, shard_ExceptionHandlerRecord_t* buffer, size_t buffer_len, size_t* out_len);
	SHARD_API size_t shard_CallStackFrame_get_instruction_pointer(shard_CallStackFrame_t self);
	SHARD_API shard_InterruptionReason_t shard_CallStackFrame_get_interruption(shard_CallStackFrame_t self);
	SHARD_API int shard_CallStackFrame_get_is_runnable(shard_CallStackFrame_t self);
	SHARD_API shard_status_t shard_CallStackFrame_get_local(shard_CallStackFrame_t self, uint16_t slot, shard_ObjectInstance_t* out_value);
	SHARD_API shard_status_t shard_CallStackFrame_get_local_address(shard_CallStackFrame_t self, uint16_t slot, shard_ObjectInstance_t* out_value);
	SHARD_API unsigned char* shard_CallStackFrame_get_local_entry(shard_CallStackFrame_t self, uint16_t slot);
	SHARD_API shard_status_t shard_CallStackFrame_get_local_view(shard_CallStackFrame_t self, uint16_t slot, shard_FrameEntryView_t* out_value);
	SHARD_API shard_MethodSymbol_t shard_CallStackFrame_get_method(shard_CallStackFrame_t self);
	SHARD_API uint32_t shard_CallStackFrame_get_pending_children(shard_CallStackFrame_t self);
	SHARD_API shard_CallStackFrame_t shard_CallStackFrame_get_previous(shard_CallStackFrame_t self);
	SHARD_API shard_status_t shard_CallStackFrame_get_return_destination(shard_CallStackFrame_t self, shard_ObjectInstance_t* out_value);
	SHARD_API unsigned char* shard_CallStackFrame_get_return_entry(shard_CallStackFrame_t self);
	SHARD_API size_t shard_CallStackFrame_get_return_payload_bytes(shard_CallStackFrame_t self);
	SHARD_API shard_status_t shard_CallStackFrame_get_return_slot(shard_CallStackFrame_t self, shard_ObjectInstance_t* out_value);
	SHARD_API shard_status_t shard_CallStackFrame_get_return_view(shard_CallStackFrame_t self, shard_FrameEntryView_t* out_value);
	SHARD_API int shard_CallStackFrame_get_suspended_at_return(shard_CallStackFrame_t self);
	SHARD_API uint16_t shard_CallStackFrame_get_variable_count(shard_CallStackFrame_t self);
	SHARD_API shard_status_t shard_CallStackFrame_increment_pending_children(shard_CallStackFrame_t self);
	SHARD_API shard_status_t shard_CallStackFrame_operator_assign(shard_CallStackFrame_t self, shard_CallStackFrame_t CallStackFrame);
	SHARD_API shard_status_t shard_CallStackFrame_peek_entry(shard_CallStackFrame_t self, shard_ObjectInstance_t* out_value);
	SHARD_API shard_status_t shard_CallStackFrame_peek_entry_at(shard_CallStackFrame_t self, size_t depthFromTop, shard_ObjectInstance_t* out_value);
	SHARD_API shard_status_t shard_CallStackFrame_peek_entry_with_byte(unsigned char* entry, shard_FrameEntryView_t* out_value);
	SHARD_API shard_status_t shard_CallStackFrame_pop_entry(shard_CallStackFrame_t self, shard_ObjectInstance_t* out_value);
	SHARD_API shard_status_t shard_CallStackFrame_push_entry(shard_CallStackFrame_t self, shard_TypeShape_t shape, int isReferenceStorage, const void* payload, size_t payloadBytes);
	SHARD_API shard_status_t shard_CallStackFrame_push_local(shard_CallStackFrame_t self, uint16_t slot);
	SHARD_API shard_status_t shard_CallStackFrame_reset_eval_depth(shard_CallStackFrame_t self, size_t depth);
	SHARD_API shard_status_t shard_CallStackFrame_set_active_next(shard_CallStackFrame_t self, shard_CallStackFrame_t frame);
	SHARD_API shard_status_t shard_CallStackFrame_set_active_previous(shard_CallStackFrame_t self, shard_CallStackFrame_t frame);
	SHARD_API shard_status_t shard_CallStackFrame_set_argument(shard_CallStackFrame_t self, uint16_t slot, shard_ObjectInstance_t value_);
	SHARD_API shard_status_t shard_CallStackFrame_set_async_state(shard_CallStackFrame_t self, unsigned char* state);
	SHARD_API shard_status_t shard_CallStackFrame_set_awaited_state(shard_CallStackFrame_t self, unsigned char* state);
	SHARD_API shard_status_t shard_CallStackFrame_set_current_exception(shard_CallStackFrame_t self, shard_ObjectInstance_t value_);
	SHARD_API shard_status_t shard_CallStackFrame_set_instruction_pointer(shard_CallStackFrame_t self, size_t offset);
	SHARD_API shard_status_t shard_CallStackFrame_set_interruption(shard_CallStackFrame_t self, shard_InterruptionReason_t reason);
	SHARD_API shard_status_t shard_CallStackFrame_set_is_runnable(shard_CallStackFrame_t self, int value_);
	SHARD_API shard_status_t shard_CallStackFrame_set_local(shard_CallStackFrame_t self, uint16_t slot, shard_ObjectInstance_t value_);
	SHARD_API shard_status_t shard_CallStackFrame_set_return_result(shard_CallStackFrame_t self, shard_ObjectInstance_t value_);
	SHARD_API shard_status_t shard_CallStackFrame_set_suspended_at_return(shard_CallStackFrame_t self, int value_);
	SHARD_API shard_status_t shard_CallStackFrame_write_return(shard_CallStackFrame_t self, shard_TypeShape_t shape, const void* payload, size_t bytes);
	SHARD_API shard_status_t shard_ContinuationJob_ContinuationJob_create(shard_ContinuationJob_t* out_handle);
	SHARD_API void shard_ContinuationJob_ContinuationJob_destroy(shard_ContinuationJob_t self);
	SHARD_API shard_status_t shard_EventLoop_EventLoop_create(shard_EventLoop_t* out_handle);
	SHARD_API void shard_EventLoop_EventLoop_destroy(shard_EventLoop_t self);
	SHARD_API void* shard_EventLoop_get_native_loop(shard_EventLoop_t self);
	SHARD_API int shard_EventLoop_is_alive(shard_EventLoop_t self);
	SHARD_API shard_status_t shard_EventLoop_operator_assign(shard_EventLoop_t self, shard_EventLoop_t EventLoop);
	SHARD_API int shard_EventLoop_run_once(shard_EventLoop_t self, int block_);
	SHARD_API shard_status_t shard_EventLoop_schedule_timer(shard_EventLoop_t self, uint64_t milliseconds, void* callback, void* context, void* cancel);
	SHARD_API shard_status_t shard_EventLoop_stop(shard_EventLoop_t self);
	SHARD_API shard_status_t shard_ExceptionHandlerRecord_ExceptionHandlerRecord_create(shard_ExceptionHandlerRecord_t* out_handle);
	SHARD_API void shard_ExceptionHandlerRecord_ExceptionHandlerRecord_destroy(shard_ExceptionHandlerRecord_t self);
	SHARD_API shard_status_t shard_FrameBlockPool_FrameBlockPool_create(shard_FrameBlockPool_t* out_handle);
	SHARD_API void shard_FrameBlockPool_FrameBlockPool_destroy(shard_FrameBlockPool_t self);
	SHARD_API unsigned char* shard_FrameBlockPool_acquire(shard_FrameBlockPool_t self, size_t bytes);
	SHARD_API shard_status_t shard_FrameBlockPool_operator_assign(shard_FrameBlockPool_t self, shard_FrameBlockPool_t FrameBlockPool);
	SHARD_API shard_status_t shard_FrameBlockPool_release(shard_FrameBlockPool_t self, unsigned char* block_, size_t bytes);
	SHARD_API shard_status_t shard_FrameBlockPool_release_all(shard_FrameBlockPool_t self);
	SHARD_API shard_status_t shard_FrameEntryView_FrameEntryView_create(shard_FrameEntryView_t* out_handle);
	SHARD_API void shard_FrameEntryView_FrameEntryView_destroy(shard_FrameEntryView_t self);
	SHARD_API shard_status_t shard_GarbageCollector_GarbageCollector_create(shard_SemanticModel_t model, shard_PragmaticModel_t pragmatic, shard_GarbageCollector_t* out_handle);
	SHARD_API void shard_GarbageCollector_GarbageCollector_destroy(shard_GarbageCollector_t self);
	SHARD_API int shard_GarbageCollector_Schedule(void);
	SHARD_API shard_status_t shard_GarbageCollector_Schedule_Schedule_create(void** out_handle);
	SHARD_API void shard_GarbageCollector_Schedule_Schedule_destroy(void* self);
	SHARD_API int shard_GarbageCollector_StaticKey(void);
	SHARD_API int shard_GarbageCollector_StaticKeyHash(void);
	SHARD_API shard_status_t shard_GarbageCollector_StaticKeyHash_StaticKeyHash_create(void** out_handle);
	SHARD_API void shard_GarbageCollector_StaticKeyHash_StaticKeyHash_destroy(void* self);
	SHARD_API shard_status_t shard_GarbageCollector_StaticKeyHash_operator_call(void* self, void* key);
	SHARD_API shard_status_t shard_GarbageCollector_StaticKey_StaticKey_create(void** out_handle);
	SHARD_API void shard_GarbageCollector_StaticKey_StaticKey_destroy(void* self);
	SHARD_API shard_status_t shard_GarbageCollector_StaticKey_operator_equal(void* self, void* other);
	SHARD_API int shard_GarbageCollector_StaticStorage(void);
	SHARD_API shard_status_t shard_GarbageCollector_StaticStorage_StaticStorage_create(void** out_handle);
	SHARD_API void shard_GarbageCollector_StaticStorage_StaticStorage_destroy(void* self);
	SHARD_API int shard_GarbageCollector_Stats(void);
	SHARD_API shard_status_t shard_GarbageCollector_Stats_Stats_create(void** out_handle);
	SHARD_API void shard_GarbageCollector_Stats_Stats_destroy(void* self);
	SHARD_API shard_status_t shard_GarbageCollector_add_root(shard_GarbageCollector_t self, shard_ObjectInstance_t instance);
	SHARD_API shard_status_t shard_GarbageCollector_allocate_array(shard_GarbageCollector_t self, shard_StructSymbol_t elementType, int64_t length, shard_ObjectInstance_t* out_value);
	SHARD_API shard_status_t shard_GarbageCollector_allocate_array_by_overload_with_integer(shard_GarbageCollector_t self, shard_TypeShape_t arrayShape, shard_TypeShape_t elementShape, int64_t length, shard_ObjectInstance_t* out_value);
	SHARD_API shard_status_t shard_GarbageCollector_allocate_byte_array(shard_GarbageCollector_t self, int64_t length, shard_ObjectInstance_t* out_value);
	SHARD_API shard_status_t shard_GarbageCollector_allocate_instance(shard_GarbageCollector_t self, shard_TypeShape_t shape, shard_ObjectInstance_t* out_value);
	SHARD_API shard_status_t shard_GarbageCollector_allocate_instance_by_overload_with_size(shard_GarbageCollector_t self, shard_TypeShape_t shape, size_t payloadBytes, shard_ObjectInstance_t* out_value);
	SHARD_API shard_status_t shard_GarbageCollector_allocate_string(shard_GarbageCollector_t self, const wchar_t* value_, shard_ObjectInstance_t* out_value);
	SHARD_API shard_status_t shard_GarbageCollector_collect(shard_GarbageCollector_t self);
	SHARD_API shard_status_t shard_GarbageCollector_copy_payload(shard_GarbageCollector_t self, unsigned char* destination, unsigned char* source, shard_TypeShape_t shape, int counted);
	SHARD_API int shard_GarbageCollector_counts_field_references(unsigned char* payload);
	SHARD_API shard_status_t shard_GarbageCollector_forget_weak_slot(shard_GarbageCollector_t self, void* address);
	SHARD_API shard_ObjectHeader_t shard_GarbageCollector_get_header(unsigned char* payload);
	SHARD_API size_t shard_GarbageCollector_get_instance_count(shard_GarbageCollector_t self);
	SHARD_API size_t shard_GarbageCollector_get_live_object_bytes(shard_GarbageCollector_t self);
	SHARD_API size_t shard_GarbageCollector_get_mapped_bytes(shard_GarbageCollector_t self);
	SHARD_API shard_status_t shard_GarbageCollector_get_static_storage(shard_GarbageCollector_t self, shard_FieldSymbol_t field, shard_TypeShape_t shape, shard_ObjectInstance_t* out_value);
	SHARD_API size_t shard_GarbageCollector_get_total_allocated_bytes(shard_GarbageCollector_t self);
	SHARD_API size_t shard_GarbageCollector_get_total_allocations(shard_GarbageCollector_t self);
	SHARD_API size_t shard_GarbageCollector_get_total_collections(shard_GarbageCollector_t self);
	SHARD_API size_t shard_GarbageCollector_get_zero_count_size(shard_GarbageCollector_t self);
	SHARD_API shard_status_t shard_GarbageCollector_intern_string(shard_GarbageCollector_t self, const wchar_t* value_, shard_ObjectInstance_t* out_value);
	SHARD_API int shard_GarbageCollector_is_heap_backed(shard_GarbageCollector_t self, unsigned char* payload);
	SHARD_API shard_status_t shard_GarbageCollector_operator_assign(shard_GarbageCollector_t self, shard_GarbageCollector_t GarbageCollector);
	SHARD_API shard_status_t shard_GarbageCollector_pin(shard_GarbageCollector_t self, shard_ObjectInstance_t instance);
	SHARD_API shard_status_t shard_GarbageCollector_reconcile(shard_GarbageCollector_t self);
	SHARD_API shard_status_t shard_GarbageCollector_register_frame(shard_GarbageCollector_t self, shard_CallStackFrame_t frame);
	SHARD_API shard_status_t shard_GarbageCollector_register_weak_slot(shard_GarbageCollector_t self, unsigned char* address, unsigned char* target);
	SHARD_API shard_status_t shard_GarbageCollector_release(shard_GarbageCollector_t self, unsigned char* payload);
	SHARD_API shard_status_t shard_GarbageCollector_remove_root(shard_GarbageCollector_t self, shard_ObjectInstance_t instance);
	SHARD_API shard_status_t shard_GarbageCollector_retain(shard_GarbageCollector_t self, unsigned char* payload);
	SHARD_API shard_status_t shard_GarbageCollector_set_finalizer_runner(shard_GarbageCollector_t self, void* runner, void* context);
	SHARD_API shard_status_t shard_GarbageCollector_set_stress_mode(shard_GarbageCollector_t self, int enabled);
	SHARD_API shard_status_t shard_GarbageCollector_store_pointer(shard_GarbageCollector_t self, unsigned char* address, unsigned char* value_, int counted);
	SHARD_API shard_status_t shard_GarbageCollector_store_weak_pointer(shard_GarbageCollector_t self, unsigned char* address, unsigned char* value_);
	SHARD_API shard_status_t shard_GarbageCollector_terminate(shard_GarbageCollector_t self);
	SHARD_API shard_status_t shard_GarbageCollector_unpin(shard_GarbageCollector_t self, size_t count);
	SHARD_API shard_status_t shard_GarbageCollector_unregister_frame(shard_GarbageCollector_t self, shard_CallStackFrame_t frame);
	SHARD_API int shard_InterruptionReason(int value);
	SHARD_API shard_status_t shard_NativeAsyncResource_NativeAsyncResource_create(shard_NativeAsyncResource_t* out_handle);
	SHARD_API void shard_NativeAsyncResource_NativeAsyncResource_destroy(shard_NativeAsyncResource_t self);
	SHARD_API shard_status_t shard_ObjectHeader_ObjectHeader_create(shard_ObjectHeader_t* out_handle);
	SHARD_API void shard_ObjectHeader_ObjectHeader_destroy(shard_ObjectHeader_t self);
	SHARD_API shard_status_t shard_ObjectHeader_add_reference_count(shard_ObjectHeader_t self, uint32_t delta);
	SHARD_API shard_status_t shard_ObjectHeader_clear_finalized(shard_ObjectHeader_t self);
	SHARD_API shard_status_t shard_ObjectHeader_clear_young(shard_ObjectHeader_t self);
	SHARD_API uint32_t shard_ObjectHeader_get_reference_count(shard_ObjectHeader_t self);
	SHARD_API int shard_ObjectHeader_is_finalized(shard_ObjectHeader_t self);
	SHARD_API int shard_ObjectHeader_is_finalized_with_slot(uint32_t control);
	SHARD_API int shard_ObjectHeader_is_listed(uint32_t control);
	SHARD_API int shard_ObjectHeader_is_listed_in_zct(shard_ObjectHeader_t self);
	SHARD_API int shard_ObjectHeader_is_marked(shard_ObjectHeader_t self);
	SHARD_API int shard_ObjectHeader_is_marked_with_slot(uint32_t control);
	SHARD_API int shard_ObjectHeader_is_stack_pinned(shard_ObjectHeader_t self);
	SHARD_API int shard_ObjectHeader_is_stack_pinned_with_slot(uint32_t control);
	SHARD_API int shard_ObjectHeader_is_young(shard_ObjectHeader_t self);
	SHARD_API int shard_ObjectHeader_is_young_with_slot(uint32_t control);
	SHARD_API uint32_t shard_ObjectHeader_reference_count(uint32_t control);
	SHARD_API shard_status_t shard_ObjectHeader_set_finalized(shard_ObjectHeader_t self);
	SHARD_API shard_status_t shard_ObjectHeader_set_reference_count(shard_ObjectHeader_t self, uint32_t count);
	SHARD_API shard_status_t shard_ObjectHeader_set_young(shard_ObjectHeader_t self);
	SHARD_API shard_status_t shard_ObjectHeader_subtract_reference_count(shard_ObjectHeader_t self);
	SHARD_API shard_status_t shard_ObjectInstance_ObjectInstance_create(shard_ObjectInstance_t* out_handle);
	SHARD_API shard_status_t shard_ObjectInstance_ObjectInstance_create_with_type_shape_and_byte_and_garbage_collector(shard_TypeShape_t shape, unsigned char* memory, shard_GarbageCollector_t collector, shard_ObjectInstance_t* out_handle);
	SHARD_API void shard_ObjectInstance_ObjectInstance_destroy(shard_ObjectInstance_t self);
	SHARD_API shard_status_t shard_ObjectInstance_array_element(shard_ObjectInstance_t self, int64_t index, shard_TypeShape_t elementShape, shard_ObjectInstance_t* out_value);
	SHARD_API int64_t shard_ObjectInstance_array_length(shard_ObjectInstance_t self);
	SHARD_API int shard_ObjectInstance_as_boolean(shard_ObjectInstance_t self);
	SHARD_API wchar_t shard_ObjectInstance_as_char(shard_ObjectInstance_t self);
	SHARD_API double shard_ObjectInstance_as_float(shard_ObjectInstance_t self);
	SHARD_API int64_t shard_ObjectInstance_as_integer(shard_ObjectInstance_t self);
	SHARD_API int64_t shard_ObjectInstance_as_length(shard_ObjectInstance_t self);
	SHARD_API uintptr_t shard_ObjectInstance_as_nint(shard_ObjectInstance_t self);
	SHARD_API unsigned char* shard_ObjectInstance_as_pointer(shard_ObjectInstance_t self);
	SHARD_API shard_status_t shard_ObjectInstance_as_string(shard_ObjectInstance_t self, wchar_t* buffer, size_t buffer_len, size_t* out_len);
	SHARD_API uint8_t* shard_ObjectInstance_byte_array_data(shard_ObjectInstance_t self);
	SHARD_API shard_status_t shard_ObjectInstance_clear_array_element(shard_ObjectInstance_t self, int64_t index);
	SHARD_API int shard_ObjectInstance_equals(shard_ObjectInstance_t self, shard_ObjectInstance_t other);
	SHARD_API shard_GarbageCollector_t shard_ObjectInstance_get_collector(shard_ObjectInstance_t self);
	SHARD_API shard_TypeShape_t shard_ObjectInstance_get_concrete_shape(shard_ObjectInstance_t self);
	SHARD_API shard_status_t shard_ObjectInstance_get_field_by_slot(shard_ObjectInstance_t self, uint32_t slot, shard_ObjectInstance_t* out_value);
	SHARD_API shard_status_t shard_ObjectInstance_get_field_by_symbol(shard_ObjectInstance_t self, shard_FieldSymbol_t field, shard_ObjectInstance_t* out_value);
	SHARD_API unsigned char* shard_ObjectInstance_get_memory(shard_ObjectInstance_t self);
	SHARD_API shard_TypeShape_t shard_ObjectInstance_get_shape(shard_ObjectInstance_t self);
	SHARD_API shard_status_t shard_ObjectInstance_init_reference_field(shard_ObjectInstance_t self, uint32_t slot, shard_ObjectInstance_t value_);
	SHARD_API int shard_ObjectInstance_is_null(shard_ObjectInstance_t self);
	SHARD_API shard_status_t shard_ObjectInstance_null(shard_ObjectInstance_t* out_value);
	SHARD_API shard_status_t shard_ObjectInstance_retype(shard_ObjectInstance_t self, shard_TypeShape_t shape, shard_ObjectInstance_t* out_value);
	SHARD_API shard_status_t shard_ObjectInstance_set_array_element(shard_ObjectInstance_t self, int64_t index, shard_ObjectInstance_t value_, shard_TypeShape_t elementShape);
	SHARD_API shard_status_t shard_ObjectInstance_set_field_by_slot(shard_ObjectInstance_t self, uint32_t slot, shard_ObjectInstance_t value_);
	SHARD_API shard_status_t shard_ObjectInstance_set_field_by_symbol(shard_ObjectInstance_t self, shard_FieldSymbol_t field, shard_ObjectInstance_t value_);
	SHARD_API shard_status_t shard_ObjectInstance_set_scalar_field(shard_ObjectInstance_t self, uint32_t slot, shard_ObjectInstance_t value_);
	SHARD_API shard_status_t shard_ObjectInstance_write_boolean(shard_ObjectInstance_t self, int value_);
	SHARD_API shard_status_t shard_ObjectInstance_write_char(shard_ObjectInstance_t self, wchar_t value_);
	SHARD_API shard_status_t shard_ObjectInstance_write_float(shard_ObjectInstance_t self, double value_);
	SHARD_API shard_status_t shard_ObjectInstance_write_integer(shard_ObjectInstance_t self, int64_t value_);
	SHARD_API shard_status_t shard_ObjectInstance_write_length(shard_ObjectInstance_t self, int64_t value_);
	SHARD_API shard_status_t shard_ObjectInstance_write_pointer(shard_ObjectInstance_t self, unsigned char* value_);
	SHARD_API shard_status_t shard_PrimitiveMath_PrimitiveMath_create(shard_PrimitiveMath_t* out_handle);
	SHARD_API void shard_PrimitiveMath_PrimitiveMath_destroy(shard_PrimitiveMath_t self);
	SHARD_API shard_PrimitiveStatus_t shard_PrimitiveMath_binary_math(shard_OpCode_t op, shard_PrimitiveShapes_t shapes, shard_ObjectInstance_t left, shard_ObjectInstance_t right, shard_ScalarResult_t result_);
	SHARD_API shard_PrimitiveStatus_t shard_PrimitiveMath_compare(shard_OpCode_t op, shard_PrimitiveShapes_t shapes, shard_ObjectInstance_t left, shard_ObjectInstance_t right, shard_ScalarResult_t result_);
	SHARD_API shard_PrimitiveStatus_t shard_PrimitiveMath_convert(shard_PrimitiveShapes_t shapes, shard_ObjectInstance_t value_, shard_StructSymbol_t targetType, shard_TypeShape_t targetShape, shard_ScalarResult_t result_);
	SHARD_API shard_PrimitiveStatus_t shard_PrimitiveMath_negate(shard_PrimitiveShapes_t shapes, shard_ObjectInstance_t value_, shard_ScalarResult_t result_);
	SHARD_API shard_status_t shard_PrimitiveMath_to_display_string(shard_ObjectInstance_t value_, wchar_t* buffer, size_t buffer_len, size_t* out_len);
	SHARD_API shard_status_t shard_PrimitiveMath_to_display_string_by_overload_with_value(shard_PrimitiveShapes_t shapes, shard_ObjectInstance_t value_, wchar_t* buffer, size_t buffer_len, size_t* out_len);
	SHARD_API shard_status_t shard_PrimitiveShapes_PrimitiveShapes_create(shard_PrimitiveShapes_t* out_handle);
	SHARD_API void shard_PrimitiveShapes_PrimitiveShapes_destroy(shard_PrimitiveShapes_t self);
	SHARD_API int shard_PrimitiveStatus(int value);
	SHARD_API shard_status_t shard_ScalarResult_ScalarResult_create(shard_ScalarResult_t* out_handle);
	SHARD_API void shard_ScalarResult_ScalarResult_destroy(shard_ScalarResult_t self);
	SHARD_API int shard_SlabAllocator_FreeClass(void);
	SHARD_API shard_status_t shard_SlabAllocator_FreeClass_FreeClass_create(void** out_handle);
	SHARD_API void shard_SlabAllocator_FreeClass_FreeClass_destroy(void* self);
	SHARD_API int shard_SlabAllocator_Page(void);
	SHARD_API shard_status_t shard_SlabAllocator_Page_Page_create(void** out_handle);
	SHARD_API void shard_SlabAllocator_Page_Page_destroy(void* self);
	SHARD_API shard_status_t shard_SlabAllocator_SlabAllocator_create(shard_SlabAllocator_t* out_handle);
	SHARD_API void shard_SlabAllocator_SlabAllocator_destroy(shard_SlabAllocator_t self);
	SHARD_API unsigned char* shard_SlabAllocator_allocate(shard_SlabAllocator_t self, size_t bytes);
	SHARD_API size_t shard_SlabAllocator_class_of(size_t bytes);
	SHARD_API shard_status_t shard_SlabAllocator_deallocate(shard_SlabAllocator_t self, unsigned char* block_, size_t bytes);
	SHARD_API size_t shard_SlabAllocator_get_mapped_bytes(shard_SlabAllocator_t self);
	SHARD_API size_t shard_SlabAllocator_get_page_count(shard_SlabAllocator_t self);
	SHARD_API shard_status_t shard_SlabAllocator_operator_assign(shard_SlabAllocator_t self, shard_SlabAllocator_t SlabAllocator);
	SHARD_API shard_status_t shard_SlabAllocator_release_all(shard_SlabAllocator_t self);
	SHARD_API shard_status_t shard_TaskContinuation_TaskContinuation_create(shard_TaskContinuation_t* out_handle);
	SHARD_API void shard_TaskContinuation_TaskContinuation_destroy(shard_TaskContinuation_t self);
	SHARD_API shard_status_t shard_TaskRuntime_TaskRuntime_create(shard_TaskRuntime_t* out_handle);
	SHARD_API void shard_TaskRuntime_TaskRuntime_destroy(shard_TaskRuntime_t self);
	SHARD_API int shard_TaskStatus(int value);
	SHARD_API shard_status_t shard_VirtualMachine_VirtualMachine_create(shard_VirtualProgramImage_t program, shard_SemanticModel_t model, shard_PragmaticModel_t pragmatic, shard_VirtualMachine_t* out_handle);
	SHARD_API void shard_VirtualMachine_VirtualMachine_destroy(shard_VirtualMachine_t self);
	SHARD_API shard_status_t shard_VirtualMachine_build_runtime_exception(shard_VirtualMachine_t self, const wchar_t* message, shard_ObjectInstance_t* out_value);
	SHARD_API shard_status_t shard_VirtualMachine_create_string(shard_VirtualMachine_t self, const wchar_t* value_, shard_ObjectInstance_t* out_value);
	SHARD_API shard_status_t shard_VirtualMachine_finalize_instance(shard_VirtualMachine_t self, shard_ObjectInstance_t instance);
	SHARD_API shard_AsyncRuntime_t shard_VirtualMachine_get_async(shard_VirtualMachine_t self);
	SHARD_API shard_AsyncRuntime_t shard_VirtualMachine_get_async_const(shard_VirtualMachine_t self);
	SHARD_API shard_GarbageCollector_t shard_VirtualMachine_get_collector(shard_VirtualMachine_t self);
	SHARD_API shard_CallStackFrame_t shard_VirtualMachine_get_current_frame(shard_VirtualMachine_t self);
	SHARD_API int shard_VirtualMachine_get_has_unhandled_exception(shard_VirtualMachine_t self);
	SHARD_API shard_SemanticModel_t shard_VirtualMachine_get_model(shard_VirtualMachine_t self);
	SHARD_API shard_PragmaticModel_t shard_VirtualMachine_get_pragmatic(shard_VirtualMachine_t self);
	SHARD_API shard_PrimitiveShapes_t shard_VirtualMachine_get_primitive_shapes(shard_VirtualMachine_t self);
	SHARD_API shard_VirtualProgramImage_t shard_VirtualMachine_get_program(shard_VirtualMachine_t self);
	SHARD_API shard_status_t shard_VirtualMachine_get_unhandled_exception(shard_VirtualMachine_t self, shard_ObjectInstance_t* out_value);
	SHARD_API shard_status_t shard_VirtualMachine_get_unhandled_message(shard_VirtualMachine_t self, wchar_t* buffer, size_t buffer_len, size_t* out_len);
	SHARD_API shard_status_t shard_VirtualMachine_invoke(shard_VirtualMachine_t self, shard_MethodSymbol_t method, const shard_ObjectInstance_t* arguments, size_t arguments_count, unsigned char* destination, size_t destinationBytes, shard_FrameLayout_t layout, uint32_t interfaceSlot, shard_ObjectInstance_t* out_value);
	SHARD_API shard_status_t shard_VirtualMachine_invoke_native_handler(shard_VirtualMachine_t self, shard_func_handler_t handler, const shard_ObjectInstance_t* arguments, size_t arguments_count, shard_ObjectInstance_t* out_value);
	SHARD_API shard_status_t shard_VirtualMachine_operator_assign(shard_VirtualMachine_t self, shard_VirtualMachine_t VirtualMachine);
	SHARD_API shard_status_t shard_VirtualMachine_raise_exception(shard_VirtualMachine_t self, shard_ObjectInstance_t exception);
	SHARD_API shard_status_t shard_VirtualMachine_raise_runtime_exception(shard_VirtualMachine_t self, const wchar_t* message);
	SHARD_API shard_status_t shard_VirtualMachine_run(shard_VirtualMachine_t self);
	SHARD_API shard_status_t shard_VirtualMachine_try_invoke(shard_VirtualMachine_t self, shard_MethodSymbol_t method, const shard_ObjectInstance_t* arguments, size_t arguments_count, shard_ObjectInstance_t outException, unsigned char* destination, size_t destinationBytes, shard_ObjectInstance_t* out_value);
	SHARD_API shard_ObjectHeader_t shard_header_of(unsigned char* payload);
	SHARD_API size_t shard_object_bytes(size_t payloadBytes);
	SHARD_API int shard_operator_equal(shard_ObjectInstance_t value_, const void* nullptr_t);
	SHARD_API int shard_operator_not_equal(shard_ObjectInstance_t value_, const void* nullptr_t);
	SHARD_API unsigned char* shard_payload_of(shard_ObjectHeader_t header);

	// ========================================================================
	// native library framework
	// ========================================================================
	SHARD_API shard_status_t shard_AsyncFuncCallState_AsyncFuncCallState_create(shard_VirtualMachine_t vm, shard_CallStackFrame_t frame, shard_MethodSymbol_t method, shard_ObjectInstance_t taskState, shard_AsyncFuncCallState_t* out_handle);
	SHARD_API void shard_AsyncFuncCallState_AsyncFuncCallState_destroy(shard_AsyncFuncCallState_t self);
	SHARD_API shard_status_t shard_AsyncFuncCallState_complete(shard_AsyncFuncCallState_t self);
	SHARD_API shard_status_t shard_AsyncFuncCallState_complete_sync(shard_AsyncFuncCallState_t self, shard_func_handler_t handler);
	SHARD_API shard_status_t shard_AsyncFuncCallState_complete_with_boolean(shard_AsyncFuncCallState_t self, int value_);
	SHARD_API shard_status_t shard_AsyncFuncCallState_complete_with_integer(shard_AsyncFuncCallState_t self, int64_t value_);
	SHARD_API shard_status_t shard_AsyncFuncCallState_complete_with_text(shard_AsyncFuncCallState_t self, const wchar_t* value_);
	SHARD_API shard_status_t shard_AsyncFuncCallState_complete_with_value(shard_AsyncFuncCallState_t self, shard_ObjectInstance_t value_);
	SHARD_API shard_status_t shard_AsyncFuncCallState_defer(shard_AsyncFuncCallState_t self, shard_AsyncToken_t* out_value);
	SHARD_API shard_status_t shard_AsyncFuncCallState_fail_by_name(shard_AsyncFuncCallState_t self, const wchar_t* errorMessage);
	SHARD_API shard_status_t shard_AsyncFuncCallState_fail_value(shard_AsyncFuncCallState_t self, shard_ObjectInstance_t exception);
	SHARD_API shard_status_t shard_AsyncFuncCallState_get_argument(shard_AsyncFuncCallState_t self, size_t index, shard_ObjectInstance_t* out_value);
	SHARD_API size_t shard_AsyncFuncCallState_get_argument_count(shard_AsyncFuncCallState_t self);
	SHARD_API int shard_AsyncFuncCallState_get_boolean_argument(shard_AsyncFuncCallState_t self, size_t index);
	SHARD_API wchar_t shard_AsyncFuncCallState_get_char_argument(shard_AsyncFuncCallState_t self, size_t index);
	SHARD_API double shard_AsyncFuncCallState_get_float_argument(shard_AsyncFuncCallState_t self, size_t index);
	SHARD_API shard_CallStackFrame_t shard_AsyncFuncCallState_get_frame(shard_AsyncFuncCallState_t self);
	SHARD_API int64_t shard_AsyncFuncCallState_get_integer_argument(shard_AsyncFuncCallState_t self, size_t index);
	SHARD_API shard_MethodSymbol_t shard_AsyncFuncCallState_get_method(shard_AsyncFuncCallState_t self);
	SHARD_API uintptr_t shard_AsyncFuncCallState_get_nint_argument(shard_AsyncFuncCallState_t self, size_t index);
	SHARD_API shard_status_t shard_AsyncFuncCallState_get_string_argument(shard_AsyncFuncCallState_t self, size_t index, wchar_t* buffer, size_t buffer_len, size_t* out_len);
	SHARD_API shard_status_t shard_AsyncFuncCallState_get_task_state(shard_AsyncFuncCallState_t self, shard_ObjectInstance_t* out_value);
	SHARD_API shard_VirtualMachine_t shard_AsyncFuncCallState_get_vm(shard_AsyncFuncCallState_t self);
	SHARD_API int shard_AsyncFuncCallState_is_finished(shard_AsyncFuncCallState_t self);
	SHARD_API shard_status_t shard_AsyncMutex_AsyncMutex_create(shard_AsyncMutex_t* out_handle);
	SHARD_API void shard_AsyncMutex_AsyncMutex_destroy(shard_AsyncMutex_t self);
	SHARD_API shard_status_t shard_AsyncMutex_lock(shard_AsyncMutex_t self);
	SHARD_API shard_status_t shard_AsyncMutex_operator_assign(shard_AsyncMutex_t self, shard_AsyncMutex_t AsyncMutex);
	SHARD_API int shard_AsyncMutex_try_lock(shard_AsyncMutex_t self);
	SHARD_API shard_status_t shard_AsyncMutex_unlock(shard_AsyncMutex_t self);
	SHARD_API shard_status_t shard_AsyncToken_AsyncToken_create(shard_AsyncToken_t* out_handle);
	SHARD_API shard_status_t shard_AsyncToken_AsyncToken_create_with_async_token_move(shard_AsyncToken_t other, shard_AsyncToken_t* out_handle);
	SHARD_API shard_status_t shard_AsyncToken_AsyncToken_create_with_virtual_machine_and_object_instance(shard_VirtualMachine_t vm, shard_ObjectInstance_t taskState, shard_AsyncToken_t* out_handle);
	SHARD_API void shard_AsyncToken_AsyncToken_destroy(shard_AsyncToken_t self);
	SHARD_API shard_status_t shard_AsyncToken_complete(shard_AsyncToken_t self);
	SHARD_API shard_status_t shard_AsyncToken_complete_with_boolean(shard_AsyncToken_t self, int value_);
	SHARD_API shard_status_t shard_AsyncToken_complete_with_integer(shard_AsyncToken_t self, int64_t value_);
	SHARD_API shard_status_t shard_AsyncToken_complete_with_text(shard_AsyncToken_t self, const wchar_t* value_);
	SHARD_API shard_status_t shard_AsyncToken_complete_with_value(shard_AsyncToken_t self, shard_ObjectInstance_t value_);
	SHARD_API shard_status_t shard_AsyncToken_fail_by_name(shard_AsyncToken_t self, const wchar_t* errorMessage);
	SHARD_API shard_status_t shard_AsyncToken_fail_value(shard_AsyncToken_t self, shard_ObjectInstance_t exception);
	SHARD_API shard_status_t shard_AsyncToken_get_task_state(shard_AsyncToken_t self, shard_ObjectInstance_t* out_value);
	SHARD_API int shard_AsyncToken_is_valid(shard_AsyncToken_t self);
	SHARD_API shard_status_t shard_AsyncToken_operator_assign_by_async_token(shard_AsyncToken_t self, shard_AsyncToken_t AsyncToken);
	SHARD_API shard_AsyncToken_t shard_AsyncToken_operator_assign_by_async_token_move(shard_AsyncToken_t self, shard_AsyncToken_t other);
	SHARD_API shard_status_t shard_DelegateRef_DelegateRef_create(shard_DelegateRef_t* out_handle);
	SHARD_API shard_status_t shard_DelegateRef_DelegateRef_create_with_delegate_ref_move(shard_DelegateRef_t other, shard_DelegateRef_t* out_handle);
	SHARD_API shard_status_t shard_DelegateRef_DelegateRef_create_with_virtual_machine_and_object_instance(shard_VirtualMachine_t vm, shard_ObjectInstance_t delegate, shard_DelegateRef_t* out_handle);
	SHARD_API void shard_DelegateRef_DelegateRef_destroy(shard_DelegateRef_t self);
	SHARD_API shard_status_t shard_DelegateRef_call_boolean(shard_DelegateRef_t self, const shard_ObjectInstance_t* args, size_t args_count, void** out_value);
	SHARD_API shard_status_t shard_DelegateRef_call_integer(shard_DelegateRef_t self, const shard_ObjectInstance_t* args, size_t args_count, void** out_value);
	SHARD_API shard_status_t shard_DelegateRef_get_instance(shard_DelegateRef_t self, shard_ObjectInstance_t* out_value);
	SHARD_API int shard_DelegateRef_is_valid(shard_DelegateRef_t self);
	SHARD_API shard_status_t shard_DelegateRef_operator_assign_by_delegate_ref(shard_DelegateRef_t self, shard_DelegateRef_t DelegateRef);
	SHARD_API shard_DelegateRef_t shard_DelegateRef_operator_assign_by_delegate_ref_move(shard_DelegateRef_t self, shard_DelegateRef_t other);
	SHARD_API shard_status_t shard_DelegateRef_operator_call(shard_DelegateRef_t self, const shard_ObjectInstance_t* args, size_t args_count, shard_ObjectInstance_t* out_value);
	SHARD_API shard_status_t shard_DelegateRef_operator_call_into(shard_DelegateRef_t self, shard_ObjectInstance_t destination, const shard_ObjectInstance_t* args, size_t args_count, shard_ObjectInstance_t* out_value);
	SHARD_API shard_status_t shard_EnumerableAdapter_EnumerableAdapter_create(shard_FuncCallState_t context, shard_ObjectInstance_t enumerable, shard_EnumerableAdapter_t* out_handle);
	SHARD_API void shard_EnumerableAdapter_EnumerableAdapter_destroy(shard_EnumerableAdapter_t self);
	SHARD_API shard_status_t shard_EnumerableAdapter_begin(shard_EnumerableAdapter_t self, shard_EnumerableAdapter_iterator_t* out_value);
	SHARD_API shard_status_t shard_EnumerableAdapter_end(shard_EnumerableAdapter_t self, shard_EnumerableAdapter_iterator_t* out_value);
	SHARD_API shard_status_t shard_EnumerableAdapter_iterator_iterator_create(shard_EnumerableAdapter_iterator_t* out_handle);
	SHARD_API void shard_EnumerableAdapter_iterator_iterator_destroy(shard_EnumerableAdapter_iterator_t self);
	SHARD_API int shard_EnumerableAdapter_iterator_operator_equal(shard_EnumerableAdapter_iterator_t self, shard_EnumerableAdapter_iterator_t other);
	SHARD_API shard_EnumerableAdapter_iterator_t shard_EnumerableAdapter_iterator_operator_increment(shard_EnumerableAdapter_iterator_t self);
	SHARD_API shard_status_t shard_EnumerableAdapter_iterator_operator_mul(shard_EnumerableAdapter_iterator_t self, shard_ObjectInstance_t* out_value);
	SHARD_API int shard_EnumerableAdapter_iterator_operator_not_equal(shard_EnumerableAdapter_iterator_t self, shard_EnumerableAdapter_iterator_t other);
	SHARD_API shard_status_t shard_EnumerableAdapter_operator_assign(shard_EnumerableAdapter_t self, shard_EnumerableAdapter_t EnumerableAdapter);
	SHARD_API shard_status_t shard_FuncCallState_FuncCallState_create(shard_VirtualMachine_t vm, shard_CallStackFrame_t frame, shard_MethodSymbol_t method, shard_FuncCallState_t* out_handle);
	SHARD_API void shard_FuncCallState_FuncCallState_destroy(shard_FuncCallState_t self);
	SHARD_API shard_status_t shard_FuncCallState_allocate_array(shard_FuncCallState_t self, shard_StructSymbol_t elementType, int64_t length, shard_ObjectInstance_t* out_value);
	SHARD_API shard_status_t shard_FuncCallState_allocate_byte_array(shard_FuncCallState_t self, int64_t length, shard_ObjectInstance_t* out_value);
	SHARD_API shard_status_t shard_FuncCallState_await(shard_FuncCallState_t self, shard_ObjectInstance_t task, shard_ObjectInstance_t* out_value);
	SHARD_API shard_status_t shard_FuncCallState_borrow_argument(shard_FuncCallState_t self, size_t index, void** out_value);
	SHARD_API shard_status_t shard_FuncCallState_complete(shard_FuncCallState_t self, shard_ObjectInstance_t task);
	SHARD_API shard_status_t shard_FuncCallState_complete_by_overload_with_value(shard_FuncCallState_t self, shard_ObjectInstance_t task, shard_ObjectInstance_t result_);
	SHARD_API shard_status_t shard_FuncCallState_fail(shard_FuncCallState_t self, shard_ObjectInstance_t task, shard_ObjectInstance_t exception);
	SHARD_API shard_status_t shard_FuncCallState_get_argument(shard_FuncCallState_t self, size_t index, shard_ObjectInstance_t* out_value);
	SHARD_API size_t shard_FuncCallState_get_argument_count(shard_FuncCallState_t self);
	SHARD_API int shard_FuncCallState_get_boolean_argument(shard_FuncCallState_t self, size_t index);
	SHARD_API wchar_t shard_FuncCallState_get_char_argument(shard_FuncCallState_t self, size_t index);
	SHARD_API double shard_FuncCallState_get_float_argument(shard_FuncCallState_t self, size_t index);
	SHARD_API shard_CallStackFrame_t shard_FuncCallState_get_frame(shard_FuncCallState_t self);
	SHARD_API int64_t shard_FuncCallState_get_integer_argument(shard_FuncCallState_t self, size_t index);
	SHARD_API uintptr_t shard_FuncCallState_get_nint_argument(shard_FuncCallState_t self, size_t index);
	SHARD_API shard_status_t shard_FuncCallState_get_nullable_argument(shard_FuncCallState_t self, size_t index, shard_ObjectInstance_t* out_value);
	SHARD_API int shard_FuncCallState_get_nullable_has_value(shard_FuncCallState_t self, size_t index);
	SHARD_API shard_status_t shard_FuncCallState_get_property(shard_FuncCallState_t self, shard_ObjectInstance_t obj, shard_PropertySymbol_t property, shard_InvokeResult_t* out_value);
	SHARD_API shard_status_t shard_FuncCallState_get_return_destination(shard_FuncCallState_t self, shard_ObjectInstance_t* out_value);
	SHARD_API shard_status_t shard_FuncCallState_get_return_value(shard_FuncCallState_t self, shard_ObjectInstance_t* out_value);
	SHARD_API shard_status_t shard_FuncCallState_get_string_argument(shard_FuncCallState_t self, size_t index, wchar_t* buffer, size_t buffer_len, size_t* out_len);
	SHARD_API shard_VirtualMachine_t shard_FuncCallState_get_vm(shard_FuncCallState_t self);
	SHARD_API shard_status_t shard_FuncCallState_heaped(shard_FuncCallState_t self, shard_ObjectInstance_t value_, void** out_value);
	SHARD_API shard_status_t shard_FuncCallState_invoke_native(shard_FuncCallState_t self, shard_func_handler_t handler, const shard_ObjectInstance_t* args, size_t args_count, shard_ObjectInstance_t* out_value);
	SHARD_API int shard_FuncCallState_is_nullable_argument(shard_FuncCallState_t self, size_t index);
	SHARD_API int shard_FuncCallState_is_task_completed(shard_FuncCallState_t self, shard_ObjectInstance_t task);
	SHARD_API shard_status_t shard_FuncCallState_launch_async(shard_FuncCallState_t self, shard_MethodSymbol_t method, const shard_ObjectInstance_t* args, size_t args_count, shard_ObjectInstance_t* out_value);
	SHARD_API shard_status_t shard_FuncCallState_new_object(shard_FuncCallState_t self, shard_StructSymbol_t type, shard_InvokeResult_t* out_value);
	SHARD_API shard_status_t shard_FuncCallState_new_object_by_constructor(shard_FuncCallState_t self, shard_StructSymbol_t type, shard_ConstructorSymbol_t ctor, const shard_ObjectInstance_t* args, size_t args_count, shard_InvokeResult_t* out_value);
	SHARD_API shard_status_t shard_FuncCallState_propagate(shard_FuncCallState_t self, shard_ObjectInstance_t exception);
	SHARD_API shard_status_t shard_FuncCallState_set_property(shard_FuncCallState_t self, shard_ObjectInstance_t obj, shard_PropertySymbol_t property, shard_ObjectInstance_t value_, shard_InvokeResult_t* out_value);
	SHARD_API shard_status_t shard_FuncCallState_set_return(shard_FuncCallState_t self, shard_ObjectInstance_t value_);
	SHARD_API shard_status_t shard_FuncCallState_set_return_boolean(shard_FuncCallState_t self, int value_);
	SHARD_API shard_status_t shard_FuncCallState_set_return_byte(shard_FuncCallState_t self, uint8_t value_);
	SHARD_API shard_status_t shard_FuncCallState_set_return_char(shard_FuncCallState_t self, wchar_t value_);
	SHARD_API shard_status_t shard_FuncCallState_set_return_empty_nullable(shard_FuncCallState_t self);
	SHARD_API shard_status_t shard_FuncCallState_set_return_float(shard_FuncCallState_t self, double value_);
	SHARD_API shard_status_t shard_FuncCallState_set_return_integer(shard_FuncCallState_t self, int64_t value_);
	SHARD_API shard_status_t shard_FuncCallState_set_return_nint(shard_FuncCallState_t self, uintptr_t value_);
	SHARD_API shard_status_t shard_FuncCallState_set_return_nullable_boolean(shard_FuncCallState_t self, int hasValue, int value_);
	SHARD_API shard_status_t shard_FuncCallState_set_return_nullable_byte(shard_FuncCallState_t self, int hasValue, uint8_t value_);
	SHARD_API shard_status_t shard_FuncCallState_set_return_nullable_char(shard_FuncCallState_t self, int hasValue, wchar_t value_);
	SHARD_API shard_status_t shard_FuncCallState_set_return_nullable_float(shard_FuncCallState_t self, int hasValue, double value_);
	SHARD_API shard_status_t shard_FuncCallState_set_return_nullable_integer(shard_FuncCallState_t self, int hasValue, int64_t value_);
	SHARD_API shard_status_t shard_FuncCallState_set_return_nullable_nint(shard_FuncCallState_t self, int hasValue, uintptr_t value_);
	SHARD_API shard_status_t shard_FuncCallState_set_return_nullable_reference(shard_FuncCallState_t self, int hasValue, shard_ObjectInstance_t value_);
	SHARD_API shard_status_t shard_FuncCallState_set_return_nullable_string(shard_FuncCallState_t self, int hasValue, const wchar_t* value_);
	SHARD_API shard_status_t shard_FuncCallState_set_return_string(shard_FuncCallState_t self, const wchar_t* value_);
	SHARD_API shard_status_t shard_FuncCallState_throw_argument_null(shard_FuncCallState_t self, const wchar_t* message);
	SHARD_API shard_status_t shard_FuncCallState_throw_argument_out_of_range(shard_FuncCallState_t self, const wchar_t* message);
	SHARD_API shard_status_t shard_FuncCallState_throw_runtime(shard_FuncCallState_t self, const wchar_t* message);
	SHARD_API shard_status_t shard_FuncCallState_try_invoke_boolean(shard_FuncCallState_t self, shard_MethodSymbol_t method, const shard_ObjectInstance_t* args, size_t args_count, shard_ObjectInstance_t outException, void** out_value);
	SHARD_API shard_status_t shard_FuncCallState_try_invoke_integer(shard_FuncCallState_t self, shard_MethodSymbol_t method, const shard_ObjectInstance_t* args, size_t args_count, shard_ObjectInstance_t outException, void** out_value);
	SHARD_API shard_status_t shard_FuncCallState_try_invoke_into(shard_FuncCallState_t self, shard_MethodSymbol_t method, const shard_ObjectInstance_t* args, size_t args_count, shard_ObjectInstance_t destination, shard_InvokeResult_t* out_value);
	SHARD_API shard_status_t shard_FuncCallState_try_invoke_method(shard_FuncCallState_t self, shard_MethodSymbol_t method, const shard_ObjectInstance_t* args, size_t args_count, shard_InvokeResult_t* out_value);
	SHARD_API shard_status_t shard_FuncCallState_wrap_delegate(shard_FuncCallState_t self, shard_ObjectInstance_t delegate, shard_DelegateRef_t* out_value);
	SHARD_API shard_status_t shard_InvokeResult_InvokeResult_create(shard_ObjectInstance_t value_, shard_ObjectInstance_t exception, shard_InvokeResult_t* out_handle);
	SHARD_API void shard_InvokeResult_InvokeResult_destroy(shard_InvokeResult_t self);
	SHARD_API shard_status_t shard_InvokeResult_get_exception(shard_InvokeResult_t self, shard_ObjectInstance_t* out_value);
	SHARD_API shard_status_t shard_InvokeResult_get_value(shard_InvokeResult_t self, shard_ObjectInstance_t* out_value);
	SHARD_API int shard_InvokeResult_is_ok(shard_InvokeResult_t self);
	SHARD_API int shard_InvokeResult_operator_to_bool(shard_InvokeResult_t self);
	SHARD_API shard_status_t shard_InvokeScratch_InvokeScratch_create(shard_InvokeScratch_t* out_handle);
	SHARD_API void shard_InvokeScratch_InvokeScratch_destroy(shard_InvokeScratch_t self);
	SHARD_API shard_status_t shard_InvokeScratch_operator_assign(shard_InvokeScratch_t self, shard_InvokeScratch_t InvokeScratch);
	SHARD_API unsigned char* shard_InvokeScratch_payload(shard_InvokeScratch_t self);
	SHARD_API shard_status_t shard_RecursiveAsyncMutex_RecursiveAsyncMutex_create(shard_RecursiveAsyncMutex_t* out_handle);
	SHARD_API void shard_RecursiveAsyncMutex_RecursiveAsyncMutex_destroy(shard_RecursiveAsyncMutex_t self);
	SHARD_API shard_status_t shard_RecursiveAsyncMutex_lock(shard_RecursiveAsyncMutex_t self);
	SHARD_API shard_status_t shard_RecursiveAsyncMutex_operator_assign(shard_RecursiveAsyncMutex_t self, shard_RecursiveAsyncMutex_t RecursiveAsyncMutex);
	SHARD_API int shard_RecursiveAsyncMutex_try_lock(shard_RecursiveAsyncMutex_t self);
	SHARD_API shard_status_t shard_RecursiveAsyncMutex_unlock(shard_RecursiveAsyncMutex_t self);
	SHARD_API int shard_SinkRank(int value);
	SHARD_API int shard_detail_unwrap_arg(shard_ObjectInstance_t value_, bool* bool_);
	SHARD_API wchar_t* shard_detail_unwrap_string(shard_ObjectInstance_t instance);

	// ========================================================================
	// Symbols back out of their builders
	// ========================================================================
	SHARD_API shard_AccessorSymbol_t shard_SymbolBuilder_AccessorSymbol_get_symbol(shard_SymbolBuilder_AccessorSymbol_t self);
	SHARD_API shard_ConstructorSymbol_t shard_SymbolBuilder_ConstructorSymbol_get_symbol(shard_SymbolBuilder_ConstructorSymbol_t self);
	SHARD_API shard_DelegateTypeSymbol_t shard_SymbolBuilder_DelegateTypeSymbol_get_symbol(shard_SymbolBuilder_DelegateTypeSymbol_t self);
	SHARD_API shard_EnumSymbol_t shard_SymbolBuilder_EnumSymbol_get_symbol(shard_SymbolBuilder_EnumSymbol_t self);
	SHARD_API shard_FieldSymbol_t shard_SymbolBuilder_FieldSymbol_get_symbol(shard_SymbolBuilder_FieldSymbol_t self);
	SHARD_API shard_IndexatorSymbol_t shard_SymbolBuilder_IndexatorSymbol_get_symbol(shard_SymbolBuilder_IndexatorSymbol_t self);
	SHARD_API shard_InterfaceSymbol_t shard_SymbolBuilder_InterfaceSymbol_get_symbol(shard_SymbolBuilder_InterfaceSymbol_t self);
	SHARD_API shard_MethodSymbol_t shard_SymbolBuilder_MethodSymbol_get_symbol(shard_SymbolBuilder_MethodSymbol_t self);
	SHARD_API shard_NamespaceSymbol_t shard_SymbolBuilder_NamespaceSymbol_get_symbol(shard_SymbolBuilder_NamespaceSymbol_t self);
	SHARD_API shard_OperatorSymbol_t shard_SymbolBuilder_OperatorSymbol_get_symbol(shard_SymbolBuilder_OperatorSymbol_t self);
	SHARD_API shard_PropertySymbol_t shard_SymbolBuilder_PropertySymbol_get_symbol(shard_SymbolBuilder_PropertySymbol_t self);
	SHARD_API shard_StructSymbol_t shard_SymbolBuilder_StructSymbol_get_symbol(shard_SymbolBuilder_StructSymbol_t self);
	SHARD_API shard_TypeParameterSymbol_t shard_SymbolBuilder_TypeParameterSymbol_get_symbol(shard_SymbolBuilder_TypeParameterSymbol_t self);

	// ========================================================================
	// Embedder conveniences
	// ========================================================================
	// Every entry point below wraps a C++ shape that has no C spelling: an owning
	// return would have to be unboxed by the caller, std::span carries no size and
	// no indexer, a std::wstring result has no accessor pair, and add_libraries
	// takes a C++ vector. Declared here so they survive regeneration.
	SHARD_API shard_status_t shard_DiagnosticsContext_get_count(shard_DiagnosticsContext_t self, size_t* out_count);
	SHARD_API shard_status_t shard_DiagnosticsContext_get_diagnostic_at(shard_DiagnosticsContext_t self, size_t index, shard_Diagnostic_t* out_value);
	SHARD_API shard_status_t shard_VirtualMachine_get_unhandled_message_w(shard_VirtualMachine_t self, wchar_t* buffer, size_t buffer_len, size_t* out_len);
	SHARD_API shard_status_t shard_CompilationContext_add_libraries_w(shard_CompilationContext_t self, const wchar_t* const* paths, size_t count);

	// ========================================================================
	// Value cleanup for boxed non-record and string results
	// ========================================================================
	SHARD_API void shard_free_string(char* value);
	SHARD_API void shard_free_wstring(wchar_t* value);
	SHARD_API void shard_dispose_gmt_detail_destructor_info(void* value);
	SHARD_API void shard_dispose_gmt_vector_syntaxtoken_const_iterator(void* value);
	SHARD_API void shard_dispose_gmt_vector_syntaxtoken_iterator(void* value);
	SHARD_API void shard_dispose_rs_stringintern_stringreference(void* value);
	SHARD_API void shard_dispose_shard_borrowed_shard_objectinstance(void* value);
	SHARD_API void shard_dispose_shard_heaped_shard_objectinstance(void* value);
	SHARD_API void shard_dispose_std_optional_bool(void* value);
	SHARD_API void shard_dispose_std_optional_long_long(void* value);
	SHARD_API void shard_dispose_std_optional_shard_placementverdict(void* value);
	SHARD_API void shard_dispose_std_optional_shard_semver_semanticversion(void* value);
	SHARD_API void shard_dispose_std_optional_shard_semver_versionexpression(void* value);
	SHARD_API void shard_dispose_std_optional_unsigned_int(void* value);
	SHARD_API void shard_dispose_std_optional_unsigned_short(void* value);
	SHARD_API void shard_dispose_std_span_const_shard_diagnostic(void* value);
	SHARD_API void shard_dispose_std_span_const_shard_syntaxtoken(void* value);
	SHARD_API void shard_ApplicationDomain_delete(shard_ApplicationDomain_t value);

#ifdef __cplusplus
}
#endif
