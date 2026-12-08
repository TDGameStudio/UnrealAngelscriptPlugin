#include "CoreMinimal.h"
#include "Core/AngelscriptBinds.h"
#include "Core/AngelscriptEngine.h"
#include "Core/FunctionCallers.h"
#include "FunctionBinding/NativeBindingTableBridge.h"
#include "HAL/PlatformProcess.h"
#include "Misc/Paths.h"
#include "Modules/ModuleManager.h"

#include "StartAngelscriptHeaders.h"
#include "AngelscriptInclude.h"
#include "EndAngelscriptHeaders.h"

#if PLATFORM_WINDOWS
#include "Windows/AllowWindowsPlatformTypes.h"
#include <windows.h>
#include "Windows/HideWindowsPlatformTypes.h"
#endif

#if !UE_BUILD_SHIPPING

namespace AngelscriptNativeBindingTable_Private
{
	static bool IsValidTable(const FAngelscriptNativeModuleTable* Table)
	{
		if (Table == nullptr)
		{
			return false;
		}
		if (Table->Magic != ANGELSCRIPT_NATIVE_TABLE_MAGIC)
		{
			return false;
		}
		if (Table->AbiVersion != ANGELSCRIPT_NATIVE_TABLE_VERSION)
		{
			return false;
		}
		if (Table->StructSize != sizeof(FAngelscriptNativeModuleTable))
		{
			return false;
		}
		if ((Table->StructCount > 0 && Table->Structs == nullptr) || (Table->FuncCount > 0 && Table->Funcs == nullptr))
		{
			return false;
		}
		return Table->ModuleName != nullptr && Table->ModuleName[0] != '\0';
	}

	static const FAngelscriptNativeModuleTable* TryQueryModuleTable(void* DllHandle, const FName ModuleName)
	{
		if (DllHandle == nullptr || ModuleName.IsNone())
		{
			return nullptr;
		}
		const FString SymbolName = FString::Printf(TEXT("Angelscript_GetNativeBindingTable_%s"), *ModuleName.ToString());
		void* Sym = FPlatformProcess::GetDllExport(DllHandle, *SymbolName);
		if (Sym == nullptr)
		{
			return nullptr;
		}
		auto Getter = reinterpret_cast<FAngelscriptGetNativeBindingTableFn>(Sym);
		const FAngelscriptNativeModuleTable* Table = Getter();
		if (!IsValidTable(Table))
		{
			UE_LOG(Angelscript, Warning, TEXT("[NativeBindingTable] Ignoring invalid table exported by module '%s'."), *ModuleName.ToString());
			return nullptr;
		}
		return Table;
	}

	static TArray<const FAngelscriptNativeModuleTable*> DiscoverAllLoadedTables()
	{
		TArray<const FAngelscriptNativeModuleTable*> Result;
		TSet<FName> SeenModules;

		TArray<FModuleStatus> ModuleStatuses;
		FModuleManager::Get().QueryModules(ModuleStatuses);

#if PLATFORM_WINDOWS
		HMODULE MainExeHandle = ::GetModuleHandleW(nullptr);
#else
		void* MainExeHandle = nullptr;
#endif

		for (const FModuleStatus& Status : ModuleStatuses)
		{
			if (!Status.bIsLoaded)
			{
				continue;
			}
			const FName ModuleName(*Status.Name);
			if (SeenModules.Contains(ModuleName))
			{
				continue;
			}

			void* DllHandle = nullptr;
#if PLATFORM_WINDOWS
#if IS_MONOLITHIC
			DllHandle = static_cast<void*>(MainExeHandle);
#else
			if (!Status.FilePath.IsEmpty())
			{
				const FString CleanDllName = FPaths::GetCleanFilename(Status.FilePath);
				DllHandle = static_cast<void*>(::GetModuleHandleW(*CleanDllName));
			}
			if (DllHandle == nullptr)
			{
				DllHandle = static_cast<void*>(MainExeHandle);
			}
#endif
#endif

			if (const FAngelscriptNativeModuleTable* Table = TryQueryModuleTable(DllHandle, ModuleName))
			{
				SeenModules.Add(ModuleName);
				Result.Add(Table);
			}
		}

		// Also probe statically linked modules in standalone monolithic test binaries (e.g. AngelscriptBindTests.exe)
#if PLATFORM_WINDOWS
		if (MainExeHandle != nullptr)
		{
			static const FName StaticProbeModules[] = {
				FName(TEXT("AngelscriptRuntime")),
				FName(TEXT("Engine")),
				FName(TEXT("Core")),
			};
			for (const FName ProbeName : StaticProbeModules)
			{
				if (SeenModules.Contains(ProbeName))
				{
					continue;
				}
				if (const FAngelscriptNativeModuleTable* Table = TryQueryModuleTable(static_cast<void*>(MainExeHandle), ProbeName))
				{
					SeenModules.Add(ProbeName);
					Result.Add(Table);
				}
			}
		}
#endif

		return Result;
	}

