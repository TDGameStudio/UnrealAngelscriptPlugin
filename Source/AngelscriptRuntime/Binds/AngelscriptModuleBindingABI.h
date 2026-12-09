#pragma once

#include <cstddef>
#include <cstdint>
#include <new>
#include <type_traits>
#include <utility>

class UScriptStruct;

#ifndef AS_BINDING_EXPORT
#if defined(IS_MONOLITHIC) && IS_MONOLITHIC
#define AS_BINDING_EXPORT
#elif defined(_WIN32)
#define AS_BINDING_EXPORT __declspec(dllexport)
#else
#define AS_BINDING_EXPORT __attribute__((visibility("default")))
#endif
#endif

namespace AngelscriptBindingABI
{
	static constexpr uint32_t TableMagic = 0x41534D42u; // 'ASMB'
	static constexpr uint32_t AbiVersion = 2u;

	using FTypeErasedFuncPtr = void (*)();
	using FModuleBindingCallerFn = void (*)(FTypeErasedFuncPtr FunctionPtr, void** Parameters, void* ReturnValue);

	namespace ETableFlags
	{
		static constexpr uint32_t None = 0u;
		static constexpr uint32_t EditorOnly = 1u << 0;
	} // namespace ETableFlags

	namespace EStructFlags
	{
		static constexpr uint32_t None = 0u;
		static constexpr uint32_t StructPOD = 1u << 0;
		static constexpr uint32_t StructCopyable = 1u << 1;
		static constexpr uint32_t StructHasEquals = 1u << 2;
		static constexpr uint32_t StructHasHash = 1u << 3;
		static constexpr uint32_t StructIsUnrealStruct = 1u << 4;
		static constexpr uint32_t StructNoExport = 1u << 5;
	} // namespace EStructFlags

	namespace EFieldFlags
	{
		static constexpr uint32_t None = 0u;
		static constexpr uint32_t FieldReadOnly = 1u << 0;
		static constexpr uint32_t FieldDeprecated = 1u << 1;
		static constexpr uint32_t FieldProtected = 1u << 2;
		static constexpr uint32_t FieldPrivate = 1u << 3;
	} // namespace EFieldFlags

	namespace EFuncFlags
	{
		static constexpr uint32_t None = 0u;
		static constexpr uint32_t FuncIsStatic = 1u << 0;
		static constexpr uint32_t FuncConst = 1u << 1;
		static constexpr uint32_t FuncReturnByRef = 1u << 2;
		static constexpr uint32_t FuncNoDiscard = 1u << 3;
		static constexpr uint32_t FuncDeprecated = 1u << 4;
		static constexpr uint32_t FuncEditorOnly = 1u << 5;
		static constexpr uint32_t FuncIsUFunction = 1u << 6;
		static constexpr uint32_t FuncGeneratedAccessor = 1u << 7;
		static constexpr uint32_t FuncProtected = 1u << 8;
		static constexpr uint32_t FuncPrivate = 1u << 9;
		static constexpr uint32_t FuncIsConstructor = 1u << 10;
	} // namespace EFuncFlags

	// Self-contained ABI-compatible mirror of ASAutoCaller::RedirectFunctionCaller
	// (zero UE/Core headers required)
	namespace Detail
	{
		template <typename T>
		struct TReferenceToPtr
		{
			using Type = T;
		};

		template <typename T>
		struct TReferenceToPtr<T&>
		{
			using Type = T*;
		};

		template <typename T>
		struct TReferenceToPtr<T&&>
		{
			using Type = T*;
		};

		template <typename T>
		inline std::enable_if_t<std::is_reference_v<T>, std::remove_reference_t<T>*> GetAddressIfReference(T Value)
		{
			return const_cast<std::remove_reference_t<T>*>(&Value);
		}

		template <typename T>
		inline std::enable_if_t<!std::is_reference_v<T>, T&&> GetAddressIfReference(T&& Value)
		{
			return static_cast<T&&>(Value);
		}

