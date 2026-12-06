#pragma once

#include <cstdint>

class asIScriptGeneric;

static constexpr uint32_t ANGELSCRIPT_NATIVE_TABLE_MAGIC = 0x41534E42u; // 'ASNB'
static constexpr uint32_t ANGELSCRIPT_NATIVE_TABLE_VERSION = 1u;

namespace FAngelscriptNativeBindingTableFlags
{
	// TableFlags
	static constexpr uint32_t TableNonShippingOnly = 1u << 0;
	static constexpr uint32_t TableEditorOnly = 1u << 1;

	// StructFlags
	static constexpr uint32_t StructPOD = 1u << 0;
	static constexpr uint32_t StructTriviallyCopyable = 1u << 1;
	static constexpr uint32_t StructUnexportedInDll = 1u << 2;

	// FieldFlags
	static constexpr uint32_t FieldReadOnly = 1u << 0;
	static constexpr uint32_t FieldDeprecated = 1u << 1;

	// FuncFlags
	static constexpr uint32_t FuncStatic = 1u << 0;
	static constexpr uint32_t FuncConst = 1u << 1;
	static constexpr uint32_t FuncReturnByRef = 1u << 2;
	static constexpr uint32_t FuncNoDiscard = 1u << 3;
	static constexpr uint32_t FuncDeprecated = 1u << 4;
	static constexpr uint32_t FuncUnexportedInDll = 1u << 5;
	static constexpr uint32_t FuncEditorOnly = 1u << 6;
	static constexpr uint32_t FuncNonShippingOnly = 1u << 7;
}

// 32-byte flat C ABI call frame shared by VM generic entry and AngelscriptLLVMJIT direct call lowering.
struct FAngelscriptNativeCallFrame
{
	void* const* ArgSlots;
	void* ReturnSlot;
	void* Self;
	uint16_t ArgCount;
	uint16_t RetSize;
	uint32_t Flags;
};

typedef void (*FAngelscriptNativeThunk)(void* Self, FAngelscriptNativeCallFrame* Frame);

struct FAngelscriptNativeFieldDesc
{
	const char* Name;
	const char* AsDecl;
	uint32_t OffsetBytes;
	uint32_t Flags;
};

struct FAngelscriptNativeStructDesc
{
	const char* Name;
	const char* DocComment;
	uint32_t SizeBytes;
	uint32_t AlignBytes;
	uint32_t Flags;
	uint32_t FieldCount;
	const FAngelscriptNativeFieldDesc* Fields;

	void (*Construct)(void* Addr);
	void (*CopyConstruct)(void* Addr, const void* Src);
	void (*Destruct)(void* Addr);
	void* (*Assign)(void* Dst, const void* Src);
};

struct FAngelscriptNativeFuncDesc
{
	const char* OwnerType;
	const char* Name;
	const char* AsSignature;
	const char* DocComment;
	FAngelscriptNativeThunk Thunk;
	uint16_t ArgCount;
	uint16_t RetSize;
	uint32_t Flags;
};

struct FAngelscriptNativeModuleTable
{
	uint32_t Magic;
	uint32_t AbiVersion;
	uint32_t StructSize;
	uint32_t TableFlags;
	const char* ModuleName;
	uint32_t StructCount;
	uint32_t FuncCount;
	const FAngelscriptNativeStructDesc* Structs;
	const FAngelscriptNativeFuncDesc* Funcs;
};

typedef const FAngelscriptNativeModuleTable* (*FAngelscriptGetNativeBindingTableFn)();

static_assert(sizeof(FAngelscriptNativeCallFrame) == 32, "FAngelscriptNativeCallFrame ABI size mismatch.");
static_assert(sizeof(FAngelscriptNativeFieldDesc) == 24, "FAngelscriptNativeFieldDesc ABI size mismatch.");
static_assert(sizeof(FAngelscriptNativeStructDesc) == 72, "FAngelscriptNativeStructDesc ABI size mismatch.");
static_assert(sizeof(FAngelscriptNativeFuncDesc) == 48, "FAngelscriptNativeFuncDesc ABI size mismatch.");
static_assert(sizeof(FAngelscriptNativeModuleTable) == 48, "FAngelscriptNativeModuleTable ABI size mismatch.");

#if !UE_BUILD_SHIPPING
ANGELSCRIPTRUNTIME_API void GAngelscriptNativeBindingTableGenericThunk(asIScriptGeneric* Generic);
ANGELSCRIPTRUNTIME_API bool GAngelscriptHasLoadedEngineNativeBindingTables();
#endif