	static void ApplyBoundFunctionTraits(FAngelscriptBoundFunction& BoundFn, uint32_t Flags)
	{
		if ((Flags & FAngelscriptNativeBindingTableFlags::FuncEditorOnly) != 0)
		{
			BoundFn.EditorOnly();
		}
		if ((Flags & FAngelscriptNativeBindingTableFlags::FuncNoDiscard) != 0)
		{
			BoundFn.NoDiscard();
		}
	}

	AS_FORCE_LINK const FAngelscriptBind Bind_AS_NativeBindingTable_Types(
		TEXT("NativeBindingTable.TypeDeclarations"),
		EAngelscriptBindPhase::TypeDeclarations,
		[](FAngelscriptBinds& Binds)
	{
		const TArray<const FAngelscriptNativeModuleTable*> Tables = DiscoverAllLoadedTables();
		for (const FAngelscriptNativeModuleTable* Table : Tables)
		{
			for (uint32_t i = 0; i < Table->StructCount; ++i)
			{
				const FAngelscriptNativeStructDesc& S = Table->Structs[i];
				if (S.Name == nullptr || S.Name[0] == '\0' || S.SizeBytes == 0)
				{
					continue;
				}
				FBindFlags Flags;
				Flags.bPOD = (S.Flags & FAngelscriptNativeBindingTableFlags::StructPOD) != 0;
				Binds.ValueClassForTarget(S.Name, static_cast<SIZE_T>(S.SizeBytes), Flags);
			}
		}
	});