		template <typename T>
		inline std::enable_if_t<std::is_pointer_v<T>, T> PassArgument(void** Slot)
		{
			return static_cast<T>(*Slot);
		}

		template <typename T>
		inline std::enable_if_t<!std::is_pointer_v<T>, std::remove_reference_t<T>&> PassArgument(void** Slot)
		{
			return *static_cast<std::remove_reference_t<T>*>(*Slot);
		}

#if defined(_MSC_VER)
#pragma warning(push)
#pragma warning(disable : 4191)
#endif

		template <typename ReturnType, typename... ParamTypes, std::size_t... Indices>
		inline void InvokeWithReturn(FTypeErasedFuncPtr FunctionPtr, void** Arguments, void* ReturnValue, std::index_sequence<Indices...>)
		{
			using FTargetFn = ReturnType (*)(ParamTypes...);
			FTargetFn Casted = reinterpret_cast<FTargetFn>(FunctionPtr);
			new (ReturnValue) typename TReferenceToPtr<ReturnType>::Type(GetAddressIfReference<ReturnType>(Casted(PassArgument<ParamTypes>(Arguments + Indices)...)));
		}

		template <typename... ParamTypes, std::size_t... Indices>
		inline void InvokeVoid(FTypeErasedFuncPtr FunctionPtr, void** Arguments, std::index_sequence<Indices...>)
		{
			using FTargetFn = void (*)(ParamTypes...);
			FTargetFn Casted = reinterpret_cast<FTargetFn>(FunctionPtr);
			Casted(PassArgument<ParamTypes>(Arguments + Indices)...);
		}

#if defined(_MSC_VER)
#pragma warning(pop)
#endif

		template <typename ReturnType, typename... ParamTypes>
		void DispatchCaller(FTypeErasedFuncPtr FunctionPtr, void** Arguments, void* ReturnValue)
		{
			if constexpr (std::is_void_v<ReturnType>)
			{
				(void)ReturnValue;
				InvokeVoid<ParamTypes...>(FunctionPtr, Arguments, std::index_sequence_for<ParamTypes...>{});
			}
			else
			{
				InvokeWithReturn<ReturnType, ParamTypes...>(FunctionPtr, Arguments, ReturnValue, std::index_sequence_for<ParamTypes...>{});
			}
		}
	} // namespace Detail

	template <typename ReturnType, typename... ParamTypes>
	constexpr FModuleBindingCallerFn MakeCaller(ReturnType (*)(ParamTypes...))
	{
		return &Detail::DispatchCaller<ReturnType, ParamTypes...>;
	}

	// Hot runtime struct operations (kept free of strings for TArray<T> / copy /
	// destruct cache locality)
	struct FStructRuntimeOps
	{
		uint32_t SizeBytes;
		uint32_t AlignBytes;
		uint32_t Flags;
		uint32_t Reserved;
		UScriptStruct* (*GetUnrealStruct)();
		void (*Construct)(void* Address);
		void (*CopyConstruct)(void* Address, const void* Source);
		void (*Destruct)(void* Address);
		void* (*Assign)(void* Destination, const void* Source);
		bool (*Equals)(const void* Left, const void* Right);
		uint32_t (*GetTypeHash)(const void* Address);
	};

	// Cold struct registration & Debugger metadata (zero pointers -> zero PE/ASLR
	// relocations)
	struct FStructBindMeta
	{
		uint32_t NameOffset;
		uint32_t AppClassFlags;
		uint32_t FieldOffset;
		uint32_t FieldCount;
	};

	// Zero-relocation addressable field descriptor (offsets into GStringPool)
	struct FFieldMeta
	{
		uint32_t DeclOffset;
		uint32_t OffsetBytes;
		uint32_t Flags;
	};

	// Zero-relocation function metadata paired 1:1 with GFuncPtrs[] and
	// GFuncCallers[]
	struct FFuncMeta
	{
		uint32_t SigOffset;
		uint32_t NameOffset;
		uint32_t Flags;
		uint16_t ParamCount;
		uint16_t Reserved;
	};

