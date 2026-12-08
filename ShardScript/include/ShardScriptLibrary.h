#pragma once

// ============================================================================
// ShardScript flat C API - C dialect
// ============================================================================
// Generated subset of the flat C API: the surface a native library needs,
// plus the entry point definitions. Same symbols and same ABI as
// ShardScriptExtern.h, which this file is a filtered
// view of - never a second implementation.
//
// Include one of the two, never both: they declare the same typedefs, and an
// enum definition cannot be repeated in one translation unit.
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


	// ========================================================================
	// Opaque handles
	// ========================================================================
	typedef struct gmt_Arena* gmt_Arena_t;
	typedef struct gmt_SharedLibrary* gmt_SharedLibrary_t;
	typedef struct shard_SyntaxNode* shard_SyntaxNode_t;
	typedef struct shard_ExpressionSyntax* shard_ExpressionSyntax_t;
	typedef struct shard_SyntaxTree* shard_SyntaxTree_t;
	typedef struct shard_DiagnosticsContext* shard_DiagnosticsContext_t;
	typedef struct shard_SyntaxSymbol* shard_SyntaxSymbol_t;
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
	typedef struct shard_FrameLayout* shard_FrameLayout_t;
	typedef struct shard_SinkSummary* shard_SinkSummary_t;
	typedef struct shard_TypeShapeCache* shard_TypeShapeCache_t;
	typedef struct shard_PragmaticModel* shard_PragmaticModel_t;
	typedef struct shard_VirtualProgramImage* shard_VirtualProgramImage_t;
	typedef struct shard_ObjectInstance* shard_ObjectInstance_t;
	typedef struct shard_FrameEntryView* shard_FrameEntryView_t;
	typedef struct shard_FrameBlockPool* shard_FrameBlockPool_t;
	typedef struct shard_CallStackFrame* shard_CallStackFrame_t;
	typedef struct shard_ExceptionHandlerRecord* shard_ExceptionHandlerRecord_t;
	typedef struct shard_EventLoop* shard_EventLoop_t;
	typedef struct shard_NativeAsyncResource* shard_NativeAsyncResource_t;
	typedef struct shard_TaskRuntime* shard_TaskRuntime_t;
	typedef struct shard_AsyncRuntime* shard_AsyncRuntime_t;
	typedef struct shard_GarbageCollector* shard_GarbageCollector_t;
	typedef struct shard_PrimitiveShapes* shard_PrimitiveShapes_t;
	typedef struct shard_DelegateTypeSymbol* shard_DelegateTypeSymbol_t;
	typedef struct shard_VirtualMachine* shard_VirtualMachine_t;
	typedef struct shard_ApplicationDomain* shard_ApplicationDomain_t;
	typedef struct shard_SourceProvider* shard_SourceProvider_t;
	typedef struct shard_CompilationContext* shard_CompilationContext_t;
	typedef struct shard_ShardLibDependencyInfo* shard_ShardLibDependencyInfo_t;
	typedef struct shard_ShardLibMetadata* shard_ShardLibMetadata_t;
	typedef struct shard_EnumSymbol* shard_EnumSymbol_t;
	typedef struct shard_ParameterSymbol* shard_ParameterSymbol_t;
	typedef struct shard_VariableSymbol* shard_VariableSymbol_t;
	typedef struct shard_LiteralSymbol* shard_LiteralSymbol_t;
	typedef struct shard_AccessorSymbol* shard_AccessorSymbol_t;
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
	SHARD_API wchar_t* gmt_ansi_to_wide(const char* narrow);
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
	SHARD_API shard_status_t shard_ShardLibDependencyInfo_ShardLibDependencyInfo_create(shard_ShardLibDependencyInfo_t* out_handle);
	SHARD_API void shard_ShardLibDependencyInfo_ShardLibDependencyInfo_destroy(shard_ShardLibDependencyInfo_t self);
	SHARD_API shard_status_t shard_ShardLibMetadata_ShardLibMetadata_create(shard_ShardLibMetadata_t* out_handle);
	SHARD_API void shard_ShardLibMetadata_ShardLibMetadata_destroy(shard_ShardLibMetadata_t self);

	// ========================================================================
	// parsing
	// ========================================================================
	SHARD_API void* shard_semver_parse_version(const void* text);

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
	SHARD_API shard_status_t shard_ConstructorSymbol_ConstructorSymbol_create(shard_SyntaxSymbol_t parent, shard_ConstructorSymbol_t* out_handle);
	SHARD_API void shard_ConstructorSymbol_ConstructorSymbol_destroy(shard_ConstructorSymbol_t self);
	SHARD_API shard_status_t shard_ConstructorSymbol_operator_assign_by_constructor_symbol(shard_ConstructorSymbol_t self, shard_ConstructorSymbol_t other);
	SHARD_API shard_status_t shard_ConstructorSymbol_operator_assign_by_constructor_symbol_move(shard_ConstructorSymbol_t self, shard_ConstructorSymbol_t other);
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
	SHARD_API shard_status_t shard_LiteralSymbol_LiteralSymbol_create(shard_TokenType_t literal_type, shard_SyntaxSymbol_t parent, shard_LiteralSymbol_t* out_handle);
	SHARD_API void shard_LiteralSymbol_LiteralSymbol_destroy(shard_LiteralSymbol_t self);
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
	SHARD_API shard_status_t shard_StructSymbol_StructSymbol_create_by_name(const wchar_t* name, shard_SyntaxKind_t kind, shard_SyntaxSymbol_t parent, shard_StructSymbol_t* out_handle);
	SHARD_API shard_status_t shard_StructSymbol_StructSymbol_create_by_reference(const void* name, shard_SyntaxKind_t kind, shard_SyntaxSymbol_t parent, shard_StructSymbol_t* out_handle);
	SHARD_API void shard_StructSymbol_StructSymbol_destroy(shard_StructSymbol_t self);
	SHARD_API int shard_StructSymbol_is_type(shard_StructSymbol_t self);
	SHARD_API shard_status_t shard_StructSymbol_on_symbol_declared(shard_StructSymbol_t self, shard_SyntaxSymbol_t symbol);
	SHARD_API shard_status_t shard_StructSymbol_operator_assign_by_struct_symbol(shard_StructSymbol_t self, shard_StructSymbol_t other);
	SHARD_API shard_status_t shard_StructSymbol_operator_assign_by_struct_symbol_move(shard_StructSymbol_t self, shard_StructSymbol_t other);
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
	SHARD_API shard_status_t shard_TypeShape_SlotInfo_SlotInfo_create(shard_TypeShape_SlotInfo_t* out_handle);
	SHARD_API void shard_TypeShape_SlotInfo_SlotInfo_destroy(shard_TypeShape_SlotInfo_t self);
	SHARD_API shard_status_t shard_TypeShape_TypeShape_create(shard_StructSymbol_t baseType, const shard_StructSymbol_t* genericArguments, size_t genericArguments_count, shard_TypeShape_t* out_handle);
	SHARD_API void shard_TypeShape_TypeShape_destroy(shard_TypeShape_t self);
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
	SHARD_API shard_status_t shard_EventLoop_EventLoop_create(shard_EventLoop_t* out_handle);
	SHARD_API void shard_EventLoop_EventLoop_destroy(shard_EventLoop_t self);
	SHARD_API void* shard_EventLoop_get_native_loop(shard_EventLoop_t self);
	SHARD_API int shard_EventLoop_is_alive(shard_EventLoop_t self);
	SHARD_API shard_status_t shard_EventLoop_operator_assign(shard_EventLoop_t self, shard_EventLoop_t EventLoop);
	SHARD_API int shard_EventLoop_run_once(shard_EventLoop_t self, int block_);
	SHARD_API shard_status_t shard_EventLoop_schedule_timer(shard_EventLoop_t self, uint64_t milliseconds, void* callback, void* context, void* cancel);
	SHARD_API shard_status_t shard_EventLoop_stop(shard_EventLoop_t self);
	SHARD_API shard_status_t shard_GarbageCollector_GarbageCollector_create(shard_SemanticModel_t model, shard_PragmaticModel_t pragmatic, shard_GarbageCollector_t* out_handle);
	SHARD_API void shard_GarbageCollector_GarbageCollector_destroy(shard_GarbageCollector_t self);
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
	// Library metadata
	// ========================================================================
	// Layout-identical mirrors of shard::ShardLibDependencyInfo and
	// shard::ShardLibMetadata. Both are aggregates of pointers plus a size and
	// carry no vtable, so this C spelling has the same size, alignment and member
	// order as the C++ type it stands for.
	typedef struct shard_lib_dependency_info
	{
		const wchar_t* Name;
		const wchar_t* VersionExpression;
	} shard_lib_dependency_info_t;

	typedef struct shard_lib_metadata
	{
		const wchar_t* Name;
		const wchar_t* Description;
		const wchar_t* Version;
		const shard_lib_dependency_info_t* Dependencies;
		size_t DependenciesLength;
	} shard_lib_metadata_t;

	// ========================================================================
	// Library entry point definitions
	// ========================================================================
	// One DLL is one library and exports exactly these two symbols. They carry
	// the same names, the same arguments and the same ABI as the C++
	// SHARDLIB_GETMETADATA / SHARDLIB_ENTRYPOINT in shard/LibraryMetadata.hpp: a
	// reference parameter and a pointer parameter are the same call once
	// compiled, so the compiler cannot tell which language the library was
	// written in.
	//
	//   SHARDLIB_GETMETADATA
	//   {
	//       lib->Name = L"shard.mylib";
	//       lib->Description = L"My library for ShardScript";
	//       lib->Version = L"1.0.0";
	//
	//       static const shard_lib_dependency_info_t dependencies[] =
	//       {
	//           { L"shard.streams", L"^1.0.0" },
	//       };
	//
	//       lib->Dependencies = dependencies;
	//       lib->DependenciesLength = 1;
	//   }
	//
	//   SHARDLIB_ENTRYPOINT
	//   {
	//       register_mylib(context);
	//   }
	//
	// The strings must have static storage duration: only the pointers survive
	// the call.
	#ifndef SHARDLIB_GETMETADATA_FUNCNAME
	#define SHARDLIB_GETMETADATA_FUNCNAME ShardLib_GetMetadata
	#endif
	#ifndef SHARDLIB_ENTRYPOINT_FUNCNAME
	#define SHARDLIB_ENTRYPOINT_FUNCNAME ShardLib_EntryPoint
	#endif

	#ifdef __cplusplus
	#define SHARDLIB_EXTERN_C extern "C"
	#else
	#define SHARDLIB_EXTERN_C
	#endif

	#if defined(_WIN32) || defined(__CYGWIN__)
	#define SHARDLIB_EXPORT __declspec(dllexport)
	#elif defined(__GNUC__) || defined(__clang__)
	#define SHARDLIB_EXPORT __attribute__((visibility("default")))
	#else
	#define SHARDLIB_EXPORT
	#endif

	#ifndef SHARDLIB_GETMETADATA
	#define SHARDLIB_GETMETADATA SHARDLIB_EXTERN_C SHARDLIB_EXPORT void \
		SHARDLIB_GETMETADATA_FUNCNAME(shard_lib_metadata_t* lib)
	#endif

	#ifndef SHARDLIB_ENTRYPOINT
	#define SHARDLIB_ENTRYPOINT SHARDLIB_EXTERN_C SHARDLIB_EXPORT void \
		SHARDLIB_ENTRYPOINT_FUNCNAME(shard_CompilationContext_t context)
	#endif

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