	AS_FORCE_LINK const FAngelscriptBind Bind_AS_NativeBindingTable_Members(
		TEXT("NativeBindingTable.Finalization"),
		EAngelscriptBindPhase::Finalization,
		[](FAngelscriptBinds& Binds)
	{
		const double StartSeconds = FPlatformTime::Seconds();
		const TArray<const FAngelscriptNativeModuleTable*> Tables = DiscoverAllLoadedTables();
		if (Tables.IsEmpty())
		{
			return;
		}
		const uint64 HostDefsBytesBefore = Binds.EstimateHostDefinitionsMemoryBytes();

		SIZE_T StaticDescriptorBytes = 0;
		for (const FAngelscriptNativeModuleTable* Table : Tables)
		{
			StaticDescriptorBytes += sizeof(FAngelscriptNativeModuleTable)
				+ static_cast<SIZE_T>(Table->StructCount) * sizeof(FAngelscriptNativeStructDesc)
				+ static_cast<SIZE_T>(Table->FuncCount) * sizeof(FAngelscriptNativeFuncDesc);
		}

		TSet<FString> ExistingMethodNames;
		TSet<FString> ExistingGlobalNames;
		Binds.BuildExistingHostMethodNameSet(ExistingMethodNames, &ExistingGlobalNames);

		int32 RegisteredStructs = 0;
		int32 RegisteredFuncs = 0;
		int32 SkippedMissingOwner = 0;
		int32 SkippedUnregisteredType = 0;
		int32 SkippedDuplicate = 0;

		for (const FAngelscriptNativeModuleTable* Table : Tables)
		{
			for (uint32_t i = 0; i < Table->StructCount; ++i)
			{
				const FAngelscriptNativeStructDesc& S = Table->Structs[i];
				if (S.Name == nullptr || S.Name[0] == '\0')
				{
					continue;
				}

				auto Type = Binds.ExistingClassForTarget(S.Name);
				if (S.Construct != nullptr)
				{
					Type.Constructor("void f()", S.Construct);
				}
				if (S.CopyConstruct != nullptr)
				{
					const FAnsiString CopySig = FAnsiString::Printf("void f(const %s& Other)", S.Name);
					Type.Constructor(*CopySig, S.CopyConstruct);
				}
				if (S.Destruct != nullptr && (S.Flags & FAngelscriptNativeBindingTableFlags::StructPOD) == 0)
				{
					Type.Destructor("void f()", S.Destruct);
				}
				if (S.Assign != nullptr)
				{
					const FAnsiString AssignSig = FAnsiString::Printf("%s& opAssign(const %s& Other)", S.Name, S.Name);
					Type.Method(*AssignSig, S.Assign);
				}

				// Bind fields purely by byte offset — zero C++ header required in AngelscriptRuntime!
				for (uint32_t f = 0; f < S.FieldCount; ++f)
				{
					const FAngelscriptNativeFieldDesc& Field = S.Fields[f];
					if (Field.AsDecl == nullptr || Field.AsDecl[0] == '\0')
					{
						continue;
					}
					Type.Property(Field.AsDecl, static_cast<size_t>(Field.OffsetBytes));
				}
				++RegisteredStructs;
			}

			auto SanitizeEngineDllSig = [](const char* Raw) -> FAnsiString
			{
				FAnsiString Out;
				for (const char* P = Raw; *P != '\0'; )
				{
					if (*P == '&')
					{
						Out.AppendChar('&');
						++P;
						const char* Q = P;
						while (*Q == ' ' || *Q == '\t') ++Q;
						if (FCStringAnsi::Strncmp(Q, "inout", 5) == 0 && (Q[5] == ' ' || Q[5] == '\t' || Q[5] == ',' || Q[5] == ')')) { P = Q + 5; continue; }
						if (FCStringAnsi::Strncmp(Q, "out", 3) == 0 && (Q[3] == ' ' || Q[3] == '\t' || Q[3] == ',' || Q[3] == ')')) { P = Q + 3; continue; }
						if (FCStringAnsi::Strncmp(Q, "in", 2) == 0 && (Q[2] == ' ' || Q[2] == '\t' || Q[2] == ',' || Q[2] == ')')) { P = Q + 2; continue; }
						continue;
					}
					Out.AppendChar(*P++);
				}
				return Out;
			};

			auto ExtractFuncName = [](const char* Sig) -> FString
			{
				const char* Open = FCStringAnsi::Strchr(Sig, '(');
				if (!Open) return FString();
				const char* End = Open;
				while (End > Sig && (End[-1] == ' ' || End[-1] == '\t')) --End;
				const char* Start = End;
				while (Start > Sig && (FCharAnsi::IsAlnum(Start[-1]) || Start[-1] == '_')) --Start;
				return FString(static_cast<int32>(End - Start), UTF8_TO_TCHAR(Start));
			};

			for (uint32_t i = 0; i < Table->FuncCount; ++i)
			{
				const FAngelscriptNativeFuncDesc& Fn = Table->Funcs[i];
				if (Fn.AsSignature == nullptr || Fn.AsSignature[0] == '\0' || Fn.Thunk == nullptr)
				{
					continue;
				}
				const FAnsiString CleanSig = SanitizeEngineDllSig(Fn.AsSignature);

				const bool bIsStatic = (Fn.Flags & FAngelscriptNativeBindingTableFlags::FuncStatic) != 0;
				const bool bHasOwner = (Fn.OwnerType != nullptr && Fn.OwnerType[0] != '\0');

				if (!bHasOwner)
				{
					const FString GlobalKey = FString::Printf(TEXT("::%s"), *ExtractFuncName(*CleanSig));
					if (ExistingGlobalNames.Contains(GlobalKey))
					{
						++SkippedDuplicate;
						continue;
					}
					FAngelscriptBoundFunction Bound = Binds.BindGlobalFunctionDirectForTarget(
						*CleanSig,
						asFUNCTION(GAngelscriptNativeBindingTableGenericThunk),
						asCALL_GENERIC,
						ASAutoCaller::FunctionCaller::Make(),
						const_cast<FAngelscriptNativeFuncDesc*>(&Fn));
					ApplyBoundFunctionTraits(Bound, Fn.Flags);
					++RegisteredFuncs;
				}
				else if (bIsStatic)
				{
					const FString GlobalKey = FString::Printf(TEXT("%s::%s"), UTF8_TO_TCHAR(Fn.OwnerType), *ExtractFuncName(*CleanSig));
					if (ExistingGlobalNames.Contains(GlobalKey))
					{
						++SkippedDuplicate;
						continue;
					}
					FAngelscriptBinds::FNamespace Ns(Binds, Fn.OwnerType);
					FAngelscriptBoundFunction Bound = Binds.BindGlobalFunctionDirectForTarget(
						*CleanSig,
						asFUNCTION(GAngelscriptNativeBindingTableGenericThunk),
						asCALL_GENERIC,
						ASAutoCaller::FunctionCaller::Make(),
						const_cast<FAngelscriptNativeFuncDesc*>(&Fn));
					ApplyBoundFunctionTraits(Bound, Fn.Flags);
					++RegisteredFuncs;
				}
				else
				{
					int32 Status = 0;
					FAngelscriptBoundFunction Bound = Binds.TryGenericMethodForOwner(
						Fn.OwnerType,
						*CleanSig,
						&GAngelscriptNativeBindingTableGenericThunk,
						const_cast<FAngelscriptNativeFuncDesc*>(&Fn),
						Status,
						&ExistingMethodNames);
					if (Status == 0)
					{
						ApplyBoundFunctionTraits(Bound, Fn.Flags);
						++RegisteredFuncs;
					}
					else if (Status == 1)
					{
						++SkippedMissingOwner;
					}
					else if (Status == 2)
					{
						++SkippedUnregisteredType;
					}
					else
					{
						++SkippedDuplicate;
					}
				}
			}
		}

		const double ElapsedMs = (FPlatformTime::Seconds() - StartSeconds) * 1000.0;
		const uint64 HostDefsBytesAfter = Binds.EstimateHostDefinitionsMemoryBytes();
		const uint64 DeltaHostDefsBytes = (HostDefsBytesAfter >= HostDefsBytesBefore)
			? (HostDefsBytesAfter - HostDefsBytesBefore)
			: 0ull;
		if (RegisteredStructs > 0 || RegisteredFuncs > 0 || SkippedMissingOwner > 0 || SkippedUnregisteredType > 0 || SkippedDuplicate > 0)
		{
			UE_LOG(Angelscript, Log,
				TEXT("[NativeBindingTable] tables=%d structs=%d funcs=%d skippedMissingOwner=%d skippedUnregisteredType=%d skippedDuplicate=%d elapsedMs=%.2f staticRdataKB=%.1f hostDefsDeltaMB=%.2f hostDefsTotalMB=%.2f bytesPerFunc=%llu"),
				Tables.Num(), RegisteredStructs, RegisteredFuncs,
				SkippedMissingOwner, SkippedUnregisteredType, SkippedDuplicate,
				ElapsedMs,
				static_cast<double>(StaticDescriptorBytes) / 1024.0,
				static_cast<double>(DeltaHostDefsBytes) / (1024.0 * 1024.0),
				static_cast<double>(HostDefsBytesAfter) / (1024.0 * 1024.0),
				RegisteredFuncs > 0 ? (DeltaHostDefsBytes / static_cast<uint64>(RegisteredFuncs)) : 0ull);
		}
	});
}