	// Zero-relocation global variable metadata paired 1:1 with GGlobalVarPtrs[]
	struct FGlobalVarMeta
	{
		uint32_t DeclOffset;
		uint32_t Flags;
	};

	// Sorted class/struct group slice (single Owner lookup at startup)
	struct FClassGroup
	{
		uint32_t OwnerNameOffset;
		uint32_t FieldOffset;
		uint32_t FieldCount;
		uint32_t FuncOffset;
		uint32_t FuncCount;
	};

	// Sorted global/namespace group slice (NamespaceOffset points to "" for root
	// global scope)
	struct FNamespaceGroup
	{
		uint32_t NamespaceOffset;
		uint32_t VarOffset;
		uint32_t VarCount;
		uint32_t FuncOffset;
		uint32_t FuncCount;
	};

	// Module root descriptor exported by AS_Binding_<Module>.gen.cpp
	struct FModuleBindingTable
	{
		uint32_t Magic;
		uint32_t Version;
		uint32_t TableSize;
		uint32_t TableFlags;
		uint32_t ModuleNameOffset;
		uint32_t StringPoolSize;
		const char* StringPool;

		const FStructRuntimeOps* StructOps;
		const FStructBindMeta* StructMeta;
		uint32_t StructCount;
		uint32_t ClassFieldCount;
		const FFieldMeta* ClassFields;

		const FTypeErasedFuncPtr* FuncPtrs;
		const FModuleBindingCallerFn* FuncCallers;
		const FFuncMeta* FuncMeta;
		uint32_t FuncCount;
		uint32_t GlobalVarCount;

		const void* const* GlobalVarPtrs;
		const FGlobalVarMeta* GlobalVarMeta;

		const FClassGroup* ClassGroups;
		uint32_t ClassGroupCount;
		uint32_t NamespaceGroupCount;
		const FNamespaceGroup* NamespaceGroups;
	};

	using FGetModuleBindingTableFn = const FModuleBindingTable* (*)();

	static_assert(sizeof(FStructBindMeta) == 16, "FStructBindMeta ABI size mismatch");
	static_assert(sizeof(FFieldMeta) == 12, "FFieldMeta ABI size mismatch");
	static_assert(sizeof(FFuncMeta) == 16, "FFuncMeta ABI size mismatch");
	static_assert(sizeof(FGlobalVarMeta) == 8, "FGlobalVarMeta ABI size mismatch");
	static_assert(sizeof(FClassGroup) == 20, "FClassGroup ABI size mismatch");
	static_assert(sizeof(FNamespaceGroup) == 20, "FNamespaceGroup ABI size mismatch");
} // namespace AngelscriptBindingABI

#ifdef ANGELSCRIPTRUNTIME_API
ANGELSCRIPTRUNTIME_API bool GAngelscriptHasLoadedModuleBindings();
ANGELSCRIPTRUNTIME_API bool GAngelscriptHasLoadedModuleBinding(const char* ModuleName);
ANGELSCRIPTRUNTIME_API void Angelscript_RegisterMonolithicModuleBindingTable(const AngelscriptBindingABI::FModuleBindingTable* Table);
ANGELSCRIPTRUNTIME_API void Angelscript_RegisterModuleBindingTableForTesting(const AngelscriptBindingABI::FModuleBindingTable* Table);
ANGELSCRIPTRUNTIME_API void Angelscript_UnregisterModuleBindingTableForTesting(const AngelscriptBindingABI::FModuleBindingTable* Table);
ANGELSCRIPTRUNTIME_API int32_t Angelscript_GetDiscoveredModuleBindingTableCount();
#if defined(IS_MONOLITHIC) && IS_MONOLITHIC
extern "C" void Angelscript_RegisterAllGeneratedMonolithicModuleBindings();
#endif
#endif