void GAngelscriptNativeBindingTableGenericThunk(asIScriptGeneric* Generic)
{
	if (Generic == nullptr)
	{
		return;
	}
	asIScriptFunction* Function = Generic->GetFunction();
	if (Function == nullptr)
	{
		return;
	}
	const FAngelscriptNativeFuncDesc* Desc = static_cast<const FAngelscriptNativeFuncDesc*>(Function->GetUserData());
	if (Desc == nullptr)
	{
		Desc = static_cast<const FAngelscriptNativeFuncDesc*>(Generic->GetAuxiliary());
	}
	if (Desc == nullptr || Desc->Thunk == nullptr)
	{
		return;
	}

	TArray<void*, TInlineAllocator<16>> ArgSlots;
	ArgSlots.Reserve(Desc->ArgCount);
	for (uint16_t i = 0; i < Desc->ArgCount; ++i)
	{
		ArgSlots.Add(Generic->GetAddressOfArg(i));
	}

	void* Self = (Desc->Flags & FAngelscriptNativeBindingTableFlags::FuncStatic) != 0
		? nullptr
		: Generic->GetObject();
	FAngelscriptNativeCallFrame Frame = {
		ArgSlots.GetData(),
		Desc->RetSize > 0 ? Generic->GetAddressOfReturnLocation() : nullptr,
		Self,
		Desc->ArgCount,
		Desc->RetSize,
		Desc->Flags
	};
	Desc->Thunk(Self, &Frame);
}

bool GAngelscriptHasLoadedEngineNativeBindingTables()
{
	const TArray<const FAngelscriptNativeModuleTable*> Tables = AngelscriptNativeBindingTable_Private::DiscoverAllLoadedTables();
	for (const FAngelscriptNativeModuleTable* Table : Tables)
	{
		if (Table != nullptr && Table->ModuleName != nullptr
			&& FCStringAnsi::Stricmp(Table->ModuleName, "AngelscriptRuntime") != 0
			&& (Table->FuncCount > 0 || Table->StructCount > 0))
		{
			return true;
		}
	}
	return false;
}

#endif // !UE_BUILD_SHIPPING

namespace UE::Angelscript::Private { int32 LinkRuntimeBind_Binds_Bind_NativeBindingTable() { return 1; } }
