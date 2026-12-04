#include "StaticJIT/BytecodeJIT/AngelscriptBytecodeJIT.h"
#include "StaticJIT/AngelscriptStaticJITEntryPlan.h"
#if WITH_ANGELSCRIPT_UNITTESTS
#include "StaticJIT/AngelscriptStaticJITBytecodeAccessAudit.h"
#endif
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

#include "Cache/AngelscriptCacheService.h"
#include "Cache/AngelscriptCacheEnvironment.h"
#include "Cache/AngelscriptCacheEnvironmentProfile.h"
#include "Cache/AngelscriptCacheStableSymbolIdentity.h"
#include "frontend/Unreal/AngelscriptUnrealPreprocessor.h"
#include "StaticJIT/PrecompiledData.h"
#include "StaticJIT/AngelscriptJITBindingContext.h"
#include "StaticJIT/AngelscriptJITGeneration.h"
#include "StaticJIT/AngelscriptJITImmutableArtifactSet.h"
#include "StaticJIT/AngelscriptJITProviderRouter.h"
#include "StaticJIT/AngelscriptJITReferenceResolver.h"
#include "StaticJIT/AngelscriptStaticJITGenerator.h"
#include "StaticJIT/AngelscriptStaticJITGenerationProfile.h"
#include "StaticJIT/AngelscriptStaticJITGenerationSnapshot.h"
#include "StaticJIT/StaticJITHeader.h"

#include "StaticJIT/BytecodeJIT/AngelscriptBytecodes.h"
#include "AngelscriptEngine.h"

#include "StartAngelscriptHeaders.h"
//#include "as_datatype.h"
//#include "as_scriptfunction.h"
//#include "as_module.h"
//#include "as_scriptengine.h"
//#include "as_objecttype.h"
#include "as_datatype.h"
#include "as_scriptfunction.h"
#include "as_module.h"
#include "as_property.h"
#include "as_scriptengine.h"
#include "as_definitions.h"
#include "as_objecttype.h"
#include "EndAngelscriptHeaders.h"

namespace
{
	asCGlobalProperty* FindGlobalPropertyByStorage(const asCScriptEngine& Engine, void* Storage)
	{
		if (Storage == nullptr)
		{
			return nullptr;
		}
		if (asCGlobalProperty* const* PropPtr = Engine.varAddressMap.Find(Storage))
		{
			return *PropPtr;
		}
		for (const asCDefinitions* Set : Engine.GetRegisteredDefinitions())
		{
			if (Set == nullptr)
			{
				continue;
			}
			for (asCGlobalProperty* Candidate : Set->GetGlobals())
			{
				if (Candidate != nullptr
					&& (Candidate->GetAddressOfValue() == Storage
						|| &Candidate->storage == Storage
						|| Engine.FindBoundGlobalStorage(Candidate->GetStableKey()) == Storage))
				{
					return Candidate;
				}
			}
		}
		for (asUINT Idx = 0; Idx < Engine.registeredGlobalProps.GetLength(); ++Idx)
		{
			asCGlobalProperty* Candidate = Engine.registeredGlobalProps[Idx];
			if (Candidate != nullptr
				&& (Candidate->GetAddressOfValue() == Storage
					|| &Candidate->storage == Storage
					|| Engine.FindBoundGlobalStorage(Candidate->GetStableKey()) == Storage))
			{
				return Candidate;
			}
		}
		for (asUINT Idx = 0; Idx < Engine.globalProperties.GetLength(); ++Idx)
		{
			asCGlobalProperty* Candidate = Engine.globalProperties[Idx];
			if (Candidate != nullptr
				&& (Candidate->GetAddressOfValue() == Storage
					|| &Candidate->storage == Storage))
			{
				return Candidate;
			}
		}
		for (asUINT ModIdx = 0; ModIdx < Engine.scriptModules.GetLength(); ++ModIdx)
		{
			asCModule* Mod = Engine.scriptModules[ModIdx];
			if (Mod == nullptr)
			{
				continue;
			}
			for (asUINT GIdx = 0; GIdx < Mod->scriptGlobalsList.GetLength(); ++GIdx)
			{
				asCGlobalProperty* Candidate = Mod->scriptGlobalsList[GIdx];
				if (Candidate != nullptr
					&& (Candidate->GetAddressOfValue() == Storage
						|| &Candidate->storage == Storage))
				{
					return Candidate;
				}
			}
		}
		return nullptr;
	}
}

asCString GetScriptClassName(asITypeInfo* Type)
{
	asCString Str = Type->GetName();

	int32 SubTypeCount = Type->GetSubTypeCount();
	if (SubTypeCount != 0)
	{
		Str += "<";
		for (int32 i = 0; i < SubTypeCount; ++i)
		{
			if (i != 0)
				Str += ",";
			Str += Type->GetEngine()->GetTypeDeclaration(
				Type->GetSubTypeId(i));
		}
		Str += ">";
	}
	return Str;
}

bool FAngelscriptBytecodeJIT::CanGenerateParmsEntry(
	const asIScriptFunction* ScriptFunction)
{
	return CanGenerateAngelscriptStaticJITParmsEntry(
		static_cast<const asCScriptFunction*>(ScriptFunction));
}

#if AS_CAN_GENERATE_JIT
void FAngelscriptBytecodeJIT::CollectModuleFunctionsForGeneration(asIScriptModule* Module)
{
	asCModule* const ScriptModule = reinterpret_cast<asCModule*>(Module);
	if (ScriptModule == nullptr)
	{
		return;
	}

	asCScriptEngine* const ModuleEngine =
		reinterpret_cast<asCScriptEngine*>(ScriptModule->GetEngine());
	if (Engine == nullptr)
	{
		Engine = ModuleEngine;
	}
	else
	{
		check(Engine == ModuleEngine);
	}

	for (asUINT Index = 0; Index < ScriptModule->scriptFunctions.GetLength(); ++Index)
	{
		asCScriptFunction* const Function = ScriptModule->scriptFunctions[Index];
		if (Function != nullptr
			&& Function->funcType == asFUNC_SCRIPT
			&& Function->scriptData != nullptr)
		{
			FunctionsToGenerate.FindOrAdd(Function);
		}
	}
}

const FString STANDARD_HEADER =
TEXT("#include \"StaticJIT/StaticJITConfig.h\"\n")
#if UE_BUILD_DEBUG
TEXT("#if UE_BUILD_DEBUG\n")
#elif UE_BUILD_DEVELOPMENT
TEXT("#if UE_BUILD_DEVELOPMENT\n")
#elif UE_BUILD_TEST
TEXT("#if UE_BUILD_TEST\n")
#elif UE_BUILD_SHIPPING
TEXT("#if UE_BUILD_SHIPPING\n")
#endif
TEXT("#ifndef AS_SKIP_JITTED_CODE\n\n")
;

const FString STANDARD_INCLUDES =
TEXT("#include \"StaticJIT/StaticJITHeader.h\"\n")
;

const FString STANDARD_FOOTER =
TEXT("#endif\n")
TEXT("#endif\n")
;

// Provider module sources already have an explicit target-profile guard from
// FAngelscriptJITGeneration. Reusing STANDARD_HEADER here would freeze the
// Editor commandlet's own build configuration as a second, contradictory
// guard (for example UE_BUILD_DEVELOPMENT inside GameShipping output).
const FString PROVIDER_STANDARD_HEADER =
TEXT("#include \"StaticJIT/StaticJITConfig.h\"\n")
TEXT("#ifndef AS_SKIP_JITTED_CODE\n\n")
;

const FString PROVIDER_STANDARD_FOOTER =
TEXT("#endif\n")
;

// Hack because some of the properties in NoExportTypes.h
// are named differently from how they're named in the real C++ types. :sweeney:
static const TSet<FString> GTypesExcludedFromPropertyNativization =
{
	TEXT("/Script/CoreUObject.Matrix"),
};

FJITFile& FAngelscriptBytecodeJIT::GetFile(asIScriptModule* Module)
{
	if (!JITFiles.Contains(Module))
	{
		auto File = MakeShared<FJITFile>();
		if (Module != nullptr)
		{
			FString ModuleSymbol = GetUniqueModuleName(*File, Module);
			File->Filename = FString::Printf(TEXT("%s.as.jit.hpp"), *ModuleSymbol);
			File->JITPrefix = TEXT("AS_") + ModuleSymbol + TEXT("__");
			File->ModuleName = ANSI_TO_TCHAR(Module->GetName());
		}
		else
		{
			File->Filename = TEXT("__no_module__.as.jit.hpp");
			File->JITPrefix = TEXT("AS_NA__");
			File->ModuleName = TEXT("NO_MODULE");
		}

		JITFiles.Add(Module, File);
		return *File;
	}
	else
	{
		return *JITFiles[Module];
	}
}

FString FAngelscriptBytecodeJIT::GetUniqueFunctionName(FJITFile& File, asIScriptFunction* ScriptFunction, int32 EntryCount)
{
	FString BaseName;

	auto* ObjectType = ScriptFunction->GetObjectType();
	if (ObjectType != nullptr)
	{
		BaseName = TEXT("AS_");
		BaseName += ANSI_TO_TCHAR(ObjectType->GetName());
		BaseName += TEXT("__");
		BaseName += ANSI_TO_TCHAR(ScriptFunction->GetName());
	}
	else
	{
		BaseName = File.JITPrefix + ANSI_TO_TCHAR(ScriptFunction->GetName());
	}

	SanitizeSymbolName(BaseName);

	FString Name;
	int Num = 0;
	do
	{
		Name = BaseName;
		if (Num != 0)
			Name += FString::Printf(TEXT("__%d"), Num);
		Num++;
	} while (UsedUniqueNames.Contains(Name));


	UsedUniqueNames.Add(Name);
	return Name;
}

FString FAngelscriptBytecodeJIT::GetUniqueLabelName(FJITFile& File, asIScriptFunction* ScriptFunction, FStringView LabelSuffix)
{
	FString BaseName;

	auto* ObjectType = ScriptFunction->GetObjectType();
	if (ObjectType != nullptr)
	{
		BaseName = TEXT("LABEL_");
		BaseName += ANSI_TO_TCHAR(ObjectType->GetName());
		BaseName += TEXT("__");
		BaseName += ANSI_TO_TCHAR(ScriptFunction->GetName());

		if (LabelSuffix.Len() != 0)
		{
			BaseName += TEXT("_");
			BaseName += LabelSuffix;
		}
	}
	else
	{
		BaseName = TEXT("LABEL_");
		BaseName += ANSI_TO_TCHAR(ScriptFunction->GetName());

		if (LabelSuffix.Len() != 0)
		{
			BaseName += TEXT("_");
			BaseName += LabelSuffix;
		}
	}

	SanitizeSymbolName(BaseName);

	FString Name;
	int Num = 0;
	do
	{
		Name = BaseName;
		if (Num != 0)
			Name += FString::Printf(TEXT("__%d"), Num);
		Num++;
	} while (UsedUniqueNames.Contains(Name));

	UsedUniqueNames.Add(Name);
	return Name;
}

FString FAngelscriptBytecodeJIT::GetUniqueModuleName(FJITFile& File, asIScriptModule* ScriptModule)
{
	FString BaseName = ANSI_TO_TCHAR(ScriptModule->GetName());

	int32 DotIndex;
	if (BaseName.FindLastChar((TCHAR)'.', DotIndex))
		BaseName = BaseName.Mid(DotIndex + 1);

	SanitizeSymbolName(BaseName);

	FString Name;
	int Num = 0;
	do
	{
		Name = BaseName;
		if (Num != 0)
			Name += FString::Printf(TEXT("__%d"), Num);
		Num++;
	} while (UsedUniqueNames.Contains(Name));

	UsedUniqueNames.Add(Name);
	return Name;
}

FString FAngelscriptBytecodeJIT::GetUniqueSymbolName(const FString& InBaseName)
{
	FString BaseName = InBaseName;
	SanitizeSymbolName(BaseName);

	FString Name;
	int Num = 0;
	do
	{
		Name = BaseName;
		if (Num != 0)
			Name += FString::Printf(TEXT("__%d"), Num);
		Num++;
	} while (UsedUniqueNames.Contains(Name));

	UsedUniqueNames.Add(Name);
	return Name;
}

TOptional<uint32> FAngelscriptBytecodeJIT::FindStableProviderReferenceSlot(
	asCScriptFunction* Caller,
	const FAngelscriptArtifactReference& Reference,
	const bool bRequireExpectedAbi) const
{
	const TArray<FAngelscriptArtifactReference>* const References =
		StableProviderReferences.Find(Caller);
	if (References == nullptr)
	{
		return {};
	}
	for (int32 Index = 0; Index < References->Num(); ++Index)
	{
		const FAngelscriptArtifactReference& Candidate = (*References)[Index];
		if (Candidate.Kind == Reference.Kind
			&& Candidate.StableKey == Reference.StableKey
			&& (!bRequireExpectedAbi
				|| Candidate.ExpectedAbi == Reference.ExpectedAbi))
		{
			return static_cast<uint32>(Index);
		}
	}
	return {};
}

TOptional<uint32> FAngelscriptBytecodeJIT::FindStableProviderReferenceSlot(
	asCScriptFunction* Caller,
	const EAngelscriptArtifactReferenceKind Kind,
	const FAngelscriptHash256& StableKey) const
{
	return FindStableProviderReferenceSlot(
		Caller, FAngelscriptArtifactReference{Kind, StableKey, {}}, false);
}

void FStaticJITContext::AdvanceBC(int32 AdvanceAmount)
{
	BC += AdvanceAmount;
}

void FStaticJITContext::AdvanceBC()
{
	asEBCInstr Instr = (asEBCInstr)*(asBYTE*)BC;
	int32 InstrSize = asBCTypeSize[asBCInfo[Instr].type];
	AdvanceBC(InstrSize);
}

asDWORD* FStaticJITContext::GetNextBC(asDWORD* FromBC)
{
	asEBCInstr Instr = (asEBCInstr)*(asBYTE*)FromBC;
	int32 InstrSize = asBCTypeSize[asBCInfo[Instr].type];
	return FromBC + InstrSize;
}

asEBCInstr FStaticJITContext::GetInstr(asDWORD* FromBC)
{
	return (asEBCInstr)*(asBYTE*)FromBC;
}

asEBCInstr FStaticJITContext::GetInstr()
{
	return (asEBCInstr)*(asBYTE*)BC;
}

int32 FStaticJITContext::GetInstrSize()
{
	asEBCInstr Instr = (asEBCInstr)*(asBYTE*)BC;
	return asBCTypeSize[asBCInfo[Instr].type];
}

void FStaticJITContext::Line(const TCHAR* Content)
{
	FunctionContent.Add(FEntryContent{ Content, BC, 0, LocalStackOffset, EEntryType::Line });
}

void FStaticJITContext::Entry(EEntryType Type)
{
	FunctionContent.Add(FEntryContent{ TEXT(""), nullptr, 0, LocalStackOffset, Type });
}

int32 FStaticJITContext::GetBCOffset()
{
	return (int32)(BC - BC_EntryStart);
}

FString FStaticJITContext::AllocateLocalVariable(const ANSICHAR* Type)
{
	if (!bInLocalState)
	{
		Line("{");
		bInLocalState = true;
	}

	FString Name = FString::Printf(TEXT("LOCAL_%d"), LocalVariableCount++);
	Line("{0} {1};", Type, Name);
	return Name;
}

void FStaticJITContext::AddHeader(const FString& Header)
{
	File->Headers.Add(Header);
}

void FStaticJITContext::DebugLineNumber()
{
	if (!JIT->bEmitDebugMetadataInOutput)
	{
		return;
	}

	const int32 PackedSourcePosition = ScriptFunction->GetLineNumber(
		(BC - BC_FunctionStart), nullptr);
	const int32 LineNumber = PackedSourcePosition & 0xFFFFF;
	const int32 ColumnNumber = PackedSourcePosition >> 20;

	Line("SCRIPT_DEBUG_CALLSTACK_POSITION({0}, {1});",
		LineNumber, ColumnNumber);
}

void FStaticJITContext::GenerateNewFunction(
	asIScriptFunction* InScriptFunction,
	const bool bSuppressParmsEntry)
{
	// Init the state for this entry
	BC_EntryStart = BC;
	UsageFlags = 0;
	ScriptFunction = (asCScriptFunction*)InScriptFunction;
	const FStaticJITEntryPlan* const SharedEntryPlan =
		JIT->SharedEntryPlans.FindRef(ScriptFunction);
	const bool bUseSharedEntryAdapter = SharedEntryPlan != nullptr
		&& SharedEntryPlan->bTypedAdapterRepresentable;
	if (SharedEntryPlan != nullptr)
	{
		checkf(SharedEntryPlan->IsStructurallyComplete(),
			TEXT("BytecodeJIT received an incomplete shared Entry Plan."));
		checkf(SharedEntryPlan->Parameters.Num()
				== static_cast<int32>(ScriptFunction->parameterTypes.GetLength()),
			TEXT("BytecodeJIT shared Entry Plan parameter count drifted for %s."),
			UTF8_TO_TCHAR(ScriptFunction->GetDeclaration()));
		for (const FString& Include : SharedEntryPlan->RequiredIncludes)
		{
			AddHeader(Include);
		}
	}

	// Generate the surrounding code for the new function
	check(FunctionHead.Len() == 0);
	check(FunctionFoot.Len() == 0);
	check(FunctionContent.Num() == 0);
	check(BC == BC_FunctionStart); // We no longer support sharded JIT functions

	// Populate the parameters with their offsets
	FString VMEntryOutArgs;
	FString VMEntryFooter;
	FString VMEntryAssignment;
	FString ParmsEntryOutArgs;
	FString ParmsEntryHeader;
	FString ParmsEntryFooter;
	FString ParmsEntryAssignment;
	FString CppEntryInArgs;
	FString FunctionReturnType = TEXT("void");

	bool bParmsEntryValid = !bSuppressParmsEntry
		&& (SharedEntryPlan == nullptr || SharedEntryPlan->bHasParmsEntry);

	// Generate the actual C++ code for the main function
	FunctionHead += FString::Printf(TEXT("// == Jit at BC %d ==\n"), (asDWORD)(BC - BC_FunctionStart));
	if (JIT->bEmitDebugMetadataInOutput)
	{
		const FString DebugDeclaration = SharedEntryPlan != nullptr
			? SharedEntryPlan->CanonicalDeclaration
			: ANSI_TO_TCHAR(ScriptFunction->GetDeclarationStr(
				true, true, false, true, false).AddressOf());
		const uint32 DebugLine = SharedEntryPlan != nullptr
			? SharedEntryPlan->SourceLine
			: static_cast<uint32>(
				ScriptFunction->GetLineNumber(0, nullptr) & 0xFFFFF);
		FunctionHead += FString::Printf(TEXT("%s(\"%s\", %u);\n"),
			(ScriptFunction->objectType != nullptr && (ScriptFunction->objectType->GetFlags() & asOBJ_REF) != 0)
				? TEXT("SCRIPT_DEBUG_CALLSTACK_FRAME_UOBJECT")
				: TEXT("SCRIPT_DEBUG_CALLSTACK_FRAME"),
			*DebugDeclaration,
			DebugLine);
	}
	FunctionHead += TEXT("SCRIPT_ASSUME_NO_EXCEPTION()\n");
	// Create the local stack space
	if (LocalStackSize > 0)
		FunctionHead += FString::Printf(TEXT("alignas(8) asBYTE l_stack[%d];\n"), LocalStackSize * 4);

	FunctionHead += TEXT("asQWORD l_valueRegister = 0;\n");
	FunctionHead += TEXT("asBYTE l_byteRegister = 0;\n");
	FunctionHead += TEXT("asDWORD l_dwordRegister = 0;\n");
	FunctionHead += TEXT("float l_floatRegister = 0;\n");
	FunctionHead += TEXT("double l_doubleRegister = 0;\n");
	FunctionHead += TEXT("void* l_objectRegister = nullptr;\n");

	// Populate the object pointer if we have it
	if (SharedEntryPlan != nullptr
		? SharedEntryPlan->bHasNativeObjectSlot
		: ScriptFunction->objectType != nullptr)
	{
		checkf(ScriptFunction->objectType != nullptr,
			TEXT("BytecodeJIT shared Entry Plan declared a native object slot for a global function."));
		FAngelscriptTypeUsage ObjectType = FAngelscriptTypeUsage::FromTypeId(ScriptFunction->objectType->GetTypeId());
		FString LiteralType;

		if (ObjectType.IsValid())
		{
			FAngelscriptType::FCppForm CppForm;
			ObjectType.GetCppForm(CppForm);

			if (CppForm.CppHeader.Len() != 0)
				AddHeader(CppForm.CppHeader);

			if (CppForm.CppType.Len() != 0)
				LiteralType = CppForm.CppType;
			else if (CppForm.CppGenericType.Len() != 0)
				LiteralType = CppForm.CppGenericType;
		}

		if (LiteralType.Len() == 0)
			LiteralType = TEXT("void*");
		else if (!LiteralType.EndsWith(TEXT("*")))
			LiteralType += TEXT("*");

		CppEntryInArgs += FString::Printf(TEXT(", %s l_This"), *LiteralType);
		VMEntryOutArgs += FString::Printf(TEXT(",\n\t\t*(%s*)l_fp"), *LiteralType);
		ParmsEntryOutArgs += FString::Printf(TEXT(",\n\t\t(%s)Object"), *LiteralType);

		LiteralObjectType = LiteralType;
		bHasThisPointer = true;
	}

	// Populate the parameters with their offsets
	ParmsEntryHeader += TEXT("\tSIZE_T ParmsOffset = 0;\n");

	for (int i = 0, Count = ScriptFunction->parameterTypes.GetLength(); i < Count; ++i)
	{
		const FStaticJITEntryParameterPlan* const SharedParameter =
			bUseSharedEntryAdapter ? &SharedEntryPlan->Parameters[i] : nullptr;
		if (SharedParameter != nullptr)
		{
			checkf(SharedParameter->FormalParameterIndex == i,
				TEXT("BytecodeJIT shared Entry Plan formal order drifted for %s."),
				UTF8_TO_TCHAR(ScriptFunction->GetDeclaration()));
		}
		int32 Offset = -(SharedParameter != nullptr
			? SharedParameter->VMFrameOffsetDWords
			: ScriptFunction->parameterOffsets[i]);
		auto DataType = ScriptFunction->parameterTypes[i];

		const FString ParameterName = SharedParameter != nullptr
			? SharedParameter->CanonicalName
			: ANSI_TO_TCHAR(ScriptFunction->parameterNames[i].AddressOf());
		FString ParmsEntryParamOffsetVar = FString::Printf(
			TEXT("ParmOffset_%d_%s"), i, *ParameterName);

		FVariableAsLocal Param;
		Param.LocalName = ParameterName;
		Param.LocalName = TEXT("p_") + Param.LocalName;
		Param.bIsConstant = true;

		Param.Type = FAngelscriptTypeUsage::FromParam(ScriptFunction, i);

		bool bHasNativeCppForm = false;

		if (Param.Type.IsValid())
		{
			FAngelscriptType::FCppForm CppForm;
			Param.Type.GetCppForm(CppForm);

			if (CppForm.CppHeader.Len() != 0)
				AddHeader(CppForm.CppHeader);

			if (CppForm.CppType.Len() != 0)
			{
				Param.LiteralType = CppForm.CppType;
				bHasNativeCppForm = true;
			}
			else if (CppForm.CppGenericType.Len() != 0)
			{
				Param.LiteralType = CppForm.CppGenericType;
			}
		}
		if (SharedParameter != nullptr
			&& !SharedParameter->ReflectedStorageCppType.IsEmpty())
		{
			Param.LiteralType = SharedParameter->ReflectedStorageCppType;
		}

		if (DataType.IsReference() && DataType.IsReferenceType())
		{
			if (Param.LiteralType.Len() == 0)
				Param.LiteralType = TEXT("UObject*");

			Param.bIsPointer = true;
			Param.bIsReference = true;
			Param.RepresentedType = EVariableType::Pointer;

			CppEntryInArgs += FString::Printf(TEXT(", %s* %s"), *Param.LiteralType, *Param.LocalName);
			VMEntryOutArgs += FString::Printf(TEXT(",\n\t\t*(%s**)(l_fp + %d)"), *Param.LiteralType, -Offset);
			ParmsEntryOutArgs += FString::Printf(TEXT(",\n\t\t(%s*)(((SIZE_T)Parms) + %s)"), *Param.LiteralType, *ParmsEntryParamOffsetVar);

			if (i != 0)
				ParmsEntryHeader += FString::Printf(TEXT("\tParmsOffset = Align(ParmsOffset, alignof(void*));\n"));
			ParmsEntryHeader += FString::Printf(TEXT("\tconst SIZE_T %s = ParmsOffset;\n"), *ParmsEntryParamOffsetVar);
			ParmsEntryHeader += FString::Printf(TEXT("\tParmsOffset += sizeof(void*);\n"));
		}
		else if (DataType.IsReferenceType())
		{
			if (Param.LiteralType.Len() == 0)
				Param.LiteralType = TEXT("UObject*");

			Param.bIsPointer = true;
			Param.RepresentedType = EVariableType::Pointer;

			CppEntryInArgs += FString::Printf(TEXT(", %s %s"), *Param.LiteralType, *Param.LocalName);
			VMEntryOutArgs += FString::Printf(TEXT(",\n\t\t*(%s*)(l_fp + %d)"), *Param.LiteralType, -Offset);
			ParmsEntryOutArgs += FString::Printf(TEXT(",\n\t\t*(%s*)(((SIZE_T)Parms) + %s)"), *Param.LiteralType, *ParmsEntryParamOffsetVar);

			if (i != 0)
				ParmsEntryHeader += FString::Printf(TEXT("\tParmsOffset = Align(ParmsOffset, alignof(void*));\n"));
			ParmsEntryHeader += FString::Printf(TEXT("\tconst SIZE_T %s = ParmsOffset;\n"), *ParmsEntryParamOffsetVar);
			ParmsEntryHeader += FString::Printf(TEXT("\tParmsOffset += sizeof(void*);\n"));
		}
		else if (DataType.IsObject() || DataType.IsReference())
		{
			if (Param.LiteralType.Len() == 0)
				Param.LiteralType = TEXT("FUnknownValueType");

			Param.bIsReference = true;
			Param.RepresentedType = EVariableType::Pointer;

			if (DataType.GetSizeInMemoryBytes() < 4 && !DataType.IsObject())
			{
				Param.LiteralType = TEXT("asDWORD");

				// We can't take a reference to a sub-dword primitive from parms,
				// because angelscript expands it to a dword and unreal does not
				bParmsEntryValid = false;
			}
			else
			{
				ParmsEntryOutArgs += FString::Printf(TEXT(",\n\t\t(%s*)(((SIZE_T)Parms) + %s)"), *Param.LiteralType, *ParmsEntryParamOffsetVar);

				if (DataType.IsObject())
				{
					auto* ObjectType = (asCObjectType*)DataType.GetTypeInfo();
					if (bHasNativeCppForm && (ObjectType->flags & asOBJ_SCRIPT_OBJECT) == 0)
					{
						// Native C++ form is available, use size and align from that
						if (i != 0)
							ParmsEntryHeader += FString::Printf(TEXT("\tParmsOffset = Align(ParmsOffset, alignof(%s));\n"), *Param.LiteralType);
						ParmsEntryHeader += FString::Printf(TEXT("\tconst SIZE_T %s = ParmsOffset;\n"), *ParmsEntryParamOffsetVar);
						ParmsEntryHeader += FString::Printf(TEXT("\tParmsOffset += sizeof(%s);\n"), *Param.LiteralType);
					}
					else if (!JIT->IsTypePotentiallyDifferent(ObjectType))
					{
						// Datatype is guaranteed the same on all platforms, so we can hardcode the alignment
						if (i != 0)
							ParmsEntryHeader += FString::Printf(TEXT("\tParmsOffset = Align(ParmsOffset, %d);\n"), ObjectType->alignment);
						ParmsEntryHeader += FString::Printf(TEXT("\tconst SIZE_T %s = ParmsOffset;\n"), *ParmsEntryParamOffsetVar);
						ParmsEntryHeader += FString::Printf(TEXT("\tParmsOffset += %d;\n"), ObjectType->size);
					}
					else
					{
						// We don't know at compile time the size and align of this struct, so we need to look it up dynamically
						if (i != 0)
							ParmsEntryHeader += FString::Printf(TEXT("\tParmsOffset = Align(ParmsOffset, %s->alignment);\n"), *ReferenceTypeInfo(ObjectType));
						ParmsEntryHeader += FString::Printf(TEXT("\tconst SIZE_T %s = ParmsOffset;\n"), *ParmsEntryParamOffsetVar);
						ParmsEntryHeader += FString::Printf(TEXT("\tParmsOffset += %s;\n"), *ReferenceTypeSize(ObjectType));
					}
				}
				else
				{
					// This is a reference to a primitive
					if (i != 0)
						ParmsEntryHeader += FString::Printf(TEXT("\tParmsOffset = Align(ParmsOffset, alignof(%s));\n"), *Param.LiteralType);
					ParmsEntryHeader += FString::Printf(TEXT("\tconst SIZE_T %s = ParmsOffset;\n"), *ParmsEntryParamOffsetVar);
					ParmsEntryHeader += FString::Printf(TEXT("\tParmsOffset += sizeof(%s);\n"), *Param.LiteralType);
				}
			}

			CppEntryInArgs += FString::Printf(TEXT(", %s* %s"), *Param.LiteralType, *Param.LocalName);
			VMEntryOutArgs += FString::Printf(TEXT(",\n\t\t*(%s**)(l_fp + %d)"), *Param.LiteralType, -Offset);
		}
		else if (DataType.IsFloatExtendedToDouble())
		{
			Param.LiteralType = TEXT("double");
			Param.bIsValue = true;
			Param.RepresentedType = EVariableType::Double;

			CppEntryInArgs += FString::Printf(TEXT(", double %s"), *Param.LocalName);
			VMEntryOutArgs += FString::Printf(TEXT(",\n\t\t*(double*)(l_fp + %d)"), -Offset);
			ParmsEntryOutArgs += FString::Printf(TEXT(",\n\t\t(double)*(float*)(((SIZE_T)Parms) + %s)"), *ParmsEntryParamOffsetVar);

			if (i != 0)
				ParmsEntryHeader += FString::Printf(TEXT("\tParmsOffset = Align(ParmsOffset, alignof(float));\n"));
			ParmsEntryHeader += FString::Printf(TEXT("\tconst SIZE_T %s = ParmsOffset;\n"), *ParmsEntryParamOffsetVar);
			ParmsEntryHeader += FString::Printf(TEXT("\tParmsOffset += sizeof(float);\n"));
		}
		else
		{
			FString VMType;
			switch (DataType.GetSizeInMemoryBytes())
			{
			case 1:
				VMType = TEXT("asBYTE");
				Param.RepresentedType = EVariableType::Byte;
			break;
			case 2:
				VMType = TEXT("asWORD");
				Param.RepresentedType = EVariableType::Word;
			break;
			case 4:
				if (DataType.GetTokenType() == ttFloat32)
				{
					VMType = TEXT("float");
					Param.RepresentedType = EVariableType::Float;
				}
				else
				{
					VMType = TEXT("asDWORD");
					Param.RepresentedType = EVariableType::DWord;
				}
			break;
			case 8:
				if (DataType.GetTokenType() == ttFloat64)
				{
					VMType = TEXT("double");
					Param.RepresentedType = EVariableType::Double;
				}
				else
				{
					VMType = TEXT("asQWORD");
					Param.RepresentedType = EVariableType::QWord;
				}
			break;
			default: check(false); break;
			}
			if (SharedParameter != nullptr)
			{
				VMType = SharedParameter->EntryCppType;
			}

			if (Param.LiteralType.Len() == 0)
				Param.LiteralType = VMType;
			Param.bIsValue = true;

			// This is a primitive value with a defined C++ type
			if (i != 0)
				ParmsEntryHeader += FString::Printf(TEXT("\tParmsOffset = Align(ParmsOffset, alignof(%s));\n"), *Param.LiteralType);
			ParmsEntryHeader += FString::Printf(TEXT("\tconst SIZE_T %s = ParmsOffset;\n"), *ParmsEntryParamOffsetVar);
			ParmsEntryHeader += FString::Printf(TEXT("\tParmsOffset += sizeof(%s);\n"), *Param.LiteralType);

			CppEntryInArgs += FString::Printf(TEXT(", %s %s"), *VMType, *Param.LocalName);
			VMEntryOutArgs += FString::Printf(TEXT(",\n\t\t*(%s*)(l_fp + %d)"), *VMType, -Offset);
			ParmsEntryOutArgs += FString::Printf(TEXT(",\n\t\t(%s)*(%s*)(((SIZE_T)Parms) + %s)"), *VMType, *Param.LiteralType, *ParmsEntryParamOffsetVar);
		}

		LocalVariables.Add(Offset, Param);
	}

	// Populate the return pointer if we have it
	if (ScriptFunction->returnType.GetTokenType() != ttVoid)
	{
		bool bHasParameters = ScriptFunction->parameterTypes.GetLength() != 0;

		auto DataType = ScriptFunction->returnType;
		FAngelscriptTypeUsage ReturnType = FAngelscriptTypeUsage::FromReturn(ScriptFunction);
		FString LiteralType;

		int32 VMOffset = bUseSharedEntryAdapter
			? SharedEntryPlan->Return.VMResultOffsetDWords
			: (ScriptFunction->objectType != nullptr ? 2 : 0);

		bool bHasNativeCppForm = false;
		FString ParmsEntryParamOffsetVar = TEXT("ReturnParmOffset");

		if (ReturnType.IsValid())
		{
			FAngelscriptType::FCppForm CppForm;
			ReturnType.GetCppForm(CppForm);

			if (CppForm.CppHeader.Len() != 0)
				AddHeader(CppForm.CppHeader);

			if (CppForm.CppType.Len() != 0)
			{
				LiteralType = CppForm.CppType;
				bHasNativeCppForm = true;
			}
			else if (CppForm.CppGenericType.Len() != 0)
			{
				LiteralType = CppForm.CppGenericType;
			}
		}
		if (bUseSharedEntryAdapter
			&& !SharedEntryPlan->Return.ReflectedStorageCppType.IsEmpty())
		{
			LiteralType = SharedEntryPlan->Return.ReflectedStorageCppType;
		}

		if (ScriptFunction->returnType.IsReference() && ScriptFunction->returnType.IsReferenceType())
		{
			bReturnIsReference = true;
			bReturnIsPointer = true;
			bReturnValueDirectly = true;
			ReturnSizeBytes = sizeof(void*);
			ReturnVariableType = EVariableType::Pointer;

			if (LiteralType.Len() == 0)
				LiteralType = TEXT("UObject*");

			VMEntryAssignment = FString::Printf(TEXT("*(%s**)l_outValue = "), *LiteralType);
			ParmsEntryAssignment = FString::Printf(TEXT("*(%s**)(((SIZE_T)Parms) + %s) = "), *LiteralType, *ParmsEntryParamOffsetVar);

			if (bHasParameters)
				ParmsEntryHeader += FString::Printf(TEXT("\tParmsOffset = Align(ParmsOffset, alignof(void*));\n"));
			ParmsEntryHeader += FString::Printf(TEXT("\tconst SIZE_T %s = ParmsOffset;\n"), *ParmsEntryParamOffsetVar);

			LiteralType += TEXT("*");
			FunctionReturnType = LiteralType;
		}
		else if (ScriptFunction->returnType.IsReferenceType())
		{
			bReturnIsPointer = true;
			bReturnValueDirectly = true;
			ReturnSizeBytes = sizeof(void*);
			ReturnVariableType = EVariableType::Pointer;

			if (LiteralType.Len() == 0)
				LiteralType = TEXT("UObject*");

			VMEntryAssignment = FString::Printf(TEXT("*(%s*)l_outValue = "), *LiteralType);
			ParmsEntryAssignment = FString::Printf(TEXT("*(%s*)(((SIZE_T)Parms) + %s) = "), *LiteralType, *ParmsEntryParamOffsetVar);

			if (bHasParameters)
				ParmsEntryHeader += FString::Printf(TEXT("\tParmsOffset = Align(ParmsOffset, alignof(void*));\n"));
			ParmsEntryHeader += FString::Printf(TEXT("\tconst SIZE_T %s = ParmsOffset;\n"), *ParmsEntryParamOffsetVar);

			FunctionReturnType = LiteralType;
		}
		else if (ScriptFunction->returnType.IsReference())
		{
			bReturnIsReference = true;
			bReturnValueDirectly = true;
			ReturnSizeBytes = sizeof(void*);
			ReturnVariableType = EVariableType::Pointer;

			if (LiteralType.Len() == 0)
				LiteralType = TEXT("FUnknownValueType");

			VMEntryAssignment = FString::Printf(TEXT("*(%s**)l_outValue = "), *LiteralType);
			ParmsEntryAssignment = FString::Printf(TEXT("*(%s**)(((SIZE_T)Parms) + %s) = "), *LiteralType, *ParmsEntryParamOffsetVar);

			if (DataType.IsObject())
			{
				auto* ObjectType = (asCObjectType*)DataType.GetTypeInfo();
				if (bHasNativeCppForm && (ObjectType->flags & asOBJ_SCRIPT_OBJECT) == 0)
				{
					// Native C++ form is available, use size and align from that
					if (bHasParameters)
						ParmsEntryHeader += FString::Printf(TEXT("\tParmsOffset = Align(ParmsOffset, alignof(%s));\n"), *LiteralType);
					ParmsEntryHeader += FString::Printf(TEXT("\tconst SIZE_T %s = ParmsOffset;\n"), *ParmsEntryParamOffsetVar);
				}
				else if (!JIT->IsTypePotentiallyDifferent(ObjectType))
				{
					// Datatype is guaranteed the same on all platforms, so we can hardcode the alignment
					if (bHasParameters)
						ParmsEntryHeader += FString::Printf(TEXT("\tParmsOffset = Align(ParmsOffset, %d);\n"), ObjectType->alignment);
					ParmsEntryHeader += FString::Printf(TEXT("\tconst SIZE_T %s = ParmsOffset;\n"), *ParmsEntryParamOffsetVar);
				}
				else
				{
					// We don't know at compile time the size and align of this struct, so we need to look it up dynamically
					if (bHasParameters)
						ParmsEntryHeader += FString::Printf(TEXT("\tParmsOffset = Align(ParmsOffset, %s->alignment);\n"), *ReferenceTypeInfo(ObjectType));
					ParmsEntryHeader += FString::Printf(TEXT("\tconst SIZE_T %s = ParmsOffset;\n"), *ParmsEntryParamOffsetVar);
				}
			}
			else
			{
				// This is a reference to a primitive
				if (bHasParameters)
					ParmsEntryHeader += FString::Printf(TEXT("\tParmsOffset = Align(ParmsOffset, alignof(%s));\n"), *LiteralType);
				ParmsEntryHeader += FString::Printf(TEXT("\tconst SIZE_T %s = ParmsOffset;\n"), *ParmsEntryParamOffsetVar);
			}

			LiteralType += TEXT("*");
			FunctionReturnType = LiteralType;
		}
		else if (ScriptFunction->returnType.IsObject())
		{
			bReturnIsReference = true;
			bReturnOnStack = true;
			bReturnValueDirectly = false;
			ReturnVariableType = EVariableType::Pointer;

			check(ScriptFunction->DoesReturnOnStack());
			if (LiteralType.Len() == 0)
				LiteralType = TEXT("FUnknownValueType");

			CppEntryInArgs = FString::Printf(TEXT(", %s* l_ReturnValue"), *LiteralType) + CppEntryInArgs;
			VMEntryOutArgs = FString::Printf(TEXT(",\n\t\t*(%s**)(l_fp + %d)"), *LiteralType, VMOffset) + VMEntryOutArgs;
			ParmsEntryOutArgs = FString::Printf(TEXT(",\n\t\t(%s*)(((SIZE_T)Parms) + %s)"), *LiteralType, *ParmsEntryParamOffsetVar) + ParmsEntryOutArgs;

			auto* ObjectType = (asCObjectType*)DataType.GetTypeInfo();
			if (bHasNativeCppForm)
			{
				// Native C++ form is available, use size and align from that
				if (bHasParameters)
					ParmsEntryHeader += FString::Printf(TEXT("\tParmsOffset = Align(ParmsOffset, alignof(%s));\n"), *LiteralType);
				ParmsEntryHeader += FString::Printf(TEXT("\tconst SIZE_T %s = ParmsOffset;\n"), *ParmsEntryParamOffsetVar);
			}
			else if (!JIT->IsTypePotentiallyDifferent(ObjectType))
			{
				// Datatype is guaranteed the same on all platforms, so we can hardcode the alignment
				if (bHasParameters)
					ParmsEntryHeader += FString::Printf(TEXT("\tParmsOffset = Align(ParmsOffset, %d);\n"), ObjectType->alignment);
				ParmsEntryHeader += FString::Printf(TEXT("\tconst SIZE_T %s = ParmsOffset;\n"), *ParmsEntryParamOffsetVar);
			}
			else
			{
				// We don't know at compile time the size and align of this struct, so we need to look it up dynamically
				if (bHasParameters)
					ParmsEntryHeader += FString::Printf(TEXT("\tParmsOffset = Align(ParmsOffset, %s->alignment);\n"), *ReferenceTypeInfo(ObjectType));
				ParmsEntryHeader += FString::Printf(TEXT("\tconst SIZE_T %s = ParmsOffset;\n"), *ParmsEntryParamOffsetVar);
			}

			LiteralType += TEXT("*");
		}
		else if (ScriptFunction->returnType.IsFloatExtendedToDouble())
		{
			VMEntryAssignment = TEXT("*(float*)l_outValue = (float)");
			ParmsEntryAssignment = FString::Printf(TEXT("*(float*)(((SIZE_T)Parms) + %s) = "), *ParmsEntryParamOffsetVar);

			if (bHasParameters)
				ParmsEntryHeader += FString::Printf(TEXT("\tParmsOffset = Align(ParmsOffset, alignof(float));\n"));
			ParmsEntryHeader += FString::Printf(TEXT("\tconst SIZE_T %s = ParmsOffset;\n"), *ParmsEntryParamOffsetVar);

			bReturnIsValue = true;
			bReturnIsFloatingPoint = true;
			bReturnValueDirectly = true;
			ReturnSizeBytes = sizeof(double);
			ReturnVariableType = EVariableType::Double;

			LiteralType = TEXT("double");
			FunctionReturnType = LiteralType;
		}
		else
		{
			if (LiteralType.Len() == 0)
			{
				switch (ScriptFunction->returnType.GetSizeInMemoryBytes())
				{
				case 1:
					LiteralType = TEXT("asBYTE");
					ReturnVariableType = EVariableType::Byte;
				break;
				case 2:
					LiteralType = TEXT("asWORD");
					ReturnVariableType = EVariableType::Word;
				break;
				case 4:
					if (ScriptFunction->returnType.GetTokenType() == ttFloat32)
					{
						LiteralType = TEXT("float");
						ReturnVariableType = EVariableType::Float;
					}
					else
					{
						LiteralType = TEXT("asDWORD");
						ReturnVariableType = EVariableType::DWord;
					}
				break;
				case 8:
					if (ScriptFunction->returnType.GetTokenType() == ttFloat64)
					{
						LiteralType = TEXT("double");
						ReturnVariableType = EVariableType::Double;
					}
					else
					{
						LiteralType = TEXT("asQWORD");
						ReturnVariableType = EVariableType::QWord;
					}
				break;
				default: check(false); break;
				}
			}

			if (bHasParameters)
				ParmsEntryHeader += FString::Printf(TEXT("\tParmsOffset = Align(ParmsOffset, alignof(%s));\n"), *LiteralType);
			ParmsEntryHeader += FString::Printf(TEXT("\tconst SIZE_T %s = ParmsOffset;\n"), *ParmsEntryParamOffsetVar);

			VMEntryAssignment = FString::Printf(TEXT("*(%s*)l_outValue = "), *LiteralType);
			ParmsEntryAssignment = FString::Printf(TEXT("*(%s*)(((SIZE_T)Parms) + %s) = "), *LiteralType, *ParmsEntryParamOffsetVar);

			if (ScriptFunction->returnType.GetTokenType() == ttFloat32 || ScriptFunction->returnType.GetTokenType() == ttFloat64)
				bReturnIsFloatingPoint = true;

			bReturnIsValue = true;
			bReturnValueDirectly = true;
			ReturnSizeBytes = ScriptFunction->returnType.GetSizeInMemoryBytes();
			FunctionReturnType = LiteralType;
		}

		LiteralReturnType = LiteralType;
	}

	// Populate the names for named variables
	TArray<bool> VariablesRepresented;
	int32 VariableSpace = ScriptFunction->scriptData->variableSpace;
	VariablesRepresented.AddZeroed(VariableSpace);
	auto MarkOffset = [&](int32 Offset, int32 Size)
	{
		for (int i = 0; i < Size; ++i)
		{
			check(!VariablesRepresented[VariableSpace - Offset + i]);
			VariablesRepresented[VariableSpace - Offset + i] = true;
		}
	};

	auto IsOffsetMarked = [&](int32 Offset)
	{
		return VariablesRepresented[VariableSpace - Offset];
	};

	auto RepresentStackVariable = [&](int32 Offset, const asCDataType& DataType, const asCString& VarName)
	{
		if (LocalVariables.Contains(Offset))
			return;
		if (Offset <= 0)
			return;

		FVariableAsLocal LocalVar;

		if (VarName.GetLength() == 0)
		{
			FString VarType;
			if (DataType.IsObject())
			{
				if (DataType.IsReference() || DataType.IsReferenceType())
					VarType = TEXT("ptr_");
			}
			else
			{
				switch (DataType.GetSizeInMemoryBytes())
				{
				case 1: VarType = TEXT("byte_"); break;
				case 2: VarType = TEXT("word_"); break;
				case 4:
					if (DataType.GetTokenType() == ttFloat32)
						VarType = TEXT("float_");
					else
						VarType = TEXT("dword_");
				break;
				case 8:
					if (DataType.GetTokenType() == ttFloat64)
						VarType = TEXT("double_");
					else
						VarType = TEXT("qword_");
				break;
				default: check(false); break;
				}
			}

			LocalVar.LocalName = FString::Printf(TEXT("v_TEMP_%s%d"), *VarType, Offset);
		}
		else
		{
			LocalVar.LocalName = ANSI_TO_TCHAR(VarName.AddressOf());
			LocalVar.LocalName = TEXT("v_") + LocalVar.LocalName;
		}

		LocalVar.Type = FAngelscriptTypeUsage::FromDataType(DataType);

		if (LocalNamesUsed.Contains(LocalVar.LocalName))
		{
			FString BaseName = LocalVar.LocalName;
			int32 NameIndex = 0;

			do
			{
				NameIndex += 1;
				LocalVar.LocalName = FString::Printf(TEXT("%s_%d"), *BaseName, NameIndex);
			} while (LocalNamesUsed.Contains(LocalVar.LocalName));
		}
		LocalNamesUsed.Add(LocalVar.LocalName);
		check(!IsOffsetMarked(Offset));

		if (LocalVar.Type.IsValid())
		{
			FAngelscriptType::FCppForm CppForm;
			LocalVar.Type.GetCppForm(CppForm);

			if (CppForm.CppHeader.Len() != 0)
				AddHeader(CppForm.CppHeader);

			if (CppForm.CppType.Len() != 0)
				LocalVar.LiteralType = CppForm.CppType;
			else if (CppForm.CppGenericType.Len() != 0)
				LocalVar.LiteralType = CppForm.CppGenericType;
		}

		if (DataType.IsReference() && DataType.IsReferenceType())
		{
			if (LocalVar.LiteralType.Len() == 0)
				LocalVar.LiteralType = TEXT("UObject*");

			LocalVar.bIsPointer = true;
			LocalVar.bIsReference = true;

			FunctionHead += FString::Printf(TEXT("%s* %s = nullptr;\n"),
				*LocalVar.LiteralType, *LocalVar.LocalName);

			MarkOffset(Offset, 2);

			LocalVar.RepresentedType = EVariableType::Pointer;
			LocalVar.LiteralType += TEXT("*");
		}
		else if (DataType.IsNullHandle())
		{
			LocalVar.LiteralType = TEXT("void*");
			LocalVar.bIsPointer = true;
			LocalVar.RepresentedType = EVariableType::Pointer;
			FunctionHead += FString::Printf(TEXT("%s %s = nullptr;\n"),
				*LocalVar.LiteralType, *LocalVar.LocalName);

			MarkOffset(Offset, 2);
		}
		else if (DataType.IsReferenceType())
		{
			if (LocalVar.LiteralType.Len() == 0)
				LocalVar.LiteralType = TEXT("UObject*");

			LocalVar.bIsPointer = true;
			LocalVar.RepresentedType = EVariableType::Pointer;
			FunctionHead += FString::Printf(TEXT("%s %s = nullptr;\n"),
				*LocalVar.LiteralType, *LocalVar.LocalName);

			MarkOffset(Offset, 2);
		}
		else if (DataType.IsReference())
		{
			if (LocalVar.LiteralType.Len() == 0)
				LocalVar.LiteralType = TEXT("FUnknownValueType");

			LocalVar.bIsReference = true;
			LocalVar.RepresentedType = EVariableType::Pointer;
			FunctionHead += FString::Printf(TEXT("%s* %s = nullptr;\n"),
				*LocalVar.LiteralType, *LocalVar.LocalName);
			LocalVar.LiteralType += TEXT("*");

			MarkOffset(Offset, 2);
		}
		else if (DataType.IsObject())
		{
			FString NativeType;
			if (LocalVar.LiteralType.Len() == 0)
				LocalVar.LiteralType = TEXT("FUnknownValueType");
			else
				NativeType = LocalVar.LiteralType;

			LocalVar.bIsReference = true;
			LocalVar.RepresentedType = EVariableType::Object;

			int32 Align = DataType.GetAlignment();

			if (NativeType.Len() != 0 && !DataType.IsScriptObject())
			{
				if (Align > 1)
					FunctionHead += FString::Printf(TEXT("alignas(%d) "), Align);
				FunctionHead += FString::Printf(TEXT("asBYTE MEM_%s[sizeof(%s)];\n"),
					*LocalVar.LocalName, *NativeType);
			}
			else
			{
				bool bPotentiallyDifferent = JIT->IsTypePotentiallyDifferent((asCObjectType*)DataType.GetTypeInfo());
				if (bPotentiallyDifferent)
				{
					auto ComputedOffsets = JIT->GetComputedOffsets((asCObjectType*)DataType.GetTypeInfo());
					if (ComputedOffsets.IsValid() && (ComputedOffsets->bCanHardcodeSize || ComputedOffsets->bHasComputedSize))
					{
						FunctionHead += FString::Printf(TEXT("alignas(%s) asBYTE MEM_%s[%s];\n"),
							*ReferenceTypeAlignment(DataType.GetTypeInfo()),
							*LocalVar.LocalName,
							*ReferenceTypeSize(DataType.GetTypeInfo()));
					}
					else
					{
						// Don't need to do alignment here, Unreal Alloca is always aligned to 16 bytes already
						FunctionHead += FString::Printf(TEXT("asDWORD* MEM_%s = (asDWORD*)FMemory_Alloca(%s->size);\n"),
							*LocalVar.LocalName, *ReferenceTypeInfo(DataType.GetTypeInfo()));
					}
				}
				else
				{
					if (Align > 1)
						FunctionHead += FString::Printf(TEXT("alignas(%d) "), Align);
					FunctionHead += FString::Printf(TEXT("asBYTE MEM_%s[%d];\n"),
						*LocalVar.LocalName, FMath::Max(DataType.GetSizeInMemoryDWords() * 4, 1));
				}
			}

			MarkOffset(Offset, DataType.GetSizeInMemoryDWords());

			FunctionHead += FString::Printf(TEXT("%s& %s = (%s&)MEM_%s[0];\n"),
				*LocalVar.LiteralType, *LocalVar.LocalName, *LocalVar.LiteralType, *LocalVar.LocalName);

			LocalVar.LiteralType += TEXT("&");
		}
		else
		{
			FString VMType;
			switch (DataType.GetSizeInMemoryBytes())
			{
			case 1:
				LocalVar.LiteralType = TEXT("asBYTE");
				LocalVar.RepresentedType = EVariableType::Byte;
			break;
			case 2:
				LocalVar.LiteralType = TEXT("asWORD");
				LocalVar.RepresentedType = EVariableType::Word;
			break;
			case 4:
				if (DataType.GetTokenType() == ttFloat32)
				{
					LocalVar.LiteralType = TEXT("float");
					LocalVar.RepresentedType = EVariableType::Float;
				}
				else
				{
					LocalVar.LiteralType = TEXT("asDWORD");
					LocalVar.RepresentedType = EVariableType::DWord;
				}
			break;
			case 8:
				if (DataType.GetTokenType() == ttFloat64)
				{
					LocalVar.LiteralType = TEXT("double");
					LocalVar.RepresentedType = EVariableType::Double;
				}
				else
				{
					LocalVar.LiteralType = TEXT("asQWORD");
					LocalVar.RepresentedType = EVariableType::QWord;
				}
			break;
			default: check(false); break;
			}

			MarkOffset(Offset, DataType.GetSizeInMemoryDWords());

			LocalVar.bIsValue = true;
			FunctionHead += FString::Printf(TEXT("%s %s = {};\n"),
				*LocalVar.LiteralType, *LocalVar.LocalName);
		}

		LocalVariables.Add(Offset, LocalVar);
	};

	// Create variables for any explicitly declared variables in the function
	for (int i = 0, Count = ScriptFunction->scriptData->variables.GetLength(); i < Count; ++i)
	{
		asSScriptVariable* Var = ScriptFunction->scriptData->variables[i];

		int32 Offset = Var->stackOffset;
		auto DataType = Var->type;
		const int ObjIdx = ScriptFunction->scriptData->objVariablePos.IndexOf(Offset);
		if (ObjIdx >= 0 && static_cast<asUINT>(ObjIdx) < ScriptFunction->scriptData->objVariablesOnHeap)
		{
			if (DataType.GetTypeInfo() != nullptr && (DataType.GetTypeInfo()->GetFlags() & asOBJ_VALUE))
			{
				DataType.MakeReference(true);
			}
			else
			{
				DataType.MakeHandle(true);
			}
		}

		RepresentStackVariable(Offset, DataType, Var->name);
	}

	// Create variables for any implicitly declared variables in the function
	for (int i = 0, Count = ScriptFunction->scriptData->objVariableTypes.GetLength(); i < Count; ++i)
	{
		int32 Offset = ScriptFunction->scriptData->objVariablePos[i];
		asCDataType DataType;

		auto* VarType = ScriptFunction->scriptData->objVariableTypes[i];
		if ( VarType != nullptr )
		{
			// Don't know why this is here but it's in the equivalent code in the angelscript library so I assume it's needed for something
			int idx = ScriptFunction->scriptData->objVariablePos.IndexOf(ScriptFunction->scriptData->objVariablePos[i]);

			bool isOnHeap = asUINT(idx) < ScriptFunction->scriptData->objVariablesOnHeap ? true : false;

			DataType = asCDataType::CreateType(VarType, false);
			if (isOnHeap)
			{
				if (VarType->GetFlags() & asOBJ_VALUE)
					DataType.MakeReference(true);
				else
					DataType.MakeHandle(true);
			}
		}
		else
		{
			DataType = asCDataType::CreateNullHandle();
		}

		RepresentStackVariable(Offset, DataType, asCString());
	}

	// Create variables for any temporary variables in the function
	for (int i = 0, Count = ScriptFunction->scriptData->pointerVariablePos.GetLength();
		i < Count; ++i)
	{
		RepresentStackVariable(
			ScriptFunction->scriptData->pointerVariablePos[i],
			asCDataType::CreateNullHandle(),
			asCString());
	}

	// Create variables for scalar temporary variables in the function.
	for (int i = 0, Count = ScriptFunction->scriptData->temporaryVariables.GetLength(); i < Count; ++i)
	{
		int32 Offset = ScriptFunction->scriptData->temporaryVariables[i].Offset;
		asCDataType DataType = asCDataType::CreatePrimitive(ScriptFunction->scriptData->temporaryVariables[i].Token, false);

		RepresentStackVariable(Offset, DataType, asCString());
	}

	// Canonical bytecode images do not emit legacy temporaryVariables metadata;
	// synthesize missing scalar/pointer temporary slots referenced by bytecode instructions.
	if (ScriptFunction->scriptData->temporaryVariables.GetLength() == 0)
	{
		TMap<int32, asCDataType> SynthesizedTemporaries;
		auto TypePriority = [](const asCDataType& T) -> int32
		{
			if (T.GetTokenType() == ttFloat64 || T.GetTokenType() == ttFloat32)
			{
				return 3;
			}
			if (T.IsObjectHandle())
			{
				return 2;
			}
			return 1;
		};
		auto RecordTemp = [&](int32 Offset, const asCDataType& Type)
		{
			if (Offset <= 0 || LocalVariables.Contains(Offset))
			{
				return;
			}
			if (asCDataType* Existing = SynthesizedTemporaries.Find(Offset))
			{
				const int32 NewPrio = TypePriority(Type);
				const int32 OldPrio = TypePriority(*Existing);
				if (NewPrio > OldPrio
					|| (NewPrio == OldPrio && Type.GetSizeInMemoryDWords() > Existing->GetSizeInMemoryDWords()))
				{
					*Existing = Type;
				}
			}
			else
			{
				SynthesizedTemporaries.Add(Offset, Type);
			}
		};

		for (const FInstruction& Inst : Instructions)
		{
			const asDWORD* InstBC = Inst.BC;
			if (InstBC == nullptr)
			{
				continue;
			}
			const asEBCInstr Op = static_cast<asEBCInstr>(*reinterpret_cast<const asBYTE*>(InstBC));
			switch (Op)
			{
			case asBC_SetV1:
			case asBC_LoadThisR:
				RecordTemp(asBC_SWORDARG0(InstBC), asCDataType::CreatePrimitive(ttInt8, false));
				break;
			case asBC_SetV2:
				RecordTemp(asBC_SWORDARG0(InstBC), asCDataType::CreatePrimitive(ttInt16, false));
				break;
			case asBC_SetV4:
			case asBC_PshV4:
			case asBC_CpyRtoV4:
			case asBC_CpyVtoR4:
			case asBC_CpyVtoG4:
			case asBC_CpyGtoV4:
			case asBC_IncVi:
			case asBC_DecVi:
			case asBC_CMPIi:
			case asBC_CMPIu:
				RecordTemp(asBC_SWORDARG0(InstBC), asCDataType::CreatePrimitive(ttInt, false));
				break;
			case asBC_CMPIf:
				RecordTemp(asBC_SWORDARG0(InstBC), asCDataType::CreatePrimitive(ttFloat32, false));
				break;
			case asBC_fTOd:
				RecordTemp(asBC_SWORDARG0(InstBC), asCDataType::CreatePrimitive(ttFloat64, false));
				RecordTemp(asBC_SWORDARG1(InstBC), asCDataType::CreatePrimitive(ttFloat32, false));
				break;
			case asBC_dTOf:
				RecordTemp(asBC_SWORDARG0(InstBC), asCDataType::CreatePrimitive(ttFloat32, false));
				RecordTemp(asBC_SWORDARG1(InstBC), asCDataType::CreatePrimitive(ttFloat64, false));
				break;
			case asBC_iTOd:
			case asBC_uTOd:
				RecordTemp(asBC_SWORDARG0(InstBC), asCDataType::CreatePrimitive(ttFloat64, false));
				RecordTemp(asBC_SWORDARG1(InstBC), asCDataType::CreatePrimitive(ttInt, false));
				break;
			case asBC_i64TOd:
			case asBC_u64TOd:
				RecordTemp(asBC_SWORDARG0(InstBC), asCDataType::CreatePrimitive(ttFloat64, false));
				RecordTemp(asBC_SWORDARG1(InstBC), asCDataType::CreatePrimitive(ttInt64, false));
				break;
			case asBC_NEGd:
			case asBC_INCd:
			case asBC_DECd:
				RecordTemp(asBC_SWORDARG0(InstBC), asCDataType::CreatePrimitive(ttFloat64, false));
				break;
			case asBC_ADDd:
			case asBC_SUBd:
			case asBC_MULd:
			case asBC_DIVd:
			case asBC_MODd:
			case asBC_POWd:
				RecordTemp(asBC_SWORDARG0(InstBC), asCDataType::CreatePrimitive(ttFloat64, false));
				RecordTemp(asBC_SWORDARG1(InstBC), asCDataType::CreatePrimitive(ttFloat64, false));
				RecordTemp(asBC_SWORDARG2(InstBC), asCDataType::CreatePrimitive(ttFloat64, false));
				break;
			case asBC_iTOf:
			case asBC_uTOf:
				RecordTemp(asBC_SWORDARG0(InstBC), asCDataType::CreatePrimitive(ttFloat32, false));
				RecordTemp(asBC_SWORDARG1(InstBC), asCDataType::CreatePrimitive(ttInt, false));
				break;
			case asBC_i64TOf:
			case asBC_u64TOf:
				RecordTemp(asBC_SWORDARG0(InstBC), asCDataType::CreatePrimitive(ttFloat32, false));
				RecordTemp(asBC_SWORDARG1(InstBC), asCDataType::CreatePrimitive(ttInt64, false));
				break;
			case asBC_NEGf:
			case asBC_INCf:
			case asBC_DECf:
				RecordTemp(asBC_SWORDARG0(InstBC), asCDataType::CreatePrimitive(ttFloat32, false));
				break;
			case asBC_ADDf:
			case asBC_SUBf:
			case asBC_MULf:
			case asBC_DIVf:
			case asBC_MODf:
			case asBC_POWf:
				RecordTemp(asBC_SWORDARG0(InstBC), asCDataType::CreatePrimitive(ttFloat32, false));
				RecordTemp(asBC_SWORDARG1(InstBC), asCDataType::CreatePrimitive(ttFloat32, false));
				RecordTemp(asBC_SWORDARG2(InstBC), asCDataType::CreatePrimitive(ttFloat32, false));
				break;
			case asBC_dTOi:
			case asBC_dTOu:
				RecordTemp(asBC_SWORDARG0(InstBC), asCDataType::CreatePrimitive(ttInt, false));
				RecordTemp(asBC_SWORDARG1(InstBC), asCDataType::CreatePrimitive(ttFloat64, false));
				break;
			case asBC_dTOi64:
			case asBC_dTOu64:
				RecordTemp(asBC_SWORDARG0(InstBC), asCDataType::CreatePrimitive(ttInt64, false));
				RecordTemp(asBC_SWORDARG1(InstBC), asCDataType::CreatePrimitive(ttFloat64, false));
				break;
			case asBC_fTOi:
			case asBC_fTOu:
				RecordTemp(asBC_SWORDARG0(InstBC), asCDataType::CreatePrimitive(ttInt, false));
				RecordTemp(asBC_SWORDARG1(InstBC), asCDataType::CreatePrimitive(ttFloat32, false));
				break;
			case asBC_fTOi64:
			case asBC_fTOu64:
				RecordTemp(asBC_SWORDARG0(InstBC), asCDataType::CreatePrimitive(ttInt64, false));
				RecordTemp(asBC_SWORDARG1(InstBC), asCDataType::CreatePrimitive(ttFloat32, false));
				break;
			case asBC_iTOi64:
			case asBC_uTOi64:
				RecordTemp(asBC_SWORDARG0(InstBC), asCDataType::CreatePrimitive(ttInt64, false));
				RecordTemp(asBC_SWORDARG1(InstBC), asCDataType::CreatePrimitive(ttInt, false));
				break;
			case asBC_i64TOi:
				RecordTemp(asBC_SWORDARG0(InstBC), asCDataType::CreatePrimitive(ttInt, false));
				RecordTemp(asBC_SWORDARG1(InstBC), asCDataType::CreatePrimitive(ttInt64, false));
				break;
			case asBC_ADDi64:
			case asBC_SUBi64:
			case asBC_MULi64:
			case asBC_DIVi64:
			case asBC_MODi64:
			case asBC_DIVu64:
			case asBC_MODu64:
			case asBC_BAND64:
			case asBC_BOR64:
			case asBC_BXOR64:
				RecordTemp(asBC_SWORDARG0(InstBC), asCDataType::CreatePrimitive(ttInt64, false));
				RecordTemp(asBC_SWORDARG1(InstBC), asCDataType::CreatePrimitive(ttInt64, false));
				RecordTemp(asBC_SWORDARG2(InstBC), asCDataType::CreatePrimitive(ttInt64, false));
				break;
			case asBC_BSLL64:
			case asBC_BSRL64:
			case asBC_BSRA64:
				RecordTemp(asBC_SWORDARG0(InstBC), asCDataType::CreatePrimitive(ttInt64, false));
				RecordTemp(asBC_SWORDARG1(InstBC), asCDataType::CreatePrimitive(ttInt64, false));
				RecordTemp(asBC_SWORDARG2(InstBC), asCDataType::CreatePrimitive(ttInt, false));
				break;
			case asBC_CMPi64:
			case asBC_CMPu64:
				RecordTemp(asBC_SWORDARG0(InstBC), asCDataType::CreatePrimitive(ttInt64, false));
				RecordTemp(asBC_SWORDARG1(InstBC), asCDataType::CreatePrimitive(ttInt64, false));
				break;
			case asBC_NEGi64:
			case asBC_BNOT64:
			case asBC_INCi64:
			case asBC_DECi64:
				RecordTemp(asBC_SWORDARG0(InstBC), asCDataType::CreatePrimitive(ttInt64, false));
				break;
			case asBC_CMPd:
				RecordTemp(asBC_SWORDARG0(InstBC), asCDataType::CreatePrimitive(ttFloat64, false));
				RecordTemp(asBC_SWORDARG1(InstBC), asCDataType::CreatePrimitive(ttFloat64, false));
				break;
			case asBC_CMPf:
				RecordTemp(asBC_SWORDARG0(InstBC), asCDataType::CreatePrimitive(ttFloat32, false));
				RecordTemp(asBC_SWORDARG1(InstBC), asCDataType::CreatePrimitive(ttFloat32, false));
				break;
			case asBC_SetV8:
			case asBC_PshV8:
			case asBC_CpyRtoV8:
			case asBC_CpyVtoR8:
				RecordTemp(asBC_SWORDARG0(InstBC), asCDataType::CreatePrimitive(ttInt64, false));
				break;
			case asBC_CpyVtoV4:
				RecordTemp(asBC_SWORDARG0(InstBC), asCDataType::CreatePrimitive(ttInt, false));
				RecordTemp(asBC_SWORDARG1(InstBC), asCDataType::CreatePrimitive(ttInt, false));
				break;
			case asBC_CpyVtoV8:
				RecordTemp(asBC_SWORDARG0(InstBC), asCDataType::CreatePrimitive(ttInt64, false));
				RecordTemp(asBC_SWORDARG1(InstBC), asCDataType::CreatePrimitive(ttInt64, false));
				break;
			case asBC_PshVPtr:
			case asBC_ClrVPtr:
			case asBC_RefCpyV:
			case asBC_FREE:
			case asBC_LOADOBJ:
			case asBC_STOREOBJ:
			case asBC_RefCast:
				RecordTemp(asBC_SWORDARG0(InstBC), asCDataType::CreateNullHandle());
				break;
			case asBC_RDR1:
				RecordTemp(asBC_SWORDARG0(InstBC), asCDataType::CreatePrimitive(ttInt8, false));
				break;
			case asBC_RDR2:
				RecordTemp(asBC_SWORDARG0(InstBC), asCDataType::CreatePrimitive(ttInt16, false));
				break;
			case asBC_RDR4:
				RecordTemp(asBC_SWORDARG0(InstBC), asCDataType::CreatePrimitive(ttInt, false));
				break;
			case asBC_RDR8:
				RecordTemp(asBC_SWORDARG0(InstBC), asCDataType::CreatePrimitive(ttInt64, false));
				break;
			default:
			{
				const asEBCType BcType = asBCInfo[Op].type;
				if (BcType == asBCTYPE_wW_ARG || BcType == asBCTYPE_rW_ARG
					|| BcType == asBCTYPE_wW_DW_ARG || BcType == asBCTYPE_rW_DW_ARG
					|| BcType == asBCTYPE_wW_W_ARG
					|| BcType == asBCTYPE_rW_PTR_ARG || BcType == asBCTYPE_wW_PTR_ARG)
				{
					RecordTemp(asBC_SWORDARG0(InstBC), asCDataType::CreatePrimitive(ttInt, false));
				}
				else if (BcType == asBCTYPE_wW_QW_ARG || BcType == asBCTYPE_rW_QW_ARG)
				{
					RecordTemp(asBC_SWORDARG0(InstBC), asCDataType::CreatePrimitive(ttInt64, false));
				}
				else if (BcType == asBCTYPE_wW_rW_ARG || BcType == asBCTYPE_rW_rW_ARG
					|| BcType == asBCTYPE_wW_rW_DW_ARG)
				{
					RecordTemp(asBC_SWORDARG0(InstBC), asCDataType::CreatePrimitive(ttInt, false));
					RecordTemp(asBC_SWORDARG1(InstBC), asCDataType::CreatePrimitive(ttInt, false));
				}
				else if (BcType == asBCTYPE_wW_rW_rW_ARG)
				{
					RecordTemp(asBC_SWORDARG0(InstBC), asCDataType::CreatePrimitive(ttInt, false));
					RecordTemp(asBC_SWORDARG1(InstBC), asCDataType::CreatePrimitive(ttInt, false));
					RecordTemp(asBC_SWORDARG2(InstBC), asCDataType::CreatePrimitive(ttInt, false));
				}
				break;
			}
			}
		}

		TArray<int32> SortedOffsets;
		SynthesizedTemporaries.GetKeys(SortedOffsets);
		SortedOffsets.Sort();
		for (int32 Offset : SortedOffsets)
		{
			RepresentStackVariable(Offset, SynthesizedTemporaries[Offset], asCString());
		}
	}

	const TCHAR* RawEntryComment = JIT->bEmitProviderEntryLinkage
		? TEXT("{RAW_ENTRY_COMMENT}") : TEXT("");
	FunctionHead = FString(RawEntryComment)
		+ FString::Printf(TEXT("%s %s(FScriptExecution& Execution%s)\n{\n"), *FunctionReturnType, *FunctionName, *CppEntryInArgs)
		+ FunctionHead;
	FunctionDecl = FString::Printf(TEXT("%s %s(FScriptExecution& Execution%s)"), *FunctionReturnType, *FunctionName, *CppEntryInArgs);

	// Generate the stub entries
	FunctionFoot += TEXT("}\n");
	const TCHAR* EntryLinkage = JIT->bEmitProviderEntryLinkage
		? TEXT("") : TEXT("static ");
	if (JIT->bEmitProviderEntryLinkage)
	{
		FunctionFoot += TEXT("{VM_ENTRY_COMMENT}");
	}
	FunctionFoot += FString::Printf(TEXT("%svoid %s_VMEntry(FScriptExecution& Execution, asDWORD* l_fp, asQWORD* l_outValue)\n{\n"), EntryLinkage, *FunctionName);
	FunctionFoot += FString::Printf(TEXT("\t%s%s(Execution%s);\n"), *VMEntryAssignment, *FunctionName, *VMEntryOutArgs);
	FunctionFoot += VMEntryFooter;
	FunctionFoot += TEXT("}\n");

	if (bParmsEntryValid)
	{
		if (JIT->bEmitProviderEntryLinkage)
		{
			FunctionFoot += TEXT("{PARMS_ENTRY_COMMENT}");
		}
		FunctionFoot += FString::Printf(TEXT("%svoid %s_ParmsEntry(FScriptExecution& Execution, void* Object, void* Parms)\n{\n"), EntryLinkage, *FunctionName);
		FunctionFoot += ParmsEntryHeader;
		FunctionFoot += FString::Printf(TEXT("\t%s%s(Execution%s);\n"), *ParmsEntryAssignment, *FunctionName, *ParmsEntryOutArgs);
		FunctionFoot += ParmsEntryFooter;
		FunctionFoot += TEXT("}\n");
	}
}

void FStaticJITContext::NewInstruction()
{
	auto& Instr = Instructions[CurrentInstructionIndex];
	if (Instr.Label.Len() != 0)
	{
		MaterializeWholeStack();

		// Don't allow any use of the value register after landing a jump,
		// since it will have been optimized away by the jump instruction
		//MaterializeValueRegister();
		if (Instr.bHasMultipleValueRegisterStates)
		{
			ValueRegisterState = EValueRegisterState::Indeterminate;
		}
		else if (ValueRegisterState != EValueRegisterState::Indeterminate)
		{
			if (ValueRegisterState != Instr.ValueRegisterStateFromJump)
				ValueRegisterState = EValueRegisterState::Indeterminate;
		}
		else
		{
			ValueRegisterState = Instr.ValueRegisterStateFromJump;
		}

		LocalStackOffset = Instr.StackOffsetBeforeInstr;
		Line("{0}:", Instr.Label);
	}
	else if (!Instr.bJumpPartOfSwitch)
	{
		check(Instr.bMarked);
		check(Instr.StackOffsetBeforeInstr == LocalStackOffset);
	}

	// If this instruction modifies any variables that we've pushed to the stack before,
	// make sure those parts of the stack are materialized
	auto BCInstr = (asEBCInstr)*(asBYTE*)Instr.BC;
	const auto& BCInfo = asBCInfo[BCInstr];
	if((BCInfo.type == asBCTYPE_wW_rW_rW_ARG ||
		BCInfo.type == asBCTYPE_wW_rW_ARG    ||
		BCInfo.type == asBCTYPE_wW_rW_DW_ARG ||
		BCInfo.type == asBCTYPE_wW_ARG       ||
		BCInfo.type == asBCTYPE_wW_W_ARG     ||
		BCInfo.type == asBCTYPE_wW_DW_ARG    ||
		BCInfo.type == asBCTYPE_wW_QW_ARG))
	{
		int VariableOffset = asBC_SWORDARG0(Instr.BC);
		MaterializePushedVariableAtOffset(VariableOffset);
	}

	// If this instruction has the potential to modify anything volatile, materialize
	// the parts of the stack that could be edited by it
	if (Instr.Bytecode->CanModifyStackVolatiles(*this))
	{
		MaterializeStackVolatiles();
	}
}

bool FStaticJITContext::IsPartOfSwitch()
{
	return Instructions[CurrentInstructionIndex].bJumpPartOfSwitch;
}

void FStaticJITContext::AddLabel(int32 RelativeBCOffset, bool bConditional)
{
	asDWORD* TargetBC = BC + RelativeBCOffset;
	for (int32 i = 0, Count = Instructions.Num(); i < Count; ++i)
	{
		auto& TargetInstr = Instructions[i];
		if (TargetInstr.BC == TargetBC)
		{
			Instructions[CurrentInstructionIndex].JumpTargets.Add(i);
			Instructions[CurrentInstructionIndex].bIsConditionalJump = bConditional;
			TargetInstr.ReceivedJumps.Add(CurrentInstructionIndex);

			if (TargetInstr.Label.Len() == 0)
			{
				TargetInstr.Label = JIT->GetUniqueLabelName(
					*File, ScriptFunction,
					LexToString((int)(TargetBC - BC_FunctionStart)));
			}
			return;
		}
	}

	checkf(false, TEXT("Couldn't find instruction to jump to for label."));
}

FStaticJITContext::FInstruction& FStaticJITContext::GetLabelInstruction(int32 RelativeBCOffset)
{
	auto& CurrentInstr = Instructions[CurrentInstructionIndex];
	asDWORD* TargetBC = BC + RelativeBCOffset;
	for (int32 i = 0, Count = CurrentInstr.JumpTargets.Num(); i < Count; ++i)
	{
		auto& TargetInstr = Instructions[CurrentInstr.JumpTargets[i]];
		if (TargetInstr.BC == TargetBC)
		{
			return TargetInstr;
		}
	}

	check(false);
	return Instructions[0];
}

void FStaticJITContext::Jump(FInstruction& TargetInstruction)
{
	check(FloatingStackExpressions.Num() == 0);
	check(LocalStackOffset == TargetInstruction.StackOffsetBeforeInstr);

	if (ValueRegisterState != EValueRegisterState::Indeterminate)
	{
		if (TargetInstruction.ValueRegisterStateFromJump == EValueRegisterState::Indeterminate)
			TargetInstruction.ValueRegisterStateFromJump = ValueRegisterState;
		else if (TargetInstruction.ValueRegisterStateFromJump != ValueRegisterState)
			TargetInstruction.bHasMultipleValueRegisterStates = true;
	}
	else
	{
		TargetInstruction.bHasMultipleValueRegisterStates = true;
	}

	Line("goto {0};", TargetInstruction.Label);
}

void FStaticJITContext::ReturnEmptyValue()
{
	if (bReturnValueDirectly)
		Line("return {};");
	else
		Line("return;");
}

void MarkLiveObjectsForExceptionCleanup(FStaticJITContext& Context, bool bAfterCurrentOp, TArray<int, TInlineAllocator<64>>& liveObjects)
{
	// Destruct any objects that are alive at this point in the bytecode
	asDWORD* CleanupBC = Context.BC;
	if (bAfterCurrentOp)
	{
		// Move to next instruction for determining object live status
		CleanupBC = Context.GetNextBC(CleanupBC);
	}

	asUINT bcPos = CleanupBC - Context.BC_FunctionStart;

	auto& objVariableInfo = Context.ScriptFunction->scriptData->objVariableInfo;
	auto& objVariablePos = Context.ScriptFunction->scriptData->objVariablePos;

	liveObjects.SetNumZeroed(objVariablePos.GetLength());
	for( int n = 0; n < (int)objVariableInfo.GetLength(); n++ )
	{
		// Find the first variable info with a larger position than the current
		// As the variable info are always placed on the instruction right after the
		// one that initialized or freed the object, the current position needs to be
		// considered as valid.
		if( objVariableInfo[n].programPos > bcPos )
		{
			// We've determined how far the execution ran, now determine which variables are alive
			for( --n; n >= 0; n-- )
			{
				switch( objVariableInfo[n].option )
				{
				case asOBJ_UNINIT: // Object was destroyed
					{
						// TODO: optimize: This should have been done by the compiler already
						// Which variable is this?
						asUINT var = 0;
						for (asUINT v = 0; v < objVariablePos.GetLength(); v++)
						{
							if (objVariablePos[v] == objVariableInfo[n].variableOffset)
							{
								var = v;
								break;
							}
						}

						liveObjects[var] -= 1;
					}
					break;
				case asOBJ_INIT: // Object was created
					{
						// Which variable is this?
						asUINT var = 0;
						for (asUINT v = 0; v < objVariablePos.GetLength(); v++)
						{
							if (objVariablePos[v] == objVariableInfo[n].variableOffset)
							{
								var = v;
								break;
							}
						}
						liveObjects[var] += 1;
					}
					break;
				case asBLOCK_BEGIN: // Start block
					// We should ignore start blocks, since it just means the
					// program was within the block when the exception ocurred
					break;
				case asBLOCK_END: // End block
					// We need to skip the entire block, as the objects created
					// and destroyed inside this block are already out of scope
					{
						int nested = 1;
						while( nested > 0 )
						{
							int option = objVariableInfo[--n].option;
							if( option == 3 )
								nested++;
							if( option == 2 )
								nested--;
						}
					}
					break;
				}
			}

			// We're done with the investigation
			break;
		}
	}
}

void FStaticJITContext::ExceptionCleanupAndReturn(bool bAfterCurrentOp, bool bSetNullptrException)
{
	auto& objVariablePos = ScriptFunction->scriptData->objVariablePos;

	TArray<int, TInlineAllocator<64>> liveObjects;
	MarkLiveObjectsForExceptionCleanup(*this, bAfterCurrentOp, liveObjects);

	// Determine which variables need cleanup
	FExceptionCleanup Cleanup;

	for( asUINT n = 0; n < objVariablePos.GetLength(); n++ )
	{
		int pos = objVariablePos[n];
		if( n < ScriptFunction->scriptData->objVariablesOnHeap )
		{
			continue;
		}
		else
		{
			// Only destroy the object if it is truly alive
			if( liveObjects[n] > 0 )
			{
				auto* objType = (asCObjectType*)ScriptFunction->scriptData->objVariableTypes[n];
				if (objType == nullptr || objType->beh.destruct == 0)
					continue;

				Cleanup.Positions.Add(pos);
				Cleanup.Types.Add(objType);
			}
		}
	}

	// If we don't have any cleanup to do, just return
	if (Cleanup.Positions.Num() == 0)
	{
		if (bSetNullptrException)
			Line("SCRIPT_NULL_POINTER_EXCEPTION();");
		ReturnEmptyValue();
		return;
	}

	// Check if we have an existing cleanup label for this
	for (auto& ExistingLabel : ExceptionCleanupLabels)
	{
		if (ExistingLabel.Positions == Cleanup.Positions
			&& ExistingLabel.Types == Cleanup.Types)
		{
			if (bSetNullptrException)
				ExistingLabel.bCalledAddNullptrException = true;
			else
				ExistingLabel.bCalledWithoutAddNullptrException = true;

			Line("goto {0};", ExistingLabel.Label);
			return;
		}
	}

	// Create a new cleanup label
	Cleanup.Label = JIT->GetUniqueLabelName(
		*File, ScriptFunction,
		FString::Printf(TEXT("EXCEPTION_%d"), ExceptionCleanupLabels.Num()));
	if (bSetNullptrException)
		Cleanup.bCalledAddNullptrException = true;
	else
		Cleanup.bCalledWithoutAddNullptrException = true;
	ExceptionCleanupLabels.Add(Cleanup);

	Line("goto {0};", Cleanup.Label);
}

void FStaticJITContext::WriteOutFunction()
{
	File->Content.Add(FunctionHead);

	for (auto& StateVar : StateVars)
		File->Content.Add(FString::Printf(TEXT("%s %s;\n"), *StateVar.Type, *StateVar.Name));

	if (ParmStructSize != 0 || bParmIsExecuted)
		File->Content.Add(FString::Printf(TEXT("alignas(16) asBYTE l_ParmStruct[%d];\n"), FMath::Max(ParmStructSize, 1)));

	TArray<FEntryContent> ActualContent = MoveTemp(FunctionContent);
	FunctionContent.Empty();

	int32 Index = 0;
	int32 Count = ActualContent.Num();

	for (; Index < Count; ++Index)
	{
		const FEntryContent& Entry = ActualContent[Index];
		switch(Entry.Type)
		{
		case EEntryType::Line:
			File->Content.Add(Entry.Line + TEXT("\n"));
		break;
		}
	}
	File->Content.Add(FunctionFoot);

	check(FunctionContent.Num() == 0);
	FunctionHead.Empty();
	FunctionFoot.Empty();
	FunctionContent.Empty();
	StateVars.Empty();
}

FString FStaticJITContext::BCConstant_QWord()
{
	return FString::Printf(TEXT("(asQWORD)0x%llxu"), asBC_PTRARG(BC));
}

FString FStaticJITContext::BCConstant_DWord(int32 Offset)
{
	return FString::Printf(TEXT("(asDWORD)0x%xu"), asBC_DWORDARG(BC + Offset));
}

inline FString GetSymbolNameForObjectType(asCTypeInfo* TypeInfo)
{
	int32 SubTypes = TypeInfo->GetSubTypeCount();
	if (SubTypes == 0)
		return ANSI_TO_TCHAR(TypeInfo->name.AddressOf());

	FString SymbolName = ANSI_TO_TCHAR(TypeInfo->name.AddressOf());
	for (int32 i = 0; i < SubTypes; ++i)
	{
		SymbolName += TEXT("_");
		SymbolName += ANSI_TO_TCHAR(
			TypeInfo->GetEngine()->GetTypeDeclaration(
				TypeInfo->GetSubTypeId(i), false
			)
		);
	}
	return SymbolName;
}

namespace
{
	static void SetStableProviderReferenceError(
		FAngelscriptBytecodeJIT& JIT,
		const asCScriptFunction* Caller,
		const TCHAR* UseKind,
		const FStringView Target)
	{
		if (JIT.StableProviderReferenceError.IsEmpty())
		{
			JIT.StableProviderReferenceError = FString::Printf(
				TEXT("Provider generation has no stable %s slot for caller '%s' and target '%.*s'."),
				UseKind,
				Caller != nullptr
					? ANSI_TO_TCHAR(Caller->GetDeclaration()) : TEXT("<null>"),
				Target.Len(), Target.GetData());
		}
	}

	static bool TryBuildStableProviderTypeReference(
		const FAngelscriptBytecodeJIT& JIT,
		asITypeInfo* TypeInfo,
		FAngelscriptArtifactReference& OutReference,
		bool& bOutHasCompleteAbi)
	{
		OutReference = {};
		bOutHasCompleteAbi = false;
		asCTypeInfo* const Type = static_cast<asCTypeInfo*>(TypeInfo);
		if (Type == nullptr)
		{
			return false;
		}
		if (Type->module == nullptr)
		{
			bOutHasCompleteAbi =
				FAngelscriptCacheEnvironmentIdentity::TryBuildTypeReference(
					*Type, OutReference);
			return bOutHasCompleteAbi;
		}

		const FAngelscriptStableModuleKey* const ModuleKey =
			JIT.StableProviderModuleKeys.Find(Type->module);
		FAngelscriptStableTypeKey TypeKey;
		if (ModuleKey == nullptr
			|| !FAngelscriptCacheStableSymbolIdentity::TryBuildLocalTypeKey(
				*ModuleKey, *Type, TypeKey))
		{
			return false;
		}
		OutReference.Kind = EAngelscriptArtifactReferenceKind::ScriptType;
		OutReference.StableKey = TypeKey.Hash;
		return true;
	}

	static bool TryBuildStableProviderGlobalReference(
		const FAngelscriptBytecodeJIT& JIT,
		void* GlobalStorage,
		FAngelscriptArtifactReference& OutReference,
		bool& bOutHasCompleteAbi)
	{
		OutReference = {};
		bOutHasCompleteAbi = false;
		if (GlobalStorage == nullptr || JIT.Engine == nullptr)
		{
			return false;
		}

		const asCGlobalProperty* Property =
			FindGlobalPropertyByStorage(*JIT.Engine, GlobalStorage);
		if (Property == nullptr)
		{
			const FString& Literal = *static_cast<const FString*>(GlobalStorage);
			OutReference =
				FAngelscriptJITReferenceDescriptorBuilder::ForStringLiteral(Literal);
			bOutHasCompleteAbi = true;
			return OutReference.IsValid() && !OutReference.ExpectedAbi.IsZero();
		}
		FAngelscriptStableModuleKey ResolvedModuleKey;
		if (Property->module != nullptr)
		{
			const FAngelscriptStableModuleKey* const ModuleKey =
				JIT.StableProviderModuleKeys.Find(Property->module);
			if (ModuleKey == nullptr)
			{
				return false;
			}
			ResolvedModuleKey = *ModuleKey;
		}
		const char* const CanonicalType = JIT.Engine->GetTypeDeclaration(
			JIT.Engine->GetTypeIdFromDataType(Property->type), true);
		if (CanonicalType == nullptr)
		{
			return false;
		}
		FAngelscriptGlobalIdentityDescriptor Identity;
		Identity.ModuleKey = ResolvedModuleKey;
		Identity.Namespace = Property->nameSpace != nullptr
			? UTF8_TO_TCHAR(Property->nameSpace->name.AddressOf()) : FString();
		Identity.Kind = EAngelscriptArtifactEntityKind::GlobalVariable;
		Identity.Name = UTF8_TO_TCHAR(Property->name.AddressOf());
		Identity.CanonicalType = UTF8_TO_TCHAR(CanonicalType);
		OutReference.Kind = EAngelscriptArtifactReferenceKind::ScriptGlobal;
		OutReference.StableKey =
			FAngelscriptArtifactIdentityBuilder::BuildGlobalKey(Identity).Hash;
		return !OutReference.StableKey.IsZero();
	}

	static bool TryBuildStableProviderPropertyReference(
		const FAngelscriptBytecodeJIT& JIT,
		const asCTypeInfo* OwnerType,
		const asCObjectProperty* Property,
		FAngelscriptArtifactReference& OutReference)
	{
		OutReference = {};
		const FAngelscriptStableModuleKey* const ModuleKey = OwnerType != nullptr
			? JIT.StableProviderModuleKeys.Find(OwnerType->module) : nullptr;
		FAngelscriptStableTypeKey OwnerTypeKey;
		if (ModuleKey == nullptr || Property == nullptr
			|| !FAngelscriptCacheStableSymbolIdentity::TryBuildLocalTypeKey(
				*ModuleKey, *OwnerType, OwnerTypeKey))
		{
			return false;
		}
		const asCString CanonicalType = Property->type.Format(
			OwnerType->nameSpace, false, false);
		FAngelscriptPropertyIdentityDescriptor Identity;
		Identity.OwnerTypeKey = OwnerTypeKey;
		Identity.Kind = EAngelscriptArtifactEntityKind::Property;
		Identity.Name = UTF8_TO_TCHAR(Property->name.AddressOf());
		Identity.CanonicalType = UTF8_TO_TCHAR(CanonicalType.AddressOf());
		OutReference.Kind = EAngelscriptArtifactReferenceKind::ScriptProperty;
		OutReference.StableKey =
			FAngelscriptArtifactIdentityBuilder::BuildPropertyKey(Identity).Hash;
		return !OutReference.StableKey.IsZero();
	}

	static bool TryBuildStableProviderImportReference(
		const FAngelscriptBytecodeJIT& JIT,
		const asCScriptFunction* Signature,
		FAngelscriptArtifactReference& OutReference)
	{
		OutReference = {};
		const asCModule* const ConsumerModule = Signature != nullptr
			? Signature->module : nullptr;
		const FAngelscriptStableModuleKey* const ConsumerModuleKey =
			ConsumerModule != nullptr
				? JIT.StableProviderModuleKeys.Find(
					const_cast<asCModule*>(ConsumerModule))
				: nullptr;
		if (Signature == nullptr || ConsumerModule == nullptr
			|| ConsumerModuleKey == nullptr
			|| Signature->funcType != asFUNC_IMPORTED
			|| (Signature->id & FUNC_IMPORTED) == 0)
		{
			return false;
		}

		const sBindInfo* Match = nullptr;
		for (asUINT ImportIndex = 0;
			ImportIndex < ConsumerModule->bindInformations.GetLength();
			++ImportIndex)
		{
			const sBindInfo* const Candidate =
				ConsumerModule->bindInformations[ImportIndex];
			if (Candidate != nullptr
				&& Candidate->importedFunctionSignature == Signature)
			{
				if (Match != nullptr)
				{
					return false;
				}
				Match = Candidate;
			}
		}
		if (Match == nullptr || Match->importFromModule.GetLength() == 0)
		{
			return false;
		}

		OutReference = FAngelscriptJITReferenceDescriptorBuilder::ForImportSlot(
			*ConsumerModuleKey,
			UTF8_TO_TCHAR(Signature->GetNamespace()),
			UTF8_TO_TCHAR(Signature->GetDeclaration(false, false, false)),
			UTF8_TO_TCHAR(Match->importFromModule.AddressOf()));
		return OutReference.IsValid() && !OutReference.ExpectedAbi.IsZero();
	}
}

FString FStaticJITContext::ReferenceFunction(asCScriptFunction* Function)
{
	if (Function != nullptr && Function->funcType == asFUNC_IMPORTED)
	{
		FAngelscriptArtifactReference Reference;
		const bool bBuilt = TryBuildStableProviderImportReference(
			*JIT, Function, Reference);
		const TOptional<uint32> SlotIndex = bBuilt
			? JIT->FindStableProviderReferenceSlot(
				ScriptFunction, Reference, true)
			: TOptional<uint32>();
		if (!SlotIndex.IsSet())
		{
			SetStableProviderReferenceError(
				*JIT, ScriptFunction, TEXT("ScriptImport slot"),
				FStringView(ANSI_TO_TCHAR(Function->GetDeclaration())));
			return TEXT("nullptr");
		}
		return FString::Printf(
			TEXT("FAngelscriptJITGeneratedReferenceAccess::GetScriptFunction(Execution, %uu)"),
			SlotIndex.GetValue());
	}

	if (Function != nullptr && Function->funcType != asFUNC_SCRIPT && Function->module == nullptr)
	{
		if (Function->objectType != nullptr
			&& (Function->objectType->module != nullptr
				|| (Function->objectType->flags & asOBJ_SCRIPT_OBJECT) != 0))
		{
			const int FuncId = Function->GetId();
			const FString TypeExpr = ReferenceTypeInfo(Function->objectType);
			if (FuncId == Function->objectType->beh.construct)
			{
				return FString::Printf(
					TEXT("SCRIPT_ENGINE->GetScriptFunction(((asCObjectType*)%s)->beh.construct)"),
					*TypeExpr);
			}
			if (FuncId == Function->objectType->beh.destruct)
			{
				return FString::Printf(
					TEXT("SCRIPT_ENGINE->GetScriptFunction(((asCObjectType*)%s)->beh.destruct)"),
					*TypeExpr);
			}
			if (FuncId == Function->objectType->beh.copy)
			{
				return FString::Printf(
					TEXT("SCRIPT_ENGINE->GetScriptFunction(((asCObjectType*)%s)->beh.copy)"),
					*TypeExpr);
			}
			if (FuncId == Function->objectType->beh.copyconstruct)
			{
				return FString::Printf(
					TEXT("SCRIPT_ENGINE->GetScriptFunction(((asCObjectType*)%s)->beh.copyconstruct)"),
					*TypeExpr);
			}
			for (asUINT CtorIdx = 0; CtorIdx < Function->objectType->beh.constructors.GetLength(); ++CtorIdx)
			{
				if (FuncId == Function->objectType->beh.constructors[CtorIdx])
				{
					return FString::Printf(
						TEXT("SCRIPT_ENGINE->GetScriptFunction(((asCObjectType*)%s)->beh.constructors[%u])"),
						*TypeExpr, CtorIdx);
				}
			}
			if (FuncId == Function->objectType->beh.factory)
			{
				return FString::Printf(
					TEXT("SCRIPT_ENGINE->GetScriptFunction(((asCObjectType*)%s)->beh.factory)"),
					*TypeExpr);
			}
			if (FuncId == Function->objectType->beh.copyfactory)
			{
				return FString::Printf(
					TEXT("SCRIPT_ENGINE->GetScriptFunction(((asCObjectType*)%s)->beh.copyfactory)"),
					*TypeExpr);
			}
			for (asUINT FactIdx = 0; FactIdx < Function->objectType->beh.factories.GetLength(); ++FactIdx)
			{
				if (FuncId == Function->objectType->beh.factories[FactIdx])
				{
					return FString::Printf(
						TEXT("SCRIPT_ENGINE->GetScriptFunction(((asCObjectType*)%s)->beh.factories[%u])"),
						*TypeExpr, FactIdx);
				}
			}
			for (asUINT MethIdx = 0; MethIdx < Function->objectType->methods.GetLength(); ++MethIdx)
			{
				if (FuncId == Function->objectType->methods[MethIdx])
				{
					return FString::Printf(
						TEXT("SCRIPT_ENGINE->GetScriptFunction(((asCObjectType*)%s)->methods[%u])"),
						*TypeExpr, MethIdx);
				}
			}
			for (asUINT MetaIdx = 0; MetaIdx < Function->objectType->metadataBehaviours.GetLength(); ++MetaIdx)
			{
				if (Function->objectType->metadataBehaviours[MetaIdx].function == Function)
				{
					return FString::Printf(
						TEXT("(((asCObjectType*)%s)->metadataBehaviours[%u].function)"),
						*TypeExpr, MetaIdx);
				}
			}
		}

		FAngelscriptArtifactReference Reference;
		const bool bBuilt =
			FAngelscriptCacheEnvironmentIdentity::TryBuildFunctionReference(
				*Function, Reference);
		const TOptional<uint32> SlotIndex = bBuilt
			? JIT->FindStableProviderReferenceSlot(
				ScriptFunction, Reference, true)
			: TOptional<uint32>();
		if (!SlotIndex.IsSet())
		{
			const FString DiagTarget = FString::Printf(
				TEXT("%s [bBuilt=%d funcType=%d id=%d objType=%s objMod=%p flags=0x%x behCtor=%d numCtors=%u]"),
				ANSI_TO_TCHAR(Function->GetDeclaration()),
				bBuilt ? 1 : 0,
				(int32)Function->funcType,
				Function->GetId(),
				Function->objectType != nullptr ? ANSI_TO_TCHAR(Function->objectType->GetName()) : TEXT("<null>"),
				Function->objectType != nullptr ? Function->objectType->module : nullptr,
				Function->objectType != nullptr ? Function->objectType->flags : 0u,
				Function->objectType != nullptr ? Function->objectType->beh.construct : -1,
				Function->objectType != nullptr ? Function->objectType->beh.constructors.GetLength() : 0u);
			SetStableProviderReferenceError(
				*JIT, ScriptFunction,
				TEXT("EnvironmentSymbol function object"),
				DiagTarget);
			return TEXT("nullptr");
		}
		return FString::Printf(
			TEXT("FAngelscriptJITGeneratedReferenceAccess::GetScriptFunction(Execution, %uu)"),
			SlotIndex.GetValue());
	}

	const TMap<asCScriptFunction*, uint32>* const FunctionSlots =
		JIT->StableProviderFunctionReferenceSlots.Find(ScriptFunction);
	const uint32* const SlotIndex = FunctionSlots != nullptr
		&& Function != nullptr ? FunctionSlots->Find(Function) : nullptr;
	if (SlotIndex == nullptr)
	{
		SetStableProviderReferenceError(
			*JIT, ScriptFunction, TEXT("ScriptFunction"),
			Function != nullptr
				? FStringView(ANSI_TO_TCHAR(Function->GetDeclaration()))
				: FStringView(TEXT("<null>")));
		return TEXT("nullptr");
	}
	return FString::Printf(
		TEXT("FAngelscriptJITGeneratedReferenceAccess::GetScriptFunction(Execution, %uu)"),
		*SlotIndex);

}
FString FStaticJITContext::ReferenceSystemFunctionPointer(asCScriptFunction* Function)
{
	FAngelscriptArtifactReference Reference;
	const bool bBuilt = Function != nullptr
		&& FAngelscriptCacheEnvironmentIdentity::TryBuildFunctionReference(
			*Function, Reference);
	const TOptional<uint32> SlotIndex = bBuilt
		? JIT->FindStableProviderReferenceSlot(
			ScriptFunction, Reference, true) : TOptional<uint32>();
	if (!SlotIndex.IsSet())
	{
		SetStableProviderReferenceError(
			*JIT, ScriptFunction, TEXT("EnvironmentSymbol function"),
			Function != nullptr
				? FStringView(ANSI_TO_TCHAR(Function->GetDeclaration()))
				: FStringView(TEXT("<null>")));
		return TEXT("asSFuncPtr()");
	}
	return FString::Printf(
		TEXT("FAngelscriptJITGeneratedReferenceAccess::GetSystemFunctionPointer(Execution, %uu)"),
		SlotIndex.GetValue());

}
FString FStaticJITContext::ReferenceTypeInfo(asITypeInfo* TypeInfo)
{
	FAngelscriptArtifactReference Reference;
	bool bHasCompleteAbi = false;
	const bool bBuilt = TryBuildStableProviderTypeReference(
		*JIT, TypeInfo, Reference, bHasCompleteAbi);
	const TOptional<uint32> SlotIndex = bBuilt
		? JIT->FindStableProviderReferenceSlot(
			ScriptFunction, Reference, bHasCompleteAbi)
		: TOptional<uint32>();
	if (!SlotIndex.IsSet())
	{
		SetStableProviderReferenceError(
			*JIT, ScriptFunction, TEXT("type"),
			TypeInfo != nullptr
				? FStringView(UTF8_TO_TCHAR(TypeInfo->GetName()))
				: FStringView(TEXT("<null>")));
		return TEXT("nullptr");
	}
	return FString::Printf(
		TEXT("FAngelscriptJITGeneratedReferenceAccess::GetTypeInfo(Execution, %uu)"),
		SlotIndex.GetValue());

}
FString FStaticJITContext::ReferenceTypeSize(asITypeInfo* TypeInfo)
{
	if (!JIT->IsTypePotentiallyDifferent(TypeInfo))
		return FString::Printf(TEXT("%d"), TypeInfo->GetSize());

	asCObjectType* ObjectType = CastToObjectType((asCTypeInfo*)TypeInfo);
	if (ObjectType != nullptr)
	{
		auto ComputedOffsets = JIT->GetComputedOffsets(ObjectType);
		if (ComputedOffsets.IsValid() && (ComputedOffsets->bCanHardcodeSize || ComputedOffsets->bHasComputedSize))
		{
			FString SizeExpr;

			if (ComputedOffsets->bCanHardcodeSize)
			{
				SizeExpr = FString::Printf(TEXT("%d"), ComputedOffsets->HardcodedSize);
			}
			else if (ComputedOffsets->bHasComputedSize)
			{
				SizeExpr = ComputedOffsets->ComputedSizeVariable;

				if (!ComputedOffsets->ContainingSharedHeader.IsEmpty())
					File->SharedHeaderDependencies.Add(ComputedOffsets->ContainingSharedHeader);
				if (!ComputedOffsets->AdditionalHeader.IsEmpty())
					File->Headers.Add(ComputedOffsets->AdditionalHeader);
			}
			return SizeExpr;
		}
	}

	return FString::Printf(TEXT("%s->size"), *ReferenceTypeInfo(TypeInfo));
}

FString FStaticJITContext::ReferenceTypeAlignment(asITypeInfo* TypeInfo)
{
	if (!JIT->IsTypePotentiallyDifferent(TypeInfo))
		return FString::Printf(TEXT("%d"), TypeInfo->alignment);

	asCObjectType* ObjectType = CastToObjectType((asCTypeInfo*)TypeInfo);
	if (ObjectType != nullptr)
	{
		auto ComputedOffsets = JIT->GetComputedOffsets(ObjectType);
		if (ComputedOffsets.IsValid() && (ComputedOffsets->bCanHardcodeSize || ComputedOffsets->bHasComputedSize))
		{
			FString AlignmentExpr;

			if (ComputedOffsets->bCanHardcodeSize)
			{
				AlignmentExpr = FString::Printf(TEXT("%d"), ComputedOffsets->HardcodedAlignment);
			}
			else if (ComputedOffsets->bHasComputedSize)
			{
				AlignmentExpr = ComputedOffsets->ComputedAlignmentVariable;

				if (!ComputedOffsets->ContainingSharedHeader.IsEmpty())
					File->SharedHeaderDependencies.Add(ComputedOffsets->ContainingSharedHeader);
				if (!ComputedOffsets->AdditionalHeader.IsEmpty())
					File->Headers.Add(ComputedOffsets->AdditionalHeader);
			}
			return AlignmentExpr;
		}
	}

	return FString::Printf(TEXT("%s->alignment"), *ReferenceTypeInfo(TypeInfo));
}

FString FStaticJITContext::ReferenceObjectType(asITypeInfo* TypeInfo)
{
	check((TypeInfo->GetFlags() & (asOBJ_VALUE | asOBJ_REF)) != 0);
		FAngelscriptArtifactReference Reference;
	bool bHasCompleteAbi = false;
	const bool bBuilt = TryBuildStableProviderTypeReference(
		*JIT, TypeInfo, Reference, bHasCompleteAbi);
	const TOptional<uint32> SlotIndex = bBuilt
		? JIT->FindStableProviderReferenceSlot(
			ScriptFunction, Reference, bHasCompleteAbi)
		: TOptional<uint32>();
	if (!SlotIndex.IsSet())
	{
		SetStableProviderReferenceError(
			*JIT, ScriptFunction, TEXT("object type"),
			TypeInfo != nullptr
				? FStringView(UTF8_TO_TCHAR(TypeInfo->GetName()))
				: FStringView(TEXT("<null>")));
		return TEXT("nullptr");
	}
	return FString::Printf(
		TEXT("FAngelscriptJITGeneratedReferenceAccess::GetObjectType(Execution, %uu)"),
		SlotIndex.GetValue());

}
FString FStaticJITContext::ReferenceTypeId(asDWORD TypeId)
{
	if (TypeId <= asTYPEID_LAST_PRIMITIVE)
		return FString::Printf(TEXT("0x%x"), TypeId);

	auto* TypeInfo = GetEngine()->GetTypeInfoById(TypeId);

	asQWORD ExtraFlags = asQWORD(asDWORD(TypeId) & ~(asTYPEID_MASK_SEQNBR | asTYPEID_MASK_OBJECT));
	if (ExtraFlags != 0)
	{
		return FString::Printf(TEXT("(%s->typeId | 0x%x)"),
			*ReferenceTypeInfo(TypeInfo),
			ExtraFlags);
	}
	else
	{
		return FString::Printf(TEXT("%s->typeId"),
			*ReferenceTypeInfo(TypeInfo));
	}
}

FString FStaticJITContext::ReferenceGlobalVariable(void* GlobalVar)
{
		FAngelscriptArtifactReference Reference;
	bool bHasCompleteAbi = false;
	const bool bBuilt = TryBuildStableProviderGlobalReference(
		*JIT, GlobalVar, Reference, bHasCompleteAbi);
	const TOptional<uint32> SlotIndex = bBuilt
		? JIT->FindStableProviderReferenceSlot(
			ScriptFunction, Reference, bHasCompleteAbi)
		: TOptional<uint32>();
	if (!SlotIndex.IsSet())
	{
		SetStableProviderReferenceError(
			*JIT, ScriptFunction, TEXT("global storage"),
			Reference.IsValid()
				? FStringView(Reference.StableKey.ToHexString())
				: FStringView(TEXT("<unresolved>")));
		return TEXT("nullptr");
	}
	return FString::Printf(
		TEXT("FAngelscriptJITGeneratedReferenceAccess::GetGlobalStorage(Execution, %uu)"),
		SlotIndex.GetValue());

}
FString FStaticJITContext::ReferencePropertyOffset(short Offset, int TypeId)
{
	asCObjectType* ObjectType = (TypeId != 0 && GetEngine() != nullptr)
		? (asCObjectType*)GetEngine()->GetTypeInfoById(TypeId)
		: nullptr;
	if (ObjectType == nullptr)
	{
		return FString::Printf(TEXT("%d"), static_cast<int32>(Offset));
	}
	asCObjectType* InType = nullptr;
	asCObjectProperty* ASProperty = ObjectType->GetPropertyByOffset(Offset, &InType);
	if (ASProperty == nullptr || InType == nullptr)
	{
		return FString::Printf(TEXT("%d"), static_cast<int32>(Offset));
	}

	// Try to turn this into a C++ offsetof() expression
	FAngelscriptTypeUsage Usage = FAngelscriptTypeUsage::FromTypeId(InType->GetTypeId());
	if (Usage.IsValid())
	{
		UStruct* UnrealType = nullptr;
		if (auto* UnrealClass = Usage.GetClass())
			UnrealType = UnrealClass;
		else if (auto* UnrealStruct = Usage.GetUnrealStruct())
			UnrealType = UnrealStruct;

		FAngelscriptType::FCppForm CppForm;
		Usage.GetCppForm(CppForm);

		if (CppForm.CppType.Len() != 0 && UnrealType != nullptr)
		{
			// Find the FProperty that represents this
			for (TFieldIterator<FProperty> It(UnrealType); It; ++It)
			{
				FProperty* Property = *It;
				if (Property->GetOffset_ForUFunction() == Offset
					&& !Property->HasAnyPropertyFlags(CPF_NativeAccessSpecifierPrivate | CPF_NativeAccessSpecifierProtected)
					&& Property->HasAllPropertyFlags(CPF_NativeAccessSpecifierPublic))
				{
					FString ASName = ANSI_TO_TCHAR(ASProperty->name.AddressOf());
					if (Property->GetNameCPP().Equals(ASName, ESearchCase::IgnoreCase)
						&& !GTypesExcludedFromPropertyNativization.Contains(UnrealType->GetPathName()))
					{
						if (CppForm.CppHeader.Len() != 0)
							AddHeader(CppForm.CppHeader);
						CppForm.CppType.RemoveFromEnd(TEXT("*"));
						return FString::Printf(TEXT("offsetof(%s, %s)"), *CppForm.CppType, *ASName);
					}
				}
			}
		}
	}

	// Script structs always have their properties in the same place
	bool bPotentiallyDifferent = JIT->IsTypePotentiallyDifferent(InType);
	if (!bPotentiallyDifferent)
		return FString::Printf(TEXT("(short)%d"), Offset);

	// We might be able to use a computed offset instead of a stored one
	TSharedPtr<FAngelscriptBytecodeJIT::FComputedTypeOffsets> ComputedOffsets = JIT->GetComputedOffsets(InType);
	if (ComputedOffsets.IsValid())
	{
		FString PropertyName = ANSI_TO_TCHAR(ASProperty->name.AddressOf());
		FAngelscriptBytecodeJIT::FComputedPropertyOffset* PropOffset = ComputedOffsets->Properties.Find(PropertyName);
		if (PropOffset != nullptr)
		{
			FString OffsetExpr;
			if (PropOffset->bCanHardcodeOffset)
			{
				OffsetExpr = FString::Printf(TEXT("%d"), PropOffset->HardcodedOffset);
			}
			else
			{
				check(!ComputedOffsets->ContainingSharedHeader.IsEmpty());
				File->SharedHeaderDependencies.Add(ComputedOffsets->ContainingSharedHeader);

				if (!ComputedOffsets->AdditionalHeader.IsEmpty())
					File->Headers.Add(ComputedOffsets->AdditionalHeader);
				OffsetExpr = PropOffset->ComputedOffsetVariable;
			}

			return OffsetExpr;
		}
	}

		FAngelscriptArtifactReference Reference;
	const bool bBuilt = TryBuildStableProviderPropertyReference(
		*JIT, InType, ASProperty, Reference);
	const TOptional<uint32> SlotIndex = bBuilt
		? JIT->FindStableProviderReferenceSlot(
			ScriptFunction, Reference, false) : TOptional<uint32>();
	if (!SlotIndex.IsSet())
	{
		SetStableProviderReferenceError(
			*JIT, ScriptFunction, TEXT("property"),
			ASProperty != nullptr
				? FStringView(UTF8_TO_TCHAR(ASProperty->name.AddressOf()))
				: FStringView(TEXT("<null>")));
		return TEXT("0u");
	}
	return FString::Printf(
		TEXT("FAngelscriptJITGeneratedReferenceAccess::GetPropertyOffset(Execution, %uu)"),
		SlotIndex.GetValue());

}
FString FStaticJITContext::VArg(int32 ArgumentIndex)
{
	if (ArgumentIndex == 0)
	{
		return VAddress(asBC_SWORDARG0(BC));
	}
	else if (ArgumentIndex == 1)
	{
		return VAddress(asBC_SWORDARG1(BC));
	}
	else if (ArgumentIndex == 2)
	{
		return VAddress(asBC_SWORDARG2(BC));
	}
	else
	{
		check(false);
		return TEXT("");
	}
}

FString FStaticJITContext::VArg_Address(int32 ArgumentIndex)
{
	if (ArgumentIndex == 0)
	{
		return VAddress(asBC_SWORDARG0(BC));
	}
	else if (ArgumentIndex == 1)
	{
		return VAddress(asBC_SWORDARG1(BC));
	}
	else if (ArgumentIndex == 2)
	{
		return VAddress(asBC_SWORDARG2(BC));
	}
	else
	{
		check(false);
		return TEXT("");
	}
}

FString FStaticJITContext::VArg_Var(int32 ArgumentIndex)
{
	if (ArgumentIndex == 0)
	{
		return VVar(asBC_SWORDARG0(BC));
	}
	else if (ArgumentIndex == 1)
	{
		return VVar(asBC_SWORDARG1(BC));
	}
	else if (ArgumentIndex == 2)
	{
		return VVar(asBC_SWORDARG2(BC));
	}
	else
	{
		check(false);
		return TEXT("");
	}
}

FString FStaticJITContext::VArg_SignedVar(int32 ArgumentIndex)
{
	return FString::Printf(TEXT("((%s&)%s)"), *VArg_SignedTypename(ArgumentIndex), *VArg_Var(ArgumentIndex));
}

int32 FStaticJITContext::VArg_Offset(int32 ArgumentIndex)
{
	if (ArgumentIndex == 0)
	{
		return asBC_SWORDARG0(BC);
	}
	else if (ArgumentIndex == 1)
	{
		return asBC_SWORDARG1(BC);
	}
	else if (ArgumentIndex == 2)
	{
		return asBC_SWORDARG2(BC);
	}
	else
	{
		check(false);
		return 0;
	}
}

bool FStaticJITContext::VArg_IsConstant(int32 ArgumentIndex)
{
	int32 VariableOffset = VArg_Offset(ArgumentIndex);
	if (ScriptFunction->objectType != nullptr)
	{
		if (VariableOffset == 0)
			return true;
	}

	for (auto& Elem : LocalVariables)
	{
		if (Elem.Key == VariableOffset)
			return Elem.Value.bIsConstant;
	}

	return false;
}

FStaticJITContext::EVariableType FStaticJITContext::VArg_Type(int32 ArgumentIndex)
{
	int32 VariableOffset = VArg_Offset(ArgumentIndex);
	if (ScriptFunction->objectType != nullptr)
	{
		if (VariableOffset == 0)
			return EVariableType::Pointer;
	}

	for (auto& Elem : LocalVariables)
	{
		if (Elem.Key == VariableOffset)
			return Elem.Value.RepresentedType;
	}

	if (VariableOffset == (ScriptFunction->objectType != nullptr ? -2 : 0)
		&& ScriptFunction->returnType.GetTokenType() != ttVoid
		&& ScriptFunction->DoesReturnOnStack())
	{
		return ReturnVariableType;
	}

	checkf(false,
		TEXT("StaticJIT could not resolve VM variable type: function=%s bytecodeOffset=%d opcode=%d variableOffset=%d explicitVariables=%d objectVariables=%d temporaryVariables=%d localInventory=%d"),
		ScriptFunction != nullptr
			? UTF8_TO_TCHAR(ScriptFunction->GetDeclaration())
			: TEXT("<null>"),
		BC != nullptr && BC_FunctionStart != nullptr
			? static_cast<int32>(BC - BC_FunctionStart)
			: -1,
		BC != nullptr ? static_cast<int32>(GetInstr()) : -1,
		VariableOffset,
		ScriptFunction != nullptr && ScriptFunction->scriptData != nullptr
			? static_cast<int32>(ScriptFunction->scriptData->variables.GetLength())
			: -1,
		ScriptFunction != nullptr && ScriptFunction->scriptData != nullptr
			? static_cast<int32>(ScriptFunction->scriptData->objVariableTypes.GetLength())
			: -1,
		ScriptFunction != nullptr && ScriptFunction->scriptData != nullptr
			? static_cast<int32>(ScriptFunction->scriptData->temporaryVariables.GetLength())
			: -1,
		LocalVariables.Num());
	return EVariableType::Byte;
}

FString FStaticJITContext::VArg_LiteralTypename(int32 ArgumentIndex)
{
	int32 VariableOffset = VArg_Offset(ArgumentIndex);
	if (ScriptFunction->objectType != nullptr)
	{
		if (VariableOffset == 0)
			return LiteralObjectType;
	}

	for (auto& Elem : LocalVariables)
	{
		if (Elem.Key == VariableOffset)
			return Elem.Value.LiteralType;
	}

	if (VariableOffset == (ScriptFunction->objectType != nullptr ? -2 : 0)
		&& ScriptFunction->returnType.GetTokenType() != ttVoid
		&& ScriptFunction->DoesReturnOnStack())
	{
		return LiteralReturnType;
	}

	check(false);
	return TEXT("");
}

FString FStaticJITContext::VArg_SignedTypename(int32 ArgumentIndex)
{
	EVariableType Type = VArg_Type(ArgumentIndex);
	switch (Type)
	{
	case EVariableType::Byte:
		return TEXT("int8");
	case EVariableType::Word:
		return TEXT("int16");
	case EVariableType::DWord:
		return TEXT("int32");
	case EVariableType::QWord:
		return TEXT("int64");
	default:
		check(false);
		return TEXT("");
	}
}

bool FStaticJITContext::VArg_IsNumeric(int32 ArgumentIndex)
{
	EVariableType Type = VArg_Type(ArgumentIndex);
	switch (Type)
	{
	case EVariableType::Byte:
	case EVariableType::Word:
	case EVariableType::DWord:
	case EVariableType::QWord:
		return true;
	default:
		return false;
	}
}

bool FStaticJITContext::VArg_ContainsNonNullPtr(int32 ArgumentIndex)
{
	int32 VariableOffset = VArg_Offset(ArgumentIndex);
	if (bHasThisPointer && VariableOffset == 0)
		return true;

	for (auto& Elem : LocalVariables)
	{
		if (Elem.Key == VariableOffset)
		{
			if (Elem.Value.bIsReference)
				return true;
			return false;
		}
	}

	return false;
}

FString FStaticJITContext::VAddress(short VariableOffset)
{
	if (ScriptFunction->objectType != nullptr)
	{
		if (VariableOffset == 0)
			return TEXT("(&l_This)");
	}

	for (auto& Elem : LocalVariables)
	{
		if (Elem.Key == VariableOffset)
			return FString::Printf(TEXT("(&%s)"), *Elem.Value.LocalName);
	}

	if (VariableOffset == (ScriptFunction->objectType != nullptr ? -2 : 0)
		&& ScriptFunction->returnType.GetTokenType() != ttVoid
		&& ScriptFunction->DoesReturnOnStack())
	{
		check(bReturnOnStack);
		return TEXT("(&l_ReturnValue)");
	}

	checkf(false,
		TEXT("StaticJIT could not resolve VM variable address: function=%s bytecodeOffset=%d opcode=%d variableOffset=%d explicitVariables=%d objectVariables=%d temporaryVariables=%d localInventory=%d"),
		ScriptFunction != nullptr
			? UTF8_TO_TCHAR(ScriptFunction->GetDeclaration())
			: TEXT("<null>"),
		BC != nullptr && BC_FunctionStart != nullptr
			? static_cast<int32>(BC - BC_FunctionStart)
			: -1,
		BC != nullptr ? static_cast<int32>(GetInstr()) : -1,
		static_cast<int32>(VariableOffset),
		ScriptFunction != nullptr && ScriptFunction->scriptData != nullptr
			? static_cast<int32>(ScriptFunction->scriptData->variables.GetLength())
			: -1,
		ScriptFunction != nullptr && ScriptFunction->scriptData != nullptr
			? static_cast<int32>(ScriptFunction->scriptData->objVariableTypes.GetLength())
			: -1,
		ScriptFunction != nullptr && ScriptFunction->scriptData != nullptr
			? static_cast<int32>(ScriptFunction->scriptData->temporaryVariables.GetLength())
			: -1,
		LocalVariables.Num());
	return TEXT("void");
}

FString FStaticJITContext::VVar(short VariableOffset)
{
	if (ScriptFunction->objectType != nullptr)
	{
		if (VariableOffset == 0)
			return TEXT("l_This");
	}

	for (auto& Elem : LocalVariables)
	{
		if (Elem.Key == VariableOffset)
			return Elem.Value.LocalName;
	}

	if (VariableOffset == (ScriptFunction->objectType != nullptr ? -2 : 0)
		&& ScriptFunction->returnType.GetTokenType() != ttVoid
		&& ScriptFunction->DoesReturnOnStack())
	{
		check(bReturnOnStack);
		return TEXT("l_ReturnValue");
	}

	check(false);
	return TEXT("void");
}

void FStaticJITContext::Push(int32 DWords, EVariableType Type, const FString& Expression, bool bAssumeNonNull)
{
	LocalStackOffset -= DWords;
	check(LocalStackOffset >= 0);

	const ANSICHAR* StackType = (DWords == 1 ? "asDWORD" : "asQWORD");
	Line("value_assign_safe<{0}>(&l_stack[{1}], {2});", StackType, LocalStackOffset * 4, Expression);
}

void FStaticJITContext::PushVolatile(int32 DWords, EVariableType Type, const FString& Expression, bool bAssumeNonNull)
{
	LocalStackOffset -= DWords;
	check(LocalStackOffset >= 0);

	FStackExpression& Expr = FloatingStackExpressions.Emplace_GetRef();
	Expr.DWords = DWords;
	Expr.ValueType = Type;
	Expr.OffsetOnStack = LocalStackOffset;
	Expr.Expression = Expression;
	Expr.bIsVolatile = true;
}

FStaticJITContext::FStackExpression& FStaticJITContext::PushStatic(int32 DWords)
{
	LocalStackOffset -= DWords;
	check(LocalStackOffset >= 0);

	FStackExpression& Expr = FloatingStackExpressions.Emplace_GetRef();
	Expr.DWords = DWords;
	Expr.ValueType = DWords == 1 ? EVariableType::DWord : EVariableType::QWord;
	Expr.OffsetOnStack = LocalStackOffset;
	return Expr;
}

void FStaticJITContext::PushVArgValue(int32 DWords, int32 ArgumentIndex)
{
	LocalStackOffset -= DWords;
	check(LocalStackOffset >= 0);

	FStackExpression& Expr = FloatingStackExpressions.Emplace_GetRef();
	Expr.DWords = DWords;
	Expr.bIsVArgValue = true;
	Expr.VArgValueOffset = VArg_Offset(ArgumentIndex);
	Expr.OffsetOnStack = LocalStackOffset;
	Expr.ValueType = VArg_Type(ArgumentIndex);
	Expr.Expression = VArg_Var(ArgumentIndex);
	Expr.bGuaranteeNonNull = VArg_ContainsNonNullPtr(ArgumentIndex);
}

void FStaticJITContext::Pop(int32 DWords)
{
	for (int32 i = FloatingStackExpressions.Num() - 1; i >= 0; --i)
	{
		if (FloatingStackExpressions[i].OffsetOnStack == LocalStackOffset)
		{
			check(FloatingStackExpressions[i].DWords == DWords);
			FloatingStackExpressions.RemoveAt(i);
			break;
		}
	}

	LocalStackOffset += DWords;
	check(LocalStackOffset <= LocalStackSize);
}

void FStaticJITContext::PopMultiple(int32 TotalDWords)
{
	LocalStackOffset += TotalDWords;
	check(LocalStackOffset <= LocalStackSize);

	for (int32 i = FloatingStackExpressions.Num() - 1; i >= 0; --i)
	{
		auto& Expr = FloatingStackExpressions[i];
		if (Expr.OffsetOnStack < LocalStackOffset)
			FloatingStackExpressions.RemoveAt(i);
		else
			check(Expr.OffsetOnStack >= LocalStackOffset);
	}
}

void FStaticJITContext::MaterializeStackAtOffset(int32 Offset)
{
	int32 FindOffset = LocalStackOffset + Offset;
	check(FindOffset >= 0);
	check(FindOffset < LocalStackSize);

	for (int32 i = FloatingStackExpressions.Num() - 1; i >= 0; --i)
	{
		auto& Expr = FloatingStackExpressions[i];
		if (Expr.OffsetOnStack == FindOffset)
		{
			const ANSICHAR* StackType = (Expr.DWords == 1 ? "asDWORD" : "asQWORD");

			Line("// Materialize stack {0}", Expr.OffsetOnStack);
			Line("value_assign_safe<{0}>(&l_stack[{1}], {2});", StackType, Expr.OffsetOnStack * 4, Expr.Expression);

			if (Expr.bGuaranteeNonNull)
			{
				check(Expr.DWords == 2);
				Line("SCRIPT_ASSUME_NOT_NULL(*(asPWORD*)&l_stack[{0}])", Expr.OffsetOnStack * 4);
			}

			FloatingStackExpressions.RemoveAt(i);
			break;
		}
	}
}

void FStaticJITContext::MaterializeAllPushedVariables()
{
	for (int32 i = FloatingStackExpressions.Num() - 1; i >= 0; --i)
	{
		auto& Expr = FloatingStackExpressions[i];
		if (Expr.bIsVArgValue)
		{
			MaterializeStackAtOffset(Expr.OffsetOnStack - LocalStackOffset);
		}
	}
}

void FStaticJITContext::MaterializePushedVariableAtOffset(int32 VariableOffset)
{
	for (int32 i = FloatingStackExpressions.Num() - 1; i >= 0; --i)
	{
		auto& Expr = FloatingStackExpressions[i];
		if (Expr.bIsVArgValue && Expr.VArgValueOffset == VariableOffset)
		{
			MaterializeStackAtOffset(Expr.OffsetOnStack - LocalStackOffset);
		}
	}
}

void FStaticJITContext::MaterializeStackVolatiles()
{
	for (int32 i = FloatingStackExpressions.Num() - 1; i >= 0; --i)
	{
		auto& Expr = FloatingStackExpressions[i];
		if (Expr.bIsVolatile)
		{
			MaterializeStackAtOffset(Expr.OffsetOnStack - LocalStackOffset);
		}
	}
}

bool FStaticJITContext::IsStackOffsetMaterialized(int32 Offset)
{
	int32 FindOffset = LocalStackOffset + Offset;
	check(FindOffset >= 0);
	check(FindOffset < LocalStackSize);

	for (int32 i = FloatingStackExpressions.Num() - 1; i >= 0; --i)
	{
		auto& Expr = FloatingStackExpressions[i];
		if (Expr.OffsetOnStack == FindOffset)
		{
			return false;
		}
	}

	return true;
}

FStaticJITContext::FStackExpression& FStaticJITContext::GetStaticAtStackOffset(int32 Offset)
{
	int32 FindOffset = LocalStackOffset + Offset;
	check(FindOffset >= 0);
	check(FindOffset < LocalStackSize);

	for (int32 i = FloatingStackExpressions.Num() - 1; i >= 0; --i)
	{
		auto& Expr = FloatingStackExpressions[i];
		if (Expr.OffsetOnStack == FindOffset)
		{
			return Expr;
		}
	}

	check(false);
	return FloatingStackExpressions.Last();
}

void FStaticJITContext::MaterializeWholeStack()
{
	if (FloatingStackExpressions.Num() == 0)
		return;

	Line("// Materialize whole stack");
	for (int32 i = 0, Count = FloatingStackExpressions.Num(); i < Count; ++i)
	{
		auto& Expr = FloatingStackExpressions[i];
		const ANSICHAR* StackType = (Expr.DWords == 1 ? "asDWORD" : "asQWORD");
		Line("value_assign_safe<{0}>(&l_stack[{1}], {2});", StackType, Expr.OffsetOnStack * 4, Expr.Expression);

		if (Expr.bGuaranteeNonNull)
		{
			check(Expr.DWords == 2);
			Line("SCRIPT_ASSUME_NOT_NULL(*(asPWORD*)&l_stack[{0}])", Expr.OffsetOnStack * 4);
		}
	}

	FloatingStackExpressions.Empty();
}

void FStaticJITContext::MaterializeValueRegister(bool bAllowIndeterminate)
{
	switch (ValueRegisterState)
	{
	case EValueRegisterState::ByteRegister:
		Line("// Materialize Value Register");
		Line("l_valueRegister = (asQWORD)l_byteRegister;");
		ValueRegisterState = EValueRegisterState::ValueRegister;
	break;
	case EValueRegisterState::DWordRegister:
		Line("// Materialize Value Register");
		Line("l_valueRegister = (asQWORD)l_dwordRegister;");
		ValueRegisterState = EValueRegisterState::ValueRegister;
	break;
	case EValueRegisterState::FloatRegister:
		Line("// Materialize Value Register");
		Line("l_valueRegister = value_extend_safe<asQWORD>(l_floatRegister);");
		ValueRegisterState = EValueRegisterState::ValueRegister;
	break;
	case EValueRegisterState::DoubleRegister:
		Line("// Materialize Value Register");
		Line("l_valueRegister = value_as_safe<asQWORD>(l_doubleRegister);");
		ValueRegisterState = EValueRegisterState::ValueRegister;
	break;
	case EValueRegisterState::ValueRegister:
	break;
	case EValueRegisterState::Indeterminate:
		check(bAllowIndeterminate);
	break;
	default:
		check(false);
	break;
	}
}

FString FStaticJITContext::GetValueRegisterForUnsignedComparisonMaybeMaterialize()
{
	switch (ValueRegisterState)
	{
	case EValueRegisterState::ByteRegister:
		return TEXT("l_byteRegister");
	break;
	case EValueRegisterState::DWordRegister:
		return TEXT("l_dwordRegister");
	break;
	case EValueRegisterState::FloatRegister:
	case EValueRegisterState::DoubleRegister:
		MaterializeValueRegister();
		return TEXT("l_valueRegister");
	break;
	case EValueRegisterState::ValueRegister:
		return TEXT("l_valueRegister");
	break;
	default:
		check(false);
		return TEXT("");
	break;
	}
}

FString FStaticJITContext::GetValueRegisterForSignedComparisonMaybeMaterialize()
{
	switch (ValueRegisterState)
	{
	case EValueRegisterState::ByteRegister:
		return TEXT("((int8&)l_byteRegister)");
	break;
	case EValueRegisterState::DWordRegister:
		return TEXT("((int32&)l_dwordRegister)");
	break;
	case EValueRegisterState::FloatRegister:
	case EValueRegisterState::DoubleRegister:
		MaterializeValueRegister();
		return TEXT("((int64&)l_valueRegister)");
	break;
	case EValueRegisterState::ValueRegister:
		return TEXT("((int64&)l_valueRegister)");
	break;
	default:
		check(false);
		return TEXT("");
	break;
	}
}

FString FStaticJITContext::StackAddress_At(int32 DWordOffset)
{
	check(IsStackOffsetMaterialized(DWordOffset));
	return FString::Printf(TEXT("&l_stack[%d]"), (LocalStackOffset + DWordOffset) * 4);
}

FString FStaticJITContext::StackValue_At(int32 DWordOffset, int32 DWordSize)
{
	int32 FindOffset = LocalStackOffset + DWordOffset;
	check(FindOffset >= 0);
	check(FindOffset < LocalStackSize);

	for (int32 i = 0, Count = FloatingStackExpressions.Num(); i < Count; ++i)
	{
		auto& Expr = FloatingStackExpressions[i];
		if (Expr.OffsetOnStack == FindOffset)
		{
			check(DWordSize == Expr.DWords);
			return FString::Printf(TEXT("(%s)"), *Expr.Expression);
		}
	}

	if (DWordSize == 1)
		return FString::Printf(TEXT("((asDWORD&)l_stack[%d])"), FindOffset * 4);
	else
		return FString::Printf(TEXT("((asQWORD&)l_stack[%d])"), FindOffset * 4);
}

bool FStaticJITContext::IsStackValueNonNull(int32 DWordOffset)
{
	int32 FindOffset = LocalStackOffset + DWordOffset;
	check(FindOffset >= 0);
	check(FindOffset < LocalStackSize);

	for (int32 i = 0, Count = FloatingStackExpressions.Num(); i < Count; ++i)
	{
		auto& Expr = FloatingStackExpressions[i];
		if (Expr.OffsetOnStack == FindOffset)
		{
			return Expr.bGuaranteeNonNull;
		}
	}

	return false;
}

void FStaticJITContext::AddStateVar(const FString& InType, const FString& InName)
{
	for (FStateVar& Var : StateVars)
	{
		if (Var.Name == InName)
		{
			check(Var.Type == InType);
			return;
		}
	}

	StateVars.Add({InType, InName});
}

class asCScriptEngine* FStaticJITContext::GetEngine()
{
	return ScriptFunction->engine;
}

bool FAngelscriptBytecodeJIT::IsTypePotentiallyDifferent(asITypeInfo* TypeInfo)
{
	if ((TypeInfo->GetFlags() & (asOBJ_REF | asOBJ_VALUE)) == 0)
		return false;

	auto* ObjectType = (asCObjectType*)TypeInfo;
	asQWORD Flags = ObjectType->GetFlags();

	// Assumption that any template containers are never different
	if ((Flags & asOBJ_TEMPLATE) != 0)
	{
		if ((ObjectType->templateBaseType->flags & asOBJ_TEMPLATE_SUBTYPE_DETERMINES_SIZE) == 0)
			return false;
		else
			return true;
	}

	if ((Flags & asOBJ_SCRIPT_OBJECT) == 0)
	{
		if ((Flags & asOBJ_REF) != 0)
		{
			// C++ Reference types can always be different
			return true;
		}
		else
		{
			bool* ExistingCheck = CachedPotentiallyDifferent.Find(ObjectType);
			if (ExistingCheck != nullptr)
				return *ExistingCheck;

			FAngelscriptTypeUsage Usage = FAngelscriptTypeUsage::FromTypeId(ObjectType->GetTypeId());
			UStruct* UnrealStruct = Usage.GetUnrealStruct();

			bool bPotentialDifference = false;
			if (UnrealStruct != nullptr)
			{
				// Hardcode some base struct types that we know won't change size
				static TSet<UStruct*> GuaranteedNotDifferentStructs = {
					TBaseStructure<FVector>::Get(),
					TBaseStructure<FRotator>::Get(),
					TBaseStructure<FQuat>::Get(),
					TBaseStructure<FTransform>::Get(),
					TBaseStructure<FVector2D>::Get(),
					TBaseStructure<FLinearColor>::Get(),
					TBaseStructure<FVector4>::Get(),
					TBaseStructure<FColor>::Get(),
					TBaseStructure<FFloatInterval>::Get(),
					TBaseStructure<FFloatRange>::Get(),
					TBaseStructure<FGuid>::Get(),
					TBaseStructure<FIntPoint>::Get(),
					TBaseStructure<FIntVector>::Get(),
					TBaseStructure<FIntVector4>::Get(),
					TVariantStructure<FVector2f>::Get(),
					TVariantStructure<FVector3f>::Get(),
					TVariantStructure<FVector4f>::Get(),
					TVariantStructure<FRotator3f>::Get(),
					TVariantStructure<FQuat4f>::Get(),
					TVariantStructure<FTransform3f>::Get(),
				};

				if (!GuaranteedNotDifferentStructs.Contains(UnrealStruct))
				{
					bPotentialDifference = true;
				}
			}

			CachedPotentiallyDifferent.Add(ObjectType, bPotentialDifference);
			return bPotentialDifference;
		}
	}
	else
	{
		if ((Flags & asOBJ_REF) != 0)
		{
			// Angelscript reference types can always be different
			return true;
		}
		else
		{
			// Recursively classify if the angelscript value type can be different
			bool* ExistingCheck = CachedPotentiallyDifferent.Find(ObjectType);
			if (ExistingCheck != nullptr)
				return *ExistingCheck;

			bool bPotentialDifference = false;
			for (int32 i = 0, Count = ObjectType->properties.GetLength(); i < Count; ++i)
			{
				auto& DataType = ObjectType->properties[i]->type;
				if (DataType.IsObject() && !DataType.IsReference() && !DataType.IsReferenceType())
				{
					if (IsTypePotentiallyDifferent((asCObjectType*)DataType.GetTypeInfo()))
					{
						bPotentialDifference = true;
						break;
					}
				}
			}

			CachedPotentiallyDifferent.Add(ObjectType, bPotentialDifference);
			return bPotentialDifference;
		}
	}
}


TSharedPtr<FAngelscriptBytecodeJIT::FSharedHeader> FAngelscriptBytecodeJIT::GetActiveSharedHeader()
{
	if (ActiveSharedHeader.IsValid())
		return ActiveSharedHeader;
	if (LatestUsedSharedHeaderName.IsEmpty())
		LatestUsedSharedHeaderName = TEXT("GlobalDeclarations");
	return GetSharedHeader(LatestUsedSharedHeaderName);
}

TSharedPtr<FAngelscriptBytecodeJIT::FSharedHeader> FAngelscriptBytecodeJIT::GetSharedHeader(const FString& ModuleName)
{
	LatestUsedSharedHeaderName = ModuleName;

	FString HeaderFilename = ModuleName;
	int32 DotIndex;
	if (HeaderFilename.FindLastChar((TCHAR)'.', DotIndex))
		HeaderFilename = HeaderFilename.Mid(DotIndex + 1);
	SanitizeSymbolName(HeaderFilename);
	HeaderFilename = FString::Printf(TEXT("SHARED_%s.as.jit.h"), *HeaderFilename);

	TSharedPtr<FSharedHeader>* Existing = SharedHeaders.Find(HeaderFilename);
	if (Existing != nullptr)
		return *Existing;

	TSharedPtr<FSharedHeader> NewHeader = MakeShared<FSharedHeader>();
	SharedHeaders.Add(HeaderFilename, NewHeader);
	NewHeader->Filename = HeaderFilename;
	return NewHeader;
}

TSharedPtr<FAngelscriptBytecodeJIT::FComputedTypeOffsets> FAngelscriptBytecodeJIT::GetComputedOffsets(asCObjectType* ObjectType)
{
	if (ObjectType == nullptr)
		return nullptr;

	auto* Existing = ComputedOffsets.Find(ObjectType);
	if (Existing != nullptr)
		return *Existing;

	TSharedPtr<FComputedTypeOffsets> Offsets = MakeShared<FComputedTypeOffsets>();
	ComputedOffsets.Add(ObjectType, Offsets);

	if ((ObjectType->flags & asOBJ_SCRIPT_OBJECT) == 0)
	{
		if (IsTypePotentiallyDifferent(ObjectType))
		{
			// If we have a native type available, we can still compute the size
			FAngelscriptTypeUsage Usage = FAngelscriptTypeUsage::FromTypeId(ObjectType->GetTypeId());
			if (Usage.IsValid())
			{
				FAngelscriptType::FCppForm CppForm;
				Usage.GetCppForm(CppForm);

				FString CppType = CppForm.CppType;
				if (CppType.IsEmpty() && !CppForm.CppGenericType.IsEmpty())
					CppType = CppForm.CppGenericType;

				if (!CppType.IsEmpty())
				{
					CppType.RemoveFromEnd(TEXT("*"));

					Offsets->bHasComputedSize = true;
					Offsets->ComputedSizeVariable = FString::Printf(TEXT("sizeof(%s)"), *CppType);
					Offsets->ComputedAlignmentVariable = FString::Printf(TEXT("alignof(%s)"), *CppType);
					Offsets->AdditionalHeader = CppForm.CppHeader;
				}
				else
				{
					if (ObjectType->templateBaseType != nullptr && (ObjectType->templateBaseType->flags & asOBJ_TEMPLATE_SUBTYPE_DETERMINES_SIZE) != 0)
					{
						auto subType = ObjectType->templateSubTypes[0];
						if (subType.IsPrimitive() || subType.IsEnumType())
						{
							Offsets->bCanHardcodeSize = true;
							Offsets->HardcodedAlignment = FMath::Max(ObjectType->templateBaseType->alignment, subType.GetAlignment());
							Offsets->HardcodedSize = Align(ObjectType->templateBaseType->size + subType.GetSizeInMemoryBytes(), Offsets->HardcodedAlignment);
						}
						else if (subType.IsReferenceType())
						{
							Offsets->bCanHardcodeSize = true;
							Offsets->HardcodedAlignment = FMath::Max((SIZE_T)ObjectType->templateBaseType->alignment, alignof(void*));
							Offsets->HardcodedSize = Align(ObjectType->size + sizeof(void*), Offsets->HardcodedAlignment);
						}
						else if (subType.IsObject())
						{
							asCObjectType* SubObjectType = (asCObjectType*)subType.GetTypeInfo();
							if (IsTypePotentiallyDifferent(SubObjectType))
							{
								auto SubTypeOffsets = GetComputedOffsets(SubObjectType);
								if (SubTypeOffsets.IsValid())
								{
									if (SubTypeOffsets->bCanHardcodeSize)
									{
										Offsets->bCanHardcodeSize = true;
										Offsets->HardcodedAlignment = FMath::Max((SIZE_T)ObjectType->templateBaseType->alignment, SubTypeOffsets->HardcodedAlignment);
										Offsets->HardcodedSize = Align(ObjectType->templateBaseType->size + SubTypeOffsets->HardcodedSize, Offsets->HardcodedAlignment);
									}
									else if (SubTypeOffsets->bHasComputedSize)
									{
										Offsets->bHasComputedSize = true;
										Offsets->ComputedSizeVariable = FString::Printf(TEXT("Align(%s + %d, AlignmentMax(%d, %s))"),
											*SubTypeOffsets->ComputedSizeVariable,
											ObjectType->templateBaseType->size,
											ObjectType->templateBaseType->alignment,
											*SubTypeOffsets->ComputedAlignmentVariable
										);
										Offsets->ComputedAlignmentVariable = FString::Printf(TEXT("AlignmentMax(%d, %s)"),
											ObjectType->templateBaseType->alignment,
											*SubTypeOffsets->ComputedAlignmentVariable);
										Offsets->AdditionalHeader = SubTypeOffsets->AdditionalHeader;
										Offsets->ContainingSharedHeader = SubTypeOffsets->ContainingSharedHeader;
									}
								}
							}
							else
							{
								Offsets->bCanHardcodeSize = true;
								Offsets->HardcodedAlignment = FMath::Max(ObjectType->templateBaseType->alignment, SubObjectType->alignment);
								Offsets->HardcodedSize = Align(ObjectType->templateBaseType->size + SubObjectType->size, Offsets->HardcodedAlignment);
							}
						}
					}
				}
			}
		}
		else
		{
			// We can hardcode the size and alignment of this C++ type
			Offsets->bCanHardcodeSize = true;
			Offsets->HardcodedSize = ObjectType->size;
			Offsets->HardcodedAlignment = ObjectType->alignment;
		}
	}
	else
	{
		FString TypeName = ANSI_TO_TCHAR(ObjectType->name.AddressOf());

		TSharedPtr<FSharedHeader> Header = ActiveSharedHeader;
		if (!Header.IsValid())
			Header = GetSharedHeader(TypeName);

		TGuardValue ScopeActivateHeader(ActiveSharedHeader, Header);
		int PropertyBaseOffset = 0;

		Offsets->ContainingSharedHeader = Header->Filename;

		// Script objects should recursively classify their properties
		TSharedPtr<FComputedTypeOffsets> ParentOffsets;
		if (ObjectType->derivedFrom != nullptr)
		{
			ParentOffsets = GetComputedOffsets(ObjectType->derivedFrom);
			PropertyBaseOffset = ObjectType->derivedFrom->size;
			if (!ParentOffsets.IsValid())
				return Offsets;
		}
		else if (ObjectType->shadowType != nullptr)
		{
			ParentOffsets = GetComputedOffsets((asCObjectType*)ObjectType->shadowType);
			PropertyBaseOffset = ObjectType->basePropertyOffset;
			if (!ParentOffsets.IsValid())
				return Offsets;
		}

		// Go through all properties in this class to compute the offsets
		bool bValidToHardcode = true;
		SIZE_T HardcodedSize = 0;
		SIZE_T HardcodedAlignment = 0;
		FString PreviousSizeVariable;
		FString PreviousAlignmentVariable;

		// Script structs are always at least alignment 8
		if ((ObjectType->flags & asOBJ_VALUE) != 0 || (ObjectType->flags & asOBJ_SCRIPT_OBJECT) != 0)
		{
			HardcodedAlignment = 8;
		}

		bool bPreviousPropertyAllowsHardcode = true;
		SIZE_T PreviousPropertyHardcodedSize = 0;
		FString PreviousPropertyAlignmentExpression;
		FString PreviousPropertySizeExpression;

		if (ParentOffsets.IsValid())
		{
			if (ParentOffsets->bCanHardcodeSize)
			{
				bValidToHardcode = true;
				HardcodedSize = ParentOffsets->HardcodedSize;
				HardcodedAlignment = ParentOffsets->HardcodedAlignment;
			}
			else if (ParentOffsets->bHasComputedSize)
			{
				bValidToHardcode = false;
				PreviousSizeVariable = ParentOffsets->ComputedSizeVariable;
				PreviousAlignmentVariable = ParentOffsets->ComputedAlignmentVariable;

				if (!ParentOffsets->ContainingSharedHeader.IsEmpty() && ParentOffsets->ContainingSharedHeader != Header->Filename)
				{
					Header->SharedHeaderDependencies.Add(ParentOffsets->ContainingSharedHeader);

					auto OtherHeader = SharedHeaders[ParentOffsets->ContainingSharedHeader];
					OtherHeader->bHasDependentSharedHeaders = true;
				}

				if (!ParentOffsets->AdditionalHeader.IsEmpty())
				{
					Header->Includes.Add(ParentOffsets->AdditionalHeader);
				}
			}
			else
			{
				return Offsets;
			}
		}

		bool bHadUnknownProperty = false;
		for (int i = 0, Count = ObjectType->properties.GetLength(); i < Count; ++i)
		{
			asCObjectProperty* Property = ObjectType->properties[i];
			if (Property == nullptr)
				continue;

			// Skip inherited properties
			if (Property->byteOffset < PropertyBaseOffset)
				continue;

			// Classify what information we have about this property
			bool bCanHardcodeProperty = false;
			SIZE_T PropertyHardcodedSize = 0;
			SIZE_T PropertyHardcodedAlignment = 0;

			bool bCanComputeProperty = false;
			FString PropertyComputedAlignment;
			FString PropertyComputedSize;

			if (Property->type.IsPrimitive() || Property->type.IsEnumType())
			{
				bCanHardcodeProperty = true;
				PropertyHardcodedSize = Property->type.GetSizeInMemoryBytes();
				PropertyHardcodedAlignment = Property->type.GetAlignment();
			}
			else if (Property->type.IsReferenceType())
			{
				bCanHardcodeProperty = true;
				PropertyHardcodedSize = sizeof(void*);
				PropertyHardcodedAlignment = alignof(void*);
			}
			else if (auto* PropertyObjectType = CastToObjectType(Property->type.GetTypeInfo()))
			{
				if (IsTypePotentiallyDifferent(PropertyObjectType))
				{
					// If we have a native type available, we can still compute the size
					FAngelscriptTypeUsage Usage = FAngelscriptTypeUsage::FromTypeId(PropertyObjectType->GetTypeId());
					if (Usage.IsValid())
					{
						FAngelscriptType::FCppForm CppForm;
						Usage.GetCppForm(CppForm);

						FString CppType = CppForm.CppType;
						if (CppType.IsEmpty() && !CppForm.CppGenericType.IsEmpty())
							CppType = CppForm.CppGenericType;

						if (!CppType.IsEmpty())
						{
							CppType.RemoveFromEnd(TEXT("*"));
							if (!CppForm.CppHeader.IsEmpty())
								Header->Includes.Add(CppForm.CppHeader);

							bCanComputeProperty = true;
							PropertyComputedSize = FString::Printf(TEXT("sizeof(%s)"), *CppType);
							PropertyComputedAlignment = FString::Printf(TEXT("alignof(%s)"), *CppType);
						}
					}

					if (!bCanComputeProperty)
					{
						// Try to recursively compute the size of script structs if we can
						TSharedPtr<FComputedTypeOffsets> MemberOffsets = GetComputedOffsets(PropertyObjectType);
						if (MemberOffsets.IsValid())
						{
							if (MemberOffsets->bCanHardcodeSize)
							{
								bCanHardcodeProperty = true;
								PropertyHardcodedSize = MemberOffsets->HardcodedSize;
								PropertyHardcodedAlignment = MemberOffsets->HardcodedAlignment;
							}
							else if (MemberOffsets->bHasComputedSize)
							{
								if (!MemberOffsets->ContainingSharedHeader.IsEmpty() && MemberOffsets->ContainingSharedHeader != Header->Filename)
								{
									Header->SharedHeaderDependencies.Add(MemberOffsets->ContainingSharedHeader);

									auto OtherHeader = SharedHeaders[MemberOffsets->ContainingSharedHeader];
									OtherHeader->bHasDependentSharedHeaders = true;
								}

								if (!MemberOffsets->AdditionalHeader.IsEmpty())
									Header->Includes.Add(MemberOffsets->AdditionalHeader);

								bCanComputeProperty = true;
								PropertyComputedSize = MemberOffsets->ComputedSizeVariable;
								PropertyComputedAlignment = MemberOffsets->ComputedAlignmentVariable;
							}
						}
					}
				}
				else
				{
					bCanHardcodeProperty = true;
					PropertyHardcodedSize = PropertyObjectType->size;
					PropertyHardcodedAlignment = PropertyObjectType->alignment;
				}
			}

			if (!bCanHardcodeProperty && !bCanComputeProperty)
			{
				bHadUnknownProperty = true;
				break;
			}

			FString PropertyName = ANSI_TO_TCHAR(Property->name.AddressOf());
			FComputedPropertyOffset& PropertyOffset = Offsets->Properties.Emplace(PropertyName);
			if (bValidToHardcode && bCanHardcodeProperty)
			{
				HardcodedSize = Align(HardcodedSize + PreviousPropertyHardcodedSize, PropertyHardcodedAlignment);
				HardcodedAlignment = FMath::Max(HardcodedAlignment, PropertyHardcodedAlignment);

				check(HardcodedSize == Property->byteOffset);

				PropertyOffset.bCanHardcodeOffset = true;
				PropertyOffset.HardcodedOffset = HardcodedSize;
				PropertyOffset.HardcodedAlignment = HardcodedAlignment;

				bPreviousPropertyAllowsHardcode = true;
				PreviousPropertyHardcodedSize = PropertyHardcodedSize;
			}
			else
			{
				FString OffsetName = GetUniqueSymbolName(FString::Printf(TEXT("POFFSET_%s_%s"), *TypeName, *PropertyName));
				FString AlignmentName = GetUniqueSymbolName(FString::Printf(TEXT("PALIGN_%s_%s"), *TypeName, *PropertyName));

				if (bValidToHardcode)
				{
					check(!PropertyComputedSize.IsEmpty() && !PropertyComputedAlignment.IsEmpty());
					check(bPreviousPropertyAllowsHardcode);

					Header->Content.Add(FString::Printf(TEXT("constexpr SIZE_T %s = Align(%d + %d, %s);\n"), *OffsetName, HardcodedSize, PreviousPropertyHardcodedSize, *PropertyComputedAlignment));
					Header->Content.Add(FString::Printf(TEXT("constexpr SIZE_T %s = AlignmentMax(%d, %s);\n"), *AlignmentName, HardcodedAlignment, *PropertyComputedAlignment));
				}
				else if (bCanHardcodeProperty)
				{
					if (bPreviousPropertyAllowsHardcode)
						Header->Content.Add(FString::Printf(TEXT("constexpr SIZE_T %s = Align(%s + %d, %d);\n"), *OffsetName, *PreviousSizeVariable, PreviousPropertyHardcodedSize, PropertyHardcodedAlignment));
					else
						Header->Content.Add(FString::Printf(TEXT("constexpr SIZE_T %s = Align(%s + %s, %d);\n"), *OffsetName, *PreviousSizeVariable, *PreviousPropertySizeExpression, PropertyHardcodedAlignment));

					Header->Content.Add(FString::Printf(TEXT("constexpr SIZE_T %s = AlignmentMax(%s, %d);\n"), *AlignmentName, *PreviousAlignmentVariable, PropertyHardcodedAlignment));
				}
				else
				{
					if (bPreviousPropertyAllowsHardcode)
						Header->Content.Add(FString::Printf(TEXT("constexpr SIZE_T %s = Align(%s + %d, %s);\n"), *OffsetName, *PreviousSizeVariable, PreviousPropertyHardcodedSize, *PropertyComputedAlignment));
					else
						Header->Content.Add(FString::Printf(TEXT("constexpr SIZE_T %s = Align(%s + %s, %s);\n"), *OffsetName, *PreviousSizeVariable, *PreviousPropertySizeExpression, *PropertyComputedAlignment));

					Header->Content.Add(FString::Printf(TEXT("constexpr SIZE_T %s = AlignmentMax(%s, %s);\n"), *AlignmentName, *PreviousAlignmentVariable, *PropertyComputedAlignment));
				}

				PropertyOffset.bCanHardcodeOffset = false;
				PropertyOffset.ComputedOffsetVariable = OffsetName;
				PropertyOffset.ComputedAlignmentVariable = AlignmentName;

				PreviousSizeVariable = OffsetName;
				PreviousAlignmentVariable = AlignmentName;

				bPreviousPropertyAllowsHardcode = bCanHardcodeProperty;
				PreviousPropertyAlignmentExpression = PropertyComputedAlignment;
				PreviousPropertySizeExpression = PropertyComputedSize;
				PreviousPropertyHardcodedSize = PropertyHardcodedSize;

				bValidToHardcode = false;
			}
		}

		if (!bHadUnknownProperty)
		{
			if (bValidToHardcode)
			{
				Offsets->bCanHardcodeSize = true;
				Offsets->HardcodedSize = Align(HardcodedSize, HardcodedAlignment);
				Offsets->HardcodedAlignment = HardcodedAlignment;

				check(Offsets->HardcodedSize == ObjectType->size);
				check(Offsets->HardcodedAlignment == ObjectType->alignment);
			}
			else
			{
				FString SizeName = GetUniqueSymbolName(FString::Printf(TEXT("TSIZE_%s"), *TypeName));
				FString AlignmentName = GetUniqueSymbolName(FString::Printf(TEXT("TALIGN_%s"), *TypeName));

				Header->Content.Add(FString::Printf(TEXT("constexpr SIZE_T %s = %s;\n"), *AlignmentName, *PreviousAlignmentVariable));

				if (bPreviousPropertyAllowsHardcode)
					Header->Content.Add(FString::Printf(TEXT("constexpr SIZE_T %s = Align(%s + %d, %s);\n"), *SizeName, *PreviousSizeVariable, PreviousPropertyHardcodedSize, *AlignmentName));
				else
					Header->Content.Add(FString::Printf(TEXT("constexpr SIZE_T %s = Align(%s + %s, %s);\n"), *SizeName, *PreviousSizeVariable, *PreviousPropertySizeExpression, *AlignmentName));

				Offsets->bHasComputedSize = true;
				Offsets->ComputedSizeVariable = SizeName;
				Offsets->ComputedAlignmentVariable = AlignmentName;
			}
		}
	}

	return Offsets;
}

void FAngelscriptBytecodeJIT::GenerateCppCode(asIScriptFunction* ScriptFunction, FGenerateFunction& Generate)
{
	if (PrecompiledData == nullptr)
	{
		ensure(false);
		return;
	}

	uint32 FunctionId = PrecompiledData->CreateFunctionId(ScriptFunction);
	FJITFile& File = GetFile(static_cast<asCScriptFunction*>(ScriptFunction)->module);
	const int32 FirstFunctionContentIndex = File.Content.Num();
	const FStaticJITEntryPlan* const SharedEntryPlan =
		SharedEntryPlans.FindRef(static_cast<asCScriptFunction*>(ScriptFunction));

	FString Code;

	asUINT BytecodeLength;

	FStaticJITContext Context;
	Context.FunctionId = FunctionId;
	Context.ScriptFunction = (asCScriptFunction*)ScriptFunction;
	Context.File = &File;
	Context.FunctionName = Generate.FunctionSymbolName;
	Context.JIT = this;
#if WITH_ANGELSCRIPT_UNITTESTS
	FAngelscriptStaticJITBytecodeAccessAudit::RecordGetByteCode();
#endif
	Context.BC = ScriptFunction->GetByteCode(&BytecodeLength);
	Context.BC_FunctionStart = Context.BC;
	Context.BC_End = Context.BC + BytecodeLength;

	// Lookup all instructions in the bytecode
	while (Context.BC < Context.BC_End)
	{
		asEBCInstr Instr = Context.GetInstr();
		FAngelscriptBytecode& Bytecode = FAngelscriptBytecode::GetBytecode(Instr);

		FStaticJITContext::FInstruction& NewInstr = Context.Instructions.Emplace_GetRef();
		NewInstr.BC = Context.BC;
		NewInstr.Bytecode = &Bytecode;

		Context.AdvanceBC();
	}

	// Run the pre-pass to add labels where needed
	for (int32 i = 0, Count = Context.Instructions.Num(); i < Count; ++i)
	{
		Context.CurrentInstructionIndex = i;
		Context.BC = Context.Instructions[i].BC;
		Context.Instructions[i].Bytecode->PrePass(Context);
	}

	// Handle stack offsets for all labels
	Context.LocalStackSize = (Context.ScriptFunction->scriptData->stackNeeded - Context.ScriptFunction->scriptData->variableSpace);
	Context.LocalStackOffset = Context.LocalStackSize;

	if (Context.Instructions.Num() != 0)
	{
		TArray<int32> PathsToCheck;
		PathsToCheck.Add(0);
		Context.Instructions[0].StackOffsetBeforeInstr = Context.LocalStackSize;
		Context.Instructions[0].bMarked = true;

		while (PathsToCheck.Num() > 0)
		{
			int32 CurPath = PathsToCheck[0];
			PathsToCheck.RemoveAt(0);

			FStaticJITContext::FInstruction& StartInstr = Context.Instructions[CurPath];
			check(StartInstr.bMarked);

			int32 StackOffset = StartInstr.StackOffsetBeforeInstr;
			StartInstr.bMarked = false;

			while (CurPath < Context.Instructions.Num())
			{
				FStaticJITContext::FInstruction& Instr = Context.Instructions[CurPath];
				if (Instr.bMarked)
				{
					check(Instr.StackOffsetBeforeInstr == StackOffset);
					break;
				}

				Instr.StackOffsetBeforeInstr = StackOffset;
				Instr.bMarked = true;

				Context.CurrentInstructionIndex = CurPath;
				Context.BC = Instr.BC;

				const int32 StackDelta = Instr.Bytecode->GetStackSizeChange(Context);
				StackOffset -= StackDelta;
				checkf(StackOffset >= 0,
					TEXT("StaticJIT StackOffset < 0: StackOffset=%d LocalStackSize=%d Fn=%s Instr=%d Op=%s Delta=%d"),
					StackOffset, Context.LocalStackSize,
					ANSI_TO_TCHAR(Context.ScriptFunction->GetDeclaration(true, true)),
					CurPath, ANSI_TO_TCHAR(asBCInfo[Context.GetInstr()].name), StackDelta);
				checkf(StackOffset <= Context.LocalStackSize,
					TEXT("StaticJIT StackOffset > LocalStackSize: StackOffset=%d LocalStackSize=%d Fn=%s Instr=%d Op=%s Delta=%d"),
					StackOffset, Context.LocalStackSize,
					ANSI_TO_TCHAR(Context.ScriptFunction->GetDeclaration(true, true)),
					CurPath, ANSI_TO_TCHAR(asBCInfo[Context.GetInstr()].name), StackDelta);

				if (Context.GetInstr() == asBC_RET)
				{
					break;
				}

				if (Instr.JumpTargets.Num() != 0)
				{
					for (int32 JumpIndex : Instr.JumpTargets)
					{
						auto& JumpInstr = Context.Instructions[JumpIndex];
						if (JumpInstr.bMarked)
						{
							checkf(JumpInstr.StackOffsetBeforeInstr == StackOffset,
								TEXT("StaticJIT Jump StackOffset mismatch in %s: from Instr=%d (%s) to JumpIndex=%d (%s) expected=%d got=%d"),
								ANSI_TO_TCHAR(Context.ScriptFunction->GetDeclaration(true, true)),
								CurPath, ANSI_TO_TCHAR(asBCInfo[Context.GetInstr()].name),
								JumpIndex, ANSI_TO_TCHAR(asBCInfo[(asEBCInstr)*((asBYTE*)JumpInstr.BC)].name),
								JumpInstr.StackOffsetBeforeInstr, StackOffset);
							continue;
						}

						JumpInstr.bMarked = true;
						JumpInstr.StackOffsetBeforeInstr = StackOffset;
						PathsToCheck.Add(JumpIndex);
					}

					if (!Instr.bIsConditionalJump)
						break;
				}

				CurPath += 1;
			}
		}
	}

	// Reset the context after the pre-pass
	Context.BC = Context.BC_FunctionStart;

	// Start a new function
	Context.GenerateNewFunction(
		ScriptFunction, Generate.bSuppressParmsEntry);
	Generate.FunctionDeclaration = Context.FunctionDecl;

	for (int32 i = 0, Count = Context.Instructions.Num(); i < Count; ++i)
	{
		if (!Context.Instructions[i].bMarked)
		{
			continue;
		}
		Context.CurrentInstructionIndex = i;
		Context.BC = Context.Instructions[i].BC;

		asEBCInstr Instr = Context.GetInstr();

		FAngelscriptBytecode& Bytecode = FAngelscriptBytecode::GetBytecode(Instr);
		Context.NewInstruction();
		Context.UsageFlags |= Bytecode.GetUsageFlags(Context);

		Bytecode.WriteDebugComment(Context);
		bool bImplemented = Bytecode.Implement(Context);
		checkf(bImplemented, TEXT("Unimplemented StaticJIT bytecode %s (%d) in %s"),
			ANSI_TO_TCHAR(asBCInfo[Instr].name), (int32)Instr,
			ANSI_TO_TCHAR(Context.ScriptFunction->GetDeclaration(true, true)));
	}

	// Add blocks for any exception cleanup we need to do
	if (Context.ExceptionCleanupLabels.Num() != 0)
	{
		Context.Line("SCRIPT_ASSUME(false);\n");

		for (FStaticJITContext::FExceptionCleanup& Cleanup : Context.ExceptionCleanupLabels)
		{
			FString Variables;
			for (int Pos : Cleanup.Positions)
			{
				if (!Variables.IsEmpty())
					Variables += TEXT(", ");
				Variables += FString::FromInt(Pos);
			}

			Context.Line("{0}:", Cleanup.Label);
			Context.Line("// Exception cleanup for variables {0}", Variables);

			if (Cleanup.bCalledAddNullptrException)
			{
				if (Cleanup.bCalledWithoutAddNullptrException)
				{
					// Can be called both with or without an existing exception
					Context.Line("if (!Execution.bExceptionThrown) { SCRIPT_NULL_POINTER_EXCEPTION(); }");
				}
				else
				{
					// Always adds a nullpointer exception
					Context.Line("SCRIPT_NULL_POINTER_EXCEPTION();");
				}
			}

			for (int i = Cleanup.Positions.Num() - 1; i >= 0; --i)
			{
				int Pos = Cleanup.Positions[i];
				asCObjectType* ObjectType = Cleanup.Types[i];

				FDestructorCall DestructorCall(ObjectType);
				DestructorCall.CallDestroy(Context, Context.VAddress(Pos));
			}

			Context.ReturnEmptyValue();
		}
	}

	Context.WriteOutFunction();
	const bool bEmittedParmsEntry = File.Content.ContainsByPredicate(
		[&Generate](const FString& Content)
		{
			return Content.Contains(
				Generate.FunctionSymbolName + TEXT("_ParmsEntry"));
		});
	const bool bExpectedParmsEntry =
		!Generate.bSuppressParmsEntry
		&& (SharedEntryPlan != nullptr
			? SharedEntryPlan->bHasParmsEntry
			: FAngelscriptBytecodeJIT::CanGenerateParmsEntry(ScriptFunction));
	ensureMsgf(bEmittedParmsEntry == bExpectedParmsEntry,
		TEXT("StaticJIT Parms-entry capability drifted between emission and Runtime ABI derivation for %s."),
		UTF8_TO_TCHAR(ScriptFunction->GetDeclaration()));
	Generate.bHasParmsEntry = bEmittedParmsEntry;
	Generate.EmittedFunctionContent.Reset();
	for (int32 ContentIndex = FirstFunctionContentIndex;
		ContentIndex < File.Content.Num();
		++ContentIndex)
	{
		Generate.EmittedFunctionContent += File.Content[ContentIndex];
	}
}

void FAngelscriptBytecodeJIT::DetectScriptType(asCObjectType* ObjectType)
{
	// For each virtual method we override from the base type, mark the base type's functions
	// as not being final anymore.
	for (int32 i = 0, Count = ObjectType->virtualFunctionTable.GetLength(); i < Count; ++i)
	{
		auto* Function = ObjectType->virtualFunctionTable[i];
		if (Function->vfTableIdx == -1)
			continue;

		// We inherited this function from a base class and didn't override it, we don't need to do anything
		if (Function->objectType != ObjectType)
			continue;
		auto* BaseType = ObjectType->derivedFrom;
		while (BaseType != nullptr)
		{
			if (Function->vfTableIdx < (int)BaseType->virtualFunctionTable.GetLength())
			{
				asCScriptFunction* BaseFunction = BaseType->virtualFunctionTable[Function->vfTableIdx];
				FunctionsWithVirtualOverrides.Add(BaseFunction);

				BaseType = BaseFunction->objectType->derivedFrom;
			}
			else
			{
				break;
			}
		}
	}
}

asCScriptFunction* FAngelscriptBytecodeJIT::DevirtualizeFunction(asCScriptFunction* VirtualFunction)
{
	if (VirtualFunction == nullptr || VirtualFunction->funcType == asFUNC_INTERFACE)
	{
		return nullptr;
	}
	if (VirtualFunction->vfTableIdx != -1)
	{
		if (bAllowDevirtualize && !FunctionsWithVirtualOverrides.Contains(VirtualFunction))
		{
			return VirtualFunction;
		}
	}
	else if (VirtualFunction->funcType == asFUNC_IMPORTED)
	{
		if (bAllowDevirtualize)
		{
			// Devirtualize to the function that is bound currently
			int BoundId = Engine->importedFunctions[(int)VirtualFunction->GetId() & ~FUNC_IMPORTED]->boundFunctionId;
			if (BoundId != -1)
				return Engine->scriptFunctions[BoundId];
		}
	}
	else if (VirtualFunction->funcType == asFUNC_SCRIPT)
	{
		return VirtualFunction;
	}

	return nullptr;
}

bool FAngelscriptBytecodeJIT::IsFunctionAlwaysJIT(asCScriptFunction* VirtualFunction)
{
	if (VirtualFunction->vfTableIdx == -1)
		return FunctionsToGenerate.Contains(VirtualFunction);

	if (bAllowComprehensiveJIT)
		return true;

	return false;
}

void FAngelscriptBytecodeJIT::AnalyzeScriptFunction(asCScriptFunction* ScriptFunction, FGenerateFunction& Generate)
{
#if WITH_ANGELSCRIPT_UNITTESTS
	FAngelscriptStaticJITBytecodeAccessAudit::RecordBytecodeAnalysis();
#endif
	FJITFile& File = GetFile(static_cast<asCScriptFunction*>(ScriptFunction)->module);
	if (Generate.FunctionSymbolName.IsEmpty())
	{
		Generate.FunctionSymbolName = GetUniqueFunctionName(
			File, ScriptFunction, 0);
	}

	// If nothing overrides this method, we mark it as final, this allows some runtime
	// devirtualization optimizations to happen when loading from precompiled scripts.
	if (!FunctionsWithVirtualOverrides.Contains(ScriptFunction))
	{
		ScriptFunction->traits.SetTrait(asTRAIT_FINAL, true);
	}
	else
	{
		check(!ScriptFunction->traits.GetTrait(asTRAIT_FINAL));
	}
}

namespace
{
	static void CollectStableProviderStringLiteralReferences(
		const asCScriptFunction& Function,
		const asCScriptEngine& Engine,
		TArray<FAngelscriptArtifactReference>& InOutReferences)
	{
#if WITH_ANGELSCRIPT_UNITTESTS
		FAngelscriptStaticJITBytecodeAccessAudit::
			RecordBytecodeReferenceScan();
#endif
		if (Function.scriptData == nullptr)
		{
			return;
		}
		asDWORD* Bytecode = Function.scriptData->byteCode.AddressOf();
		asDWORD* const BytecodeEnd = Bytecode
			+ Function.scriptData->byteCode.GetLength();
		while (Bytecode < BytecodeEnd)
		{
			const asEBCInstr Instruction =
				static_cast<asEBCInstr>(*reinterpret_cast<asBYTE*>(Bytecode));
			if (Instruction == asBC_PGA || Instruction == asBC_PshGPtr)
			{
				void* const Storage = reinterpret_cast<void*>(asBC_PTRARG(Bytecode));
				if (Storage != nullptr && FindGlobalPropertyByStorage(Engine, Storage) == nullptr)
				{
					const FString& Literal = *static_cast<const FString*>(Storage);
					InOutReferences.AddUnique(
						FAngelscriptJITReferenceDescriptorBuilder::ForStringLiteral(
							Literal));
				}
			}
			Bytecode += asBCTypeSize[asBCInfo[Instruction].type];
		}
	}
}

static bool GenerateStaticJITProviderBackendOutputImpl(
	TConstArrayView<asIScriptModule*> Modules,
	const FAngelscriptJITProviderGenerationSettings& Settings,
	FAngelscriptStaticJITBackendOutput& OutOutput,
	FString* OutError,
	const FAngelscriptFunctionRouteSnapshot* OverrideRouteSnapshot,
	const FAngelscriptCacheSuccessfulPublicationDto* OverridePublication,
	TConstArrayView<asITypeInfo*> TargetMaterializedScriptTypes = {},
	TConstArrayView<asIScriptFunction*> SuppressedParmsEntryFunctions = {},
	TConstArrayView<FAngelscriptStaticJITCompiledFunctionView>
		SharedEntryPlanFunctions = {});

bool FAngelscriptBytecodeJIT::GenerateProviderArtifacts(
	asIScriptModule* Module,
	const FAngelscriptJITProviderGenerationSettings& Settings,
	FAngelscriptJITGenerationOutput& OutOutput,
	FString* OutError)
{
	asIScriptModule* Modules[] = {Module};
	return GenerateProviderArtifacts(MakeArrayView(Modules),
		Settings, OutOutput, OutError);
}

bool FAngelscriptBytecodeJIT::GenerateProviderArtifacts(
	const TConstArrayView<asIScriptModule*> Modules,
	const FAngelscriptJITProviderGenerationSettings& Settings,
	FAngelscriptJITGenerationOutput& OutOutput,
	FString* OutError)
{
	FAngelscriptStaticJITProviderGenerationRequest Request;
	Request.BackendId = FAngelscriptStaticJITBackendId::Bytecode();
	Request.Settings = Settings;
	Request.CompiledSourceGraph = Modules;
	FAngelscriptStaticJITGeneratorOutput GeneratorOutput;
	if (!GenerateStaticJITProviderArtifacts(
		Request, GeneratorOutput, OutError))
	{
		return false;
	}
	if (!GeneratorOutput.bHasProviderOutput)
	{
		if (OutError != nullptr)
		{
			*OutError = TEXT(
				"StaticJIT bytecode generation produced no Provider output.");
		}
		return false;
	}
	OutOutput = MoveTemp(GeneratorOutput.ProviderOutput);
	return true;
}

bool GenerateStaticJITProviderArtifacts(
	asIScriptModule* Module,
	const FAngelscriptJITProviderGenerationSettings& Settings,
	FAngelscriptJITGenerationOutput& OutOutput,
	FString* OutError)
{
	return FAngelscriptBytecodeJIT::GenerateProviderArtifacts(
		Module, Settings, OutOutput, OutError);
}

bool GenerateStaticJITProviderArtifacts(
	const TConstArrayView<asIScriptModule*> Modules,
	const FAngelscriptJITProviderGenerationSettings& Settings,
	FAngelscriptJITGenerationOutput& OutOutput,
	FString* OutError)
{
	return FAngelscriptBytecodeJIT::GenerateProviderArtifacts(
		Modules, Settings, OutOutput, OutError);
}

static bool GenerateStaticJITProviderBackendOutputImpl(
	const TConstArrayView<asIScriptModule*> Modules,
	const FAngelscriptJITProviderGenerationSettings& Settings,
	FAngelscriptStaticJITBackendOutput& OutOutput,
	FString* OutError,
	const FAngelscriptFunctionRouteSnapshot* OverrideRouteSnapshot,
	const FAngelscriptCacheSuccessfulPublicationDto* OverridePublication,
	const TConstArrayView<asITypeInfo*> TargetMaterializedScriptTypes,
	const TConstArrayView<asIScriptFunction*> SuppressedParmsEntryFunctions,
	const TConstArrayView<FAngelscriptStaticJITCompiledFunctionView>
		SharedEntryPlanFunctions)
{
	OutOutput = {};
	auto Fail = [OutError](const FString& Message)
	{
		if (OutError != nullptr)
		{
			*OutError = Message;
		}
		return false;
	};

	if (Modules.IsEmpty())
	{
		return Fail(TEXT("StaticJIT Provider generation failed: no modules were supplied."));
	}
	asCModule* const ScriptModule =
		reinterpret_cast<asCModule*>(Modules[0]);
	if (ScriptModule == nullptr)
	{
		return Fail(TEXT("StaticJIT Provider generation failed: module was null."));
	}
	asCScriptEngine* const ScriptEngine =
		reinterpret_cast<asCScriptEngine*>(ScriptModule->GetEngine());
	FAngelscriptEngine* const RuntimeEngine =
		FAngelscriptEngine::TryGetByScriptEngine(ScriptEngine);
	if (ScriptEngine == nullptr || RuntimeEngine == nullptr)
	{
		return Fail(TEXT("StaticJIT Provider generation failed: module has no Runtime Engine owner."));
	}
	if (!Settings.ProviderId.IsValid()
		|| !FAngelscriptJITTargetProfiles::GetTraits(
			Settings.TargetProfile).IsSet()
		|| Settings.ProviderName.IsEmpty()
		|| Settings.OwnerModuleName.IsEmpty()
		|| Settings.ArtifactProfile.Hash.IsZero()
		|| Settings.NativeEnvironmentFingerprint.IsZero())
	{
		return Fail(TEXT("StaticJIT Provider generation failed: Provider settings are incomplete."));
	}

	const TSharedPtr<const FAngelscriptFunctionRouteSnapshot,
		ESPMode::ThreadSafe> RouteSnapshot =
		RuntimeEngine->GetFunctionRouteSnapshot();
	const FAngelscriptFunctionRouteSnapshot* const ActiveRouteSnapshot =
		OverrideRouteSnapshot != nullptr
		? OverrideRouteSnapshot : RouteSnapshot.Get();
	if (ActiveRouteSnapshot == nullptr)
	{
		return Fail(TEXT("StaticJIT Provider generation failed: current function routes are unavailable."));
	}

	FAngelscriptBytecodeJIT JIT;
	FAngelscriptPrecompiledData PrecompiledData(ScriptEngine);
	JIT.Engine = ScriptEngine;
	JIT.PrecompiledData = &PrecompiledData;
	JIT.bGenerateOutputCode = true;
	JIT.bEmitDebugMetadataInOutput = Settings.bEmitDebugMetadata;
	JIT.bEmitProviderEntryLinkage = true;
	JIT.bUseImmutableDirectScriptCalls = false;
	for (const FAngelscriptStaticJITCompiledFunctionView& FunctionView
		: SharedEntryPlanFunctions)
	{
		asCScriptFunction* const Function =
			static_cast<asCScriptFunction*>(FunctionView.EngineLocalFunction);
		if (Function == nullptr || Function->GetEngine() != ScriptEngine
			|| FunctionView.EntryPlan == nullptr
			|| !FunctionView.EntryPlan->IsStructurallyComplete())
		{
			return Fail(TEXT(
				"StaticJIT Provider generation received an incomplete shared Entry Plan."));
		}
		JIT.SharedEntryPlans.Add(Function, FunctionView.EntryPlan);
	}
	for (asITypeInfo* Type : TargetMaterializedScriptTypes)
	{
		if (Type != nullptr)
		{
			JIT.TargetMaterializedScriptTypes.Add(
				static_cast<const asCObjectType*>(Type));
		}
	}
	TSet<asCModule*> SeenModules;
	for (asIScriptModule* Module : Modules)
	{
		asCModule* const CurrentModule = reinterpret_cast<asCModule*>(Module);
		if (CurrentModule == nullptr
			|| CurrentModule->GetEngine() != ScriptEngine)
		{
			return Fail(
				TEXT("StaticJIT Provider generation failed: every module must belong to one Runtime Engine."));
		}
		if (!SeenModules.Contains(CurrentModule))
		{
			SeenModules.Add(CurrentModule);
			JIT.CollectModuleFunctionsForGeneration(CurrentModule);
		}
	}
	for (asIScriptFunction* const SuppressedFunction
		: SuppressedParmsEntryFunctions)
	{
		if (SuppressedFunction == nullptr
			|| SuppressedFunction->GetEngine() != ScriptEngine)
		{
			return Fail(TEXT(
				"StaticJIT Provider generation received an invalid Parms-entry suppression function."));
		}
		asCScriptFunction* const InternalFunction =
			static_cast<asCScriptFunction*>(SuppressedFunction);
		FAngelscriptBytecodeJIT::FGenerateFunction* const Generate =
			JIT.FunctionsToGenerate.Find(InternalFunction);
		if (Generate == nullptr)
		{
			return Fail(FString::Printf(TEXT(
				"StaticJIT Provider generation cannot suppress Parms entry for function outside the compiled module set: %s."),
				ANSI_TO_TCHAR(SuppressedFunction->GetDeclaration())));
		}
		Generate->bSuppressParmsEntry = true;
	}
	for (asUINT FnIdx = 0; FnIdx < ScriptEngine->scriptFunctions.GetLength(); ++FnIdx)
	{
		if (asCScriptFunction* Fn = ScriptEngine->scriptFunctions[FnIdx])
		{
			if (Fn->parameterOffsets.GetLength() != Fn->parameterTypes.GetLength()
				|| (Fn->totalSpaceBeforeFunction == 0
					&& (Fn->objectType != nullptr || Fn->parameterTypes.GetLength() > 0 || Fn->DoesReturnOnStack())))
			{
				Fn->CalculateParameterOffsets();
			}
		}
	}

	PrecompiledData.InitFromActiveScript();

	TMap<const asIScriptFunction*, const FAngelscriptFunctionRoute*> RouteByFunction;
	TMap<FAngelscriptHash256, const FAngelscriptFunctionRoute*> RouteByStableKey;
	RouteByFunction.Reserve(ActiveRouteSnapshot->FunctionRoutes.Num());
	RouteByStableKey.Reserve(ActiveRouteSnapshot->FunctionRoutes.Num());
	for (const FAngelscriptFunctionRoute& Candidate : ActiveRouteSnapshot->FunctionRoutes)
	{
		if (Candidate.Function != nullptr)
		{
			RouteByFunction.FindOrAdd(Candidate.Function) = &Candidate;
			if (!Candidate.Identity.FunctionKey.Hash.IsZero())
			{
				RouteByStableKey.FindOrAdd(Candidate.Identity.FunctionKey.Hash) = &Candidate;
			}
		}
	}

	struct FFunctionAndRoute
	{
		asCScriptFunction* Function = nullptr;
		const FAngelscriptFunctionRoute* Route = nullptr;
	};
	TArray<FFunctionAndRoute> OrderedFunctions;
	OrderedFunctions.Reserve(JIT.FunctionsToGenerate.Num());
	for (const TPair<asCScriptFunction*,
		FAngelscriptBytecodeJIT::FGenerateFunction>& FunctionPair :
		JIT.FunctionsToGenerate)
	{
		const FAngelscriptFunctionRoute* const* RoutePtr = RouteByFunction.Find(FunctionPair.Key);
		const FAngelscriptFunctionRoute* const Route = RoutePtr != nullptr ? *RoutePtr : nullptr;
		// CollectModuleFunctionsForGeneration also sees VM-generated helpers
		// such as a script class' synthetic StaticClass function. A Provider is
		// defined by the current verified artifact publication, so candidates
		// with no verified route are intentionally outside this generation.
		if (Route == nullptr || !Route->bHasVerifiedArtifactIdentity)
		{
			continue;
		}
		if (Route->ModuleKey.Hash.IsZero()
			|| Route->Identity.FunctionKey.Hash.IsZero()
			|| Route->Identity.Content.Execution.IsZero()
			|| Route->Identity.Content.Debug.IsZero())
		{
			return Fail(FString::Printf(
				TEXT("StaticJIT Provider generation failed: function '%s' has no complete current stable artifact identity."),
				ANSI_TO_TCHAR(FunctionPair.Key->GetDeclaration())));
		}
		if (!(Route->Identity.Profile.Hash
			== Settings.ArtifactProfile.Hash))
		{
			return Fail(FString::Printf(
				TEXT("StaticJIT Provider generation failed: function %s uses profile %s, expected %s."),
				*Route->Identity.FunctionKey.Hash.ToHexString(),
				*Route->Identity.Profile.Hash.ToHexString(),
				*Settings.ArtifactProfile.Hash.ToHexString()));
		}
		OrderedFunctions.Add({FunctionPair.Key, Route});
	}
	if (OrderedFunctions.IsEmpty())
	{
		return Fail(TEXT("StaticJIT Provider generation failed: module has no eligible script functions."));
	}
	OrderedFunctions.Sort([](
		const FFunctionAndRoute& Left,
		const FFunctionAndRoute& Right)
	{
		if (!(Left.Route->ModuleKey == Right.Route->ModuleKey))
		{
			return Left.Route->ModuleKey.Hash < Right.Route->ModuleKey.Hash;
		}
		return Left.Route->Identity.FunctionKey.Hash
			< Right.Route->Identity.FunctionKey.Hash;
	});

	FAngelscriptCacheService* const CacheService =
		RuntimeEngine->GetCacheService();
	const FAngelscriptCacheLifecyclePublications Publications =
		CacheService != nullptr
			? CacheService->GetLifecyclePublications()
			: FAngelscriptCacheLifecyclePublications{};
	const FAngelscriptCacheSuccessfulPublicationDto* const CurrentPublication =
		OverridePublication != nullptr
		? OverridePublication : Publications.Current.Get();
	if (CurrentPublication == nullptr)
	{
		return Fail(TEXT("StaticJIT Provider generation failed: the current verified artifact publication is unavailable."));
	}
	if (!(CurrentPublication->Profile.Hash
		== Settings.ArtifactProfile.Hash))
	{
		return Fail(TEXT("StaticJIT Provider generation failed: the current artifact publication uses a different profile."));
	}
	TMap<FAngelscriptStableModuleKey, const FAngelscriptCacheCleanModuleArtifacts*> PublishedModuleByKey;
	PublishedModuleByKey.Reserve(CurrentPublication->Modules.Num());
	for (const FAngelscriptCacheCleanModuleArtifacts& Candidate : CurrentPublication->Modules)
	{
		PublishedModuleByKey.Add(Candidate.ModuleKey, &Candidate);
	}
	for (const FFunctionAndRoute& FunctionAndRoute : OrderedFunctions)
	{
		const FAngelscriptCacheCleanModuleArtifacts* const* PublishedModulePtr =
			PublishedModuleByKey.Find(FunctionAndRoute.Route->ModuleKey);
		const FAngelscriptCacheCleanModuleArtifacts* const PublishedModule =
			PublishedModulePtr != nullptr ? *PublishedModulePtr : nullptr;
		const FAngelscriptFunctionArtifactReferenceSet* const ReferenceSet =
			PublishedModule != nullptr
				? PublishedModule->ValidatedFunctionArtifactReferenceSets.
					FindByPredicate(
						[FunctionKey = FunctionAndRoute.Route->Identity.FunctionKey](
							const FAngelscriptFunctionArtifactReferenceSet& Candidate)
						{
							return Candidate.FunctionKey == FunctionKey;
						})
				: nullptr;
		if (ReferenceSet == nullptr)
		{
			return Fail(FString::Printf(
				TEXT("StaticJIT Provider generation failed: function %s has no verified stable reference set."),
				*FunctionAndRoute.Route->Identity.FunctionKey.Hash.ToHexString()));
		}
		if (PublishedModule == nullptr
			|| FunctionAndRoute.Function == nullptr
			|| FunctionAndRoute.Function->module == nullptr)
		{
			return Fail(TEXT("StaticJIT Provider generation failed: verified function has no published module owner."));
		}
		JIT.StableProviderModuleKeys.FindOrAdd(
			FunctionAndRoute.Function->module) = PublishedModule->ModuleKey;
		TArray<FAngelscriptArtifactReference>& EffectiveReferences =
			JIT.StableProviderReferences.FindOrAdd(FunctionAndRoute.Function);
		EffectiveReferences = ReferenceSet->RequiredReferences;
		CollectStableProviderStringLiteralReferences(
			*FunctionAndRoute.Function, *ScriptEngine, EffectiveReferences);
		EffectiveReferences.Sort();
		for (int32 ReferenceIndex = 0;
			ReferenceIndex < EffectiveReferences.Num();
			++ReferenceIndex)
		{
			const FAngelscriptArtifactReference& Reference =
				EffectiveReferences[ReferenceIndex];
			if (Reference.Kind
				!= EAngelscriptArtifactReferenceKind::ScriptFunction)
			{
				continue;
			}
			const FAngelscriptFunctionRoute* const* ReferencedRoutePtr =
				RouteByStableKey.Find(Reference.StableKey);
			const FAngelscriptFunctionRoute* const ReferencedRoute =
				ReferencedRoutePtr != nullptr ? *ReferencedRoutePtr : nullptr;
			if (ReferencedRoute != nullptr)
			{
				JIT.StableProviderFunctionReferenceSlots.
					FindOrAdd(FunctionAndRoute.Function).Add(
						static_cast<asCScriptFunction*>(ReferencedRoute->Function),
						static_cast<uint32>(ReferenceIndex));
			}
		}
	}
	for (asUINT ModuleIndex = 0;
		ModuleIndex < ScriptEngine->scriptModules.GetLength();
		++ModuleIndex)
	{
		asCModule* const CurrentModule =
			ScriptEngine->scriptModules[ModuleIndex];
		if (CurrentModule == nullptr)
		{
			continue;
		}
		for (asUINT TypeIndex = 0;
			TypeIndex < CurrentModule->classTypes.GetLength();
			++TypeIndex)
		{
			if (asCObjectType* const ObjectType =
				CurrentModule->classTypes[TypeIndex])
			{
				JIT.DetectScriptType(ObjectType);
			}
		}
	}

	auto FindUnsupportedBytecodeOpcode = [](const asCScriptFunction* Fn) -> asEBCInstr
	{
		if (Fn == nullptr || Fn->scriptData == nullptr)
		{
			return asBC_MAXBYTECODE;
		}
		const asDWORD* BC = Fn->scriptData->byteCode.AddressOf();
		const asDWORD* BCEnd = BC + Fn->scriptData->byteCode.GetLength();
		while (BC < BCEnd)
		{
			const asEBCInstr Op = static_cast<asEBCInstr>(*reinterpret_cast<const asBYTE*>(BC));
			switch (Op)
			{
			case asBC_AddPtr:
			case asBC_BindPtr:
			case asBC_RemovePtr:
			case asBC_ClearPtr:
			case asBC_ClonePtr:
			case asBC_NativeCallableRead:
			case asBC_NativeCallableWrite:
			case asBC_CallableIsBound:
			case asBC_CallPtr:
			case asBC_FuncPtr:
				return Op;
			default:
				break;
			}
			BC += asBCTypeSize[asBCInfo[Op].type];
		}
		return asBC_MAXBYTECODE;
	};

	TMap<asIScriptFunction*, FString> UnsupportedFunctions;
	for (const FFunctionAndRoute& FunctionAndRoute : OrderedFunctions)
	{
		const asEBCInstr BadOp = FindUnsupportedBytecodeOpcode(FunctionAndRoute.Function);
		if (BadOp != asBC_MAXBYTECODE)
		{
			UnsupportedFunctions.Add(
				FunctionAndRoute.Function,
				FString::Printf(TEXT("Unsupported bytecode opcode %s (%d); falling back to VM."),
					ANSI_TO_TCHAR(asBCInfo[BadOp].name), static_cast<int32>(BadOp)));
			continue;
		}
		FAngelscriptBytecodeJIT::FGenerateFunction& Generate =
			JIT.FunctionsToGenerate.FindChecked(FunctionAndRoute.Function);
		Generate.FunctionSymbolName =
			FAngelscriptJITGeneration::BuildSymbolPrefix(
				FunctionAndRoute.Route->Identity.FunctionKey,
				FunctionAndRoute.Route->Identity.Content.Execution);
		JIT.UsedUniqueNames.Add(Generate.FunctionSymbolName);
		JIT.AnalyzeScriptFunction(FunctionAndRoute.Function, Generate);
	}
	for (const FFunctionAndRoute& FunctionAndRoute : OrderedFunctions)
	{
		if (UnsupportedFunctions.Contains(FunctionAndRoute.Function))
		{
			continue;
		}
		FAngelscriptBytecodeJIT::FGenerateFunction& Generate =
			JIT.FunctionsToGenerate.FindChecked(FunctionAndRoute.Function);
		JIT.GenerateCppCode(FunctionAndRoute.Function, Generate);
	}
	if (!JIT.StableProviderReferenceError.IsEmpty())
	{
		return Fail(JIT.StableProviderReferenceError);
	}

	FAngelscriptJITGenerationRequest Request;
	Request.TargetProfile = Settings.TargetProfile;
	Request.ProviderId = Settings.ProviderId;
	Request.ProviderName = Settings.ProviderName;
	Request.CppNamespace = Settings.CppNamespace;
	Request.OwnerModuleName = Settings.OwnerModuleName;
	Request.ArtifactProfile = Settings.ArtifactProfile;
	Request.NativeEnvironmentFingerprint =
		Settings.NativeEnvironmentFingerprint;
	TMap<asIScriptModule*, TSharedPtr<FAngelscriptModuleDesc>> ModuleDescs;
	TSet<FAngelscriptStableModuleKey> AddedRequestModuleKeys;
	AddedRequestModuleKeys.Reserve(PublishedModuleByKey.Num());
	for (const FFunctionAndRoute& FunctionAndRoute : OrderedFunctions)
	{
		const FAngelscriptCacheCleanModuleArtifacts* const* PublishedModulePtr =
			PublishedModuleByKey.Find(FunctionAndRoute.Route->ModuleKey);
		const FAngelscriptCacheCleanModuleArtifacts* const PublishedModule =
			PublishedModulePtr != nullptr ? *PublishedModulePtr : nullptr;
		if (PublishedModule == nullptr
			|| PublishedModule->CanonicalModuleName.IsEmpty())
		{
			return Fail(FString::Printf(
				TEXT("StaticJIT Provider generation failed: current publication does not name module %s."),
				*FunctionAndRoute.Route->ModuleKey.Hash.ToHexString()));
		}
		asIScriptModule* const ScriptFunctionModule =
			static_cast<asCScriptFunction*>(FunctionAndRoute.Function)->module;
		TSharedPtr<FAngelscriptModuleDesc>& ModuleDesc =
			ModuleDescs.FindOrAdd(ScriptFunctionModule);
		if (!ModuleDesc.IsValid())
		{
			ModuleDesc = RuntimeEngine->GetModule(ScriptFunctionModule);
		}
		if (!ModuleDesc.IsValid() || ModuleDesc->Code.Num() != 1
			|| ModuleDesc->Code[0].VirtualPath.IsEmpty())
		{
			return Fail(FString::Printf(
				TEXT("StaticJIT Provider generation requires module %s to resolve to exactly one virtual AngelScript source."),
				*PublishedModule->CanonicalModuleName));
		}
		if (!AddedRequestModuleKeys.Contains(PublishedModule->ModuleKey))
		{
			AddedRequestModuleKeys.Add(PublishedModule->ModuleKey);
			Request.Modules.Add({PublishedModule->ModuleKey,
				PublishedModule->CanonicalModuleName,
				ModuleDesc->Code[0].VirtualPath});
		}
	}

	TSet<FString> HeaderSet;
	for (const TPair<asIScriptModule*, TSharedPtr<FJITFile>>& FilePair :
		JIT.JITFiles)
	{
		if (!FilePair.Value.IsValid())
		{
			continue;
		}
		for (const FString& Header : FilePair.Value->Headers)
		{
			HeaderSet.Add(Header);
		}
	}
	for (const TPair<FString, TSharedPtr<
		FAngelscriptBytecodeJIT::FSharedHeader>>& HeaderPair : JIT.SharedHeaders)
	{
		if (!HeaderPair.Value.IsValid())
		{
			continue;
		}
		for (const FString& Include : HeaderPair.Value->Includes)
		{
			HeaderSet.Add(Include);
		}
	}

	TArray<FString> SortedHeaders = HeaderSet.Array();
	auto StableStringLess = [](const FString& Left, const FString& Right)
	{
		return FAngelscriptArtifactCanonicalWriter::CompareCanonicalUtf8Strings(
			Left, Right) < 0;
	};
	SortedHeaders.Sort(StableStringLess);

	Request.ModuleSourcePreamble = PROVIDER_STANDARD_HEADER;
	for (const FString& Header : SortedHeaders)
	{
		Request.ModuleSourcePreamble += Header + TEXT("\n");
	}
	Request.ModuleSourcePreamble += TEXT("\n") + STANDARD_INCLUDES + TEXT("\n");
	Request.ModuleSourcePreamble += TEXT("\n");

	TArray<TPair<FString, TSharedPtr<
		FAngelscriptBytecodeJIT::FSharedHeader>>> SortedSharedHeaders;
	for (const TPair<FString, TSharedPtr<
		FAngelscriptBytecodeJIT::FSharedHeader>>& HeaderPair : JIT.SharedHeaders)
	{
		SortedSharedHeaders.Add(HeaderPair);
	}
	SortedSharedHeaders.Sort([&StableStringLess](const auto& Left, const auto& Right)
	{
		return StableStringLess(Left.Key, Right.Key);
	});
	for (const auto& HeaderPair : SortedSharedHeaders)
	{
		if (!HeaderPair.Value.IsValid())
		{
			continue;
		}
		for (const FString& Content : HeaderPair.Value->Content)
		{
			Request.ModuleSourcePreamble += Content;
			if (!Content.EndsWith(TEXT("\n")))
			{
				Request.ModuleSourcePreamble += TEXT("\n");
			}
		}
	}
	Request.ModuleSourceFooter = PROVIDER_STANDARD_FOOTER;
	Request.ProviderSourcePreamble =
		TEXT("#include \"StaticJIT/StaticJITHeader.h\"\n\n");

	for (const FFunctionAndRoute& FunctionAndRoute : OrderedFunctions)
	{
		if (UnsupportedFunctions.Contains(FunctionAndRoute.Function))
		{
			continue;
		}
		const FAngelscriptBytecodeJIT::FGenerateFunction& GeneratedCode =
			JIT.FunctionsToGenerate.FindChecked(FunctionAndRoute.Function);
		FAngelscriptJITGenerationFunction& Function =
			Request.Functions.Emplace_GetRef();
		Function.ModuleKey = FunctionAndRoute.Route->ModuleKey;
		Function.FunctionKey =
			FunctionAndRoute.Route->Identity.FunctionKey;
		Function.ExecutionHash =
			FunctionAndRoute.Route->Identity.Content.Execution;
		Function.DebugHash =
			FunctionAndRoute.Route->Identity.Content.Debug;
		Function.CanonicalDeclaration =
			FunctionAndRoute.Route->CanonicalDeclaration;
		const TSharedPtr<FAngelscriptModuleDesc>* const ModuleDescPtr =
			ModuleDescs.Find(static_cast<asCScriptFunction*>(FunctionAndRoute.Function)->module);
		const char* const ScriptSectionAnsi =
			FunctionAndRoute.Function->GetScriptSectionName();
		if (ModuleDescPtr == nullptr || !ModuleDescPtr->IsValid()
			|| (ScriptSectionAnsi == nullptr && (*ModuleDescPtr)->Code.IsEmpty()))
		{
			return Fail(FString::Printf(
				TEXT("StaticJIT Provider generation cannot resolve source metadata for function %s."),
				*Function.FunctionKey.Hash.ToHexString()));
		}
		const FString ScriptSection = ScriptSectionAnsi != nullptr
			? ANSI_TO_TCHAR(ScriptSectionAnsi)
			: (*ModuleDescPtr)->Code[0].VirtualPath;
		const FAngelscriptModuleDesc::FCodeSection* CodeSection =
			(*ModuleDescPtr)->Code.FindByPredicate(
				[&ScriptSection](
					const FAngelscriptModuleDesc::FCodeSection& Candidate)
				{
					return ScriptSection.Equals(Candidate.AbsoluteFilename,
							ESearchCase::CaseSensitive)
						|| ScriptSection.Equals(Candidate.VirtualPath,
							ESearchCase::CaseSensitive)
						|| ScriptSection.Equals(Candidate.RelativeFilename,
							ESearchCase::CaseSensitive)
						|| (!Candidate.AbsoluteFilename.IsEmpty()
							&& ScriptSection.Equals(Candidate.AbsoluteFilename,
								ESearchCase::IgnoreCase));
				});
		if (CodeSection == nullptr
			&& (*ModuleDescPtr)->Code.Num() == 1
			&& ScriptSection.Equals((*ModuleDescPtr)->ModuleName, ESearchCase::CaseSensitive))
		{
			CodeSection = &(*ModuleDescPtr)->Code[0];
		}
		if (CodeSection == nullptr || CodeSection->VirtualPath.IsEmpty())
		{
			return Fail(FString::Printf(
				TEXT("StaticJIT Provider generation cannot map section %s to a virtual source for function %s."),
				*ScriptSection,
				*Function.FunctionKey.Hash.ToHexString()));
		}
		Function.SourceSection = CodeSection->VirtualPath;
		// Prefer the declaration itself over the first bytecode line. Compiler-
		// generated class functions (default constructors, factories,
		// __InitDefaults, and destructors) intentionally carry declaredAt=0 in
		// this AngelScript fork, so map those back to their owning/returned type's
		// declaration before falling back to the preprocessor's class descriptor
		// and finally bytecode debug information.
		asCTypeInfo* DeclaringType =
			FunctionAndRoute.Function->objectType;
		if (DeclaringType == nullptr)
		{
			DeclaringType =
				FunctionAndRoute.Function->returnType.GetTypeInfo();
		}
		int32 PackedSourceLocation =
			FunctionAndRoute.Function->scriptData != nullptr
				? FunctionAndRoute.Function->scriptData->declaredAt : 0;
		if ((PackedSourceLocation & 0xFFFFF) == 0)
		{
			if (DeclaringType != nullptr
				&& (DeclaringType->declaredAt & 0xFFFFF) != 0)
			{
				PackedSourceLocation = DeclaringType->declaredAt;
			}
		}
		if ((PackedSourceLocation & 0xFFFFF) == 0
			&& DeclaringType != nullptr)
		{
			const TSharedRef<FAngelscriptClassDesc>* const ClassDesc =
				(*ModuleDescPtr)->Classes.FindByPredicate(
					[DeclaringType](
						const TSharedRef<FAngelscriptClassDesc>& Candidate)
					{
						return Candidate->ScriptType == DeclaringType;
					});
			if (ClassDesc != nullptr && (*ClassDesc)->LineNumber > 0)
			{
				PackedSourceLocation = (*ClassDesc)->LineNumber & 0xFFFFF;
			}
		}
		if ((PackedSourceLocation & 0xFFFFF) == 0)
		{
			PackedSourceLocation =
				FunctionAndRoute.Function->GetLineNumber(0, nullptr);
		}
		Function.SourceLine = static_cast<uint32>(
			FMath::Max(1, PackedSourceLocation & 0xFFFFF));
		Function.SourceColumn = static_cast<uint32>(
			FMath::Max(1, PackedSourceLocation >> 20));
		Function.bHasVMEntry = true;
		Function.bHasRawEntry = true;
		Function.bHasParmsEntry = GeneratedCode.bHasParmsEntry;
		Function.EntryAbiHash =
			FAngelscriptJITGeneration::BuildEntryAbiHash(
				FunctionAndRoute.Route->CanonicalDeclaration,
				Function.bHasVMEntry,
				Function.bHasRawEntry,
				Function.bHasParmsEntry);
		Function.VMEntrySymbol =
			GeneratedCode.FunctionSymbolName + TEXT("_VMEntry");
		Function.RawEntrySymbol = GeneratedCode.FunctionSymbolName;
		Function.ParmsEntrySymbol = GeneratedCode.bHasParmsEntry
			? GeneratedCode.FunctionSymbolName + TEXT("_ParmsEntry") : FString();
		Function.RawEntryDeclaration = GeneratedCode.FunctionDeclaration;
		const FAngelscriptCacheCleanModuleArtifacts* const* PublishedModulePtr =
			PublishedModuleByKey.Find(Function.ModuleKey);
		const FAngelscriptCacheCleanModuleArtifacts* const PublishedModule =
			PublishedModulePtr != nullptr ? *PublishedModulePtr : nullptr;
		if (PublishedModule == nullptr)
		{
			return Fail(FString::Printf(
				TEXT("StaticJIT Provider generation failed: current publication does not contain module %s."),
				*Function.ModuleKey.Hash.ToHexString()));
		}
		const TArray<FAngelscriptArtifactReference>* const EffectiveReferences =
			JIT.StableProviderReferences.Find(FunctionAndRoute.Function);
		if (EffectiveReferences == nullptr)
		{
			return Fail(FString::Printf(
				TEXT("StaticJIT Provider generation failed: function %s has no verified stable reference set."),
				*Function.FunctionKey.Hash.ToHexString()));
		}
		for (const FAngelscriptArtifactReference& Reference
			: *EffectiveReferences)
		{
			if (!Reference.IsValid() || Reference.ExpectedAbi.IsZero())
			{
				return Fail(FString::Printf(
					TEXT("StaticJIT Provider generation failed: function %s has an incomplete stable reference."),
					*Function.FunctionKey.Hash.ToHexString()));
			}
			Function.References.Add({
				EAngelscriptJITReferenceSlotFlags::None,
				Reference});
		}
		const FString DebugFilenameSymbol =
			TEXT("MODULENAME_") + GeneratedCode.FunctionSymbolName;
		Function.ImplementationTemplate = FString::Printf(
			TEXT("#if AS_JIT_DEBUG_CALLSTACKS\n")
			TEXT("#undef SCRIPT_DEBUG_FILENAME\n")
			TEXT("static const char* %s = \"%s\";\n")
			TEXT("#define SCRIPT_DEBUG_FILENAME %s\n")
			TEXT("#endif\n\n"),
			*DebugFilenameSymbol,
			ANSI_TO_TCHAR((static_cast<asCScriptFunction*>(FunctionAndRoute.Function)->module ? static_cast<asCScriptFunction*>(FunctionAndRoute.Function)->module->GetName() : "")),
			*DebugFilenameSymbol);
		Function.ImplementationTemplate += GeneratedCode.EmittedFunctionContent;
	}

	OutOutput.Modules = MoveTemp(Request.Modules);
	OutOutput.ModuleSourcePreamble = MoveTemp(Request.ModuleSourcePreamble);
	OutOutput.ModuleSourceFooter = MoveTemp(Request.ModuleSourceFooter);
	OutOutput.ProviderSourcePreamble = MoveTemp(Request.ProviderSourcePreamble);
	OutOutput.Functions.Reserve(Request.Functions.Num() + UnsupportedFunctions.Num());
	for (FAngelscriptJITGenerationFunction& Function : Request.Functions)
	{
		FAngelscriptStaticJITFunctionResult& Result =
			OutOutput.Functions.Emplace_GetRef();
		Result.Disposition =
			EAngelscriptStaticJITFunctionDisposition::Emitted;
		Result.ActualBackendId =
			FAngelscriptStaticJITBackendId::Bytecode();
		Result.FunctionKey = Function.FunctionKey;
		Result.EmittedFunction = MoveTemp(Function);
	}
	for (const FFunctionAndRoute& FunctionAndRoute : OrderedFunctions)
	{
		if (const FString* Reason = UnsupportedFunctions.Find(FunctionAndRoute.Function))
		{
			FAngelscriptStaticJITFunctionResult& Result =
				OutOutput.Functions.Emplace_GetRef();
			Result.Disposition =
				EAngelscriptStaticJITFunctionDisposition::Unsupported;
			Result.ActualBackendId =
				FAngelscriptStaticJITBackendId::Bytecode();
			Result.FunctionKey = FunctionAndRoute.Route->Identity.FunctionKey;
			Result.Detail = *Reason;
		}
	}
	return true;
}

namespace AngelscriptBytecodeStaticBackend_Private
{
	static bool UsesGeneratedWorldContextParameter(
		const FAngelscriptFunctionDesc& Descriptor)
	{
		if (!Descriptor.bIsStatic || Descriptor.ScriptFunction == nullptr)
		{
			return false;
		}
		const FString* const ExplicitWorldContext =
			Descriptor.Meta.Find(FName(TEXT("WorldContext")));
		if (ExplicitWorldContext == nullptr
			|| ExplicitWorldContext->IsEmpty())
		{
			return true;
		}
		return !Descriptor.Arguments.ContainsByPredicate(
			[ExplicitWorldContext](
				const FAngelscriptArgumentDesc& Argument)
			{
				return Argument.ArgumentName == *ExplicitWorldContext;
			});
	}

	static void CollectGeneratedWorldContextParmsSuppressions(
		const FAngelscriptStaticJITCompiledSourceGraph& Graph,
		TArray<asIScriptFunction*>& OutFunctions)
	{
		for (const FAngelscriptModuleDesc* const ModuleDesc
			: Graph.ResolvedModuleDescriptors)
		{
			if (ModuleDesc == nullptr)
			{
				continue;
			}
			for (const TSharedRef<FAngelscriptClassDesc>& ClassRef
				: ModuleDesc->Classes)
			{
				const FAngelscriptClassDesc& ClassDesc = ClassRef.Get();
				if (!ClassDesc.bIsStaticsClass)
				{
					continue;
				}
				for (const TSharedRef<FAngelscriptFunctionDesc>& FunctionRef
					: ClassDesc.Methods)
				{
					const FAngelscriptFunctionDesc& FunctionDesc =
						FunctionRef.Get();
					if (UsesGeneratedWorldContextParameter(FunctionDesc))
					{
						OutFunctions.AddUnique(
							FunctionDesc.ScriptFunction);
					}
				}
			}
		}
	}

	static bool IsLegacyProviderAdoptionCompatible(
		const asCScriptFunction* ScriptFunction)
	{
		// The product default still publishes its current route domain from the
		// LEGACY compiler. Canonical lifetime planning can now make a script
		// destructor available to the Bytecode fallback backend, but the LEGACY
		// route domain does not publish that function. Keep it as an exact
		// per-function VM fallback until the default route domain and native
		// object-frame lifetime ABI cut over together. The authoritative trait,
		// rather than declaration spelling, defines this temporary boundary.
		return ScriptFunction != nullptr
			&& !ScriptFunction->traits.GetTrait(asTRAIT_DESTRUCTOR);
	}

	static bool BuildGenerationSnapshotAdapters(
		const FAngelscriptStaticJITBackendRequest& Request,
		FAngelscriptFunctionRouteSnapshot& OutRoutes,
		FAngelscriptCacheSuccessfulPublicationDto& OutPublication,
		FString* OutError)
	{
		OutRoutes = {};
		OutRoutes.Generation.Value = 1;
		OutPublication = {};
		OutPublication.Kind =
			EAngelscriptCacheSuccessfulCompileKind::Initial;
		OutPublication.Disposition =
			EAngelscriptCachePublicationDisposition::Current;
		OutPublication.Profile = Request.CompiledSourceGraph.Settings.
			ArtifactProfile;

		for (const FAngelscriptStaticJITCompiledFunctionView& Function
			: Request.CompiledSourceGraph.Functions)
		{
			if (!Function.bHasVerifiedArtifactIdentity
				|| !Function.bHasVerifiedArtifactReferences)
			{
				continue;
			}
			if (Function.EngineLocalFunction == nullptr
				|| Function.ModuleKey.Hash.IsZero()
				|| Function.FunctionKey.Hash.IsZero())
			{
				if (OutError != nullptr)
				{
					*OutError = TEXT(
						"StaticJIT generation snapshot contains an invalid verified function view.");
				}
				return false;
			}
			const asCScriptFunction* const ScriptFunction =
				static_cast<const asCScriptFunction*>(
					Function.EngineLocalFunction);
			if (!IsLegacyProviderAdoptionCompatible(ScriptFunction))
			{
				continue;
			}

			FAngelscriptFunctionRoute& Route =
				OutRoutes.FunctionRoutes.Emplace_GetRef();
			Route.Generation = OutRoutes.Generation;
			Route.ModuleKey = Function.ModuleKey;
			Route.Identity.FunctionKey = Function.FunctionKey;
			Route.Identity.Content.Execution = Function.ExecutionHash;
			Route.Identity.Content.Debug = Function.DebugHash;
			Route.Identity.Profile = OutPublication.Profile;
			Route.CanonicalDeclaration = Function.CanonicalDeclaration;
			Route.Function = Function.EngineLocalFunction;
			Route.NumericFunctionId = Function.EngineLocalFunction->GetId();
			Route.bHasVerifiedArtifactIdentity = true;

			FAngelscriptCacheCleanModuleArtifacts* Module =
				OutPublication.Modules.FindByPredicate(
					[&Function](const auto& Candidate)
					{
						return Candidate.ModuleKey == Function.ModuleKey;
					});
			if (Module == nullptr)
			{
				Module = &OutPublication.Modules.Emplace_GetRef();
				Module->ModuleKey = Function.ModuleKey;
				Module->CanonicalModuleName = UTF8_TO_TCHAR(
					(static_cast<asCScriptFunction*>(Function.EngineLocalFunction)->module ? static_cast<asCScriptFunction*>(Function.EngineLocalFunction)->module->GetName() : ""));
			}
			FAngelscriptFunctionArtifactIdentity Identity;
			Identity.FunctionKey = Function.FunctionKey;
			Identity.Content.Execution = Function.ExecutionHash;
			Identity.Content.Debug = Function.DebugHash;
			Identity.Profile = OutPublication.Profile;
			Module->ValidatedFunctionArtifactIdentities.Add(Identity);

			FAngelscriptFunctionArtifactReferenceSet& References =
				Module->ValidatedFunctionArtifactReferenceSets.
					Emplace_GetRef();
			References.FunctionKey = Function.FunctionKey;
			for (const FAngelscriptStaticJITDependencyView& Dependency
				: Request.CompiledSourceGraph.Dependencies)
			{
				if (Dependency.OwnerFunctionKey == Function.FunctionKey)
				{
					References.RequiredReferences.AddUnique(
						Dependency.Reference);
				}
			}
			References.RequiredReferences.Sort();
			for (const FAngelscriptStaticJITSemanticDependencyView& Dependency
				: Request.CompiledSourceGraph.SemanticDependencies)
			{
				if (Dependency.OwnerFunctionKey != Function.FunctionKey)
				{
					continue;
				}
				FAngelscriptArtifactSemanticDependency Semantic;
				Semantic.Kind = Dependency.Kind;
				Semantic.Target = Dependency.Reference;
				Semantic.ExpectedContentOrValue =
					Dependency.ExpectedContentOrValue;
				References.SemanticDependencies.AddUnique(Semantic);
			}
			References.SemanticDependencies.Sort();
		}
		OutRoutes.VmRouteCount = OutRoutes.FunctionRoutes.Num();
		return true;
	}

	class FBackend final : public IAngelscriptStaticJITBackend
	{
	public:
		bool Generate(
			const FAngelscriptStaticJITBackendRequest& Request,
			FAngelscriptStaticJITBackendOutput& OutOutput,
			FString* OutError) override
		{
			if (!Request.CompiledSourceGraph.Functions.IsEmpty())
			{
				FAngelscriptFunctionRouteSnapshot Routes;
				FAngelscriptCacheSuccessfulPublicationDto Publication;
				TArray<asITypeInfo*> TargetMaterializedScriptTypes;
				TArray<asIScriptFunction*>
					SuppressedParmsEntryFunctions;
				for (const FAngelscriptStaticJITCompiledTypeView& Type
					: Request.CompiledSourceGraph.Types)
				{
					if (Type.bTargetMaterializesScriptReflection)
					{
						TargetMaterializedScriptTypes.Add(Type.EngineLocalType);
					}
				}
				if (!BuildGenerationSnapshotAdapters(
					Request, Routes, Publication, OutError))
				{
					return false;
				}
				CollectGeneratedWorldContextParmsSuppressions(
					Request.CompiledSourceGraph,
					SuppressedParmsEntryFunctions);
				return GenerateStaticJITProviderBackendOutputImpl(
					Request.CompiledSourceGraph.Modules,
					Request.CompiledSourceGraph.Settings,
					OutOutput,
					OutError,
					&Routes,
					&Publication,
					TargetMaterializedScriptTypes,
					SuppressedParmsEntryFunctions,
					Request.CompiledSourceGraph.Functions);
			}
			return GenerateStaticJITProviderBackendOutputImpl(
				Request.CompiledSourceGraph.Modules,
				Request.CompiledSourceGraph.Settings,
				OutOutput,
				OutError,
				nullptr,
				nullptr);
		}
	};

	class FFactory final : public IAngelscriptStaticJITBackendFactory
	{
	public:
		FAngelscriptStaticJITBackendId GetBackendId() const override
		{
			return FAngelscriptStaticJITBackendId::Bytecode();
		}

		TUniquePtr<IAngelscriptStaticJITBackend> CreateBackend() const override
		{
			return MakeUnique<FBackend>();
		}
	};

	static FFactory GFactory;
}

FAngelscriptStaticJITBackendRegistry&
GetAngelscriptStaticJITBackendRegistry()
{
	static FAngelscriptStaticJITBackendRegistry Registry;
	return Registry;
}

bool RegisterAngelscriptBytecodeJITBackend(FString* OutError)
{
	FAngelscriptStaticJITBackendRegistry& Registry =
		GetAngelscriptStaticJITBackendRegistry();
	const IAngelscriptStaticJITBackendFactory* const Existing =
		Registry.FindFactory(FAngelscriptStaticJITBackendId::Bytecode());
	if (Existing == &AngelscriptBytecodeStaticBackend_Private::GFactory)
	{
		return true;
	}
	if (Existing != nullptr)
	{
		if (OutError != nullptr)
		{
			*OutError = TEXT(
				"StaticJIT backend registration rejected duplicate 'bytecode' factory.");
		}
		return false;
	}

	const FAngelscriptStaticJITBackendRegistrationResult Result =
		Registry.RegisterFactory(
			AngelscriptBytecodeStaticBackend_Private::GFactory);
	if (!Result.IsAccepted())
	{
		if (OutError != nullptr)
		{
			*OutError = TEXT(
				"StaticJIT failed to register the built-in 'bytecode' backend.");
		}
		return false;
	}
	return true;
}

bool GenerateStaticJITProviderArtifacts(
	const FAngelscriptStaticJITProviderGenerationRequest& Request,
	FAngelscriptStaticJITGeneratorOutput& OutOutput,
	FString* OutError)
{
	OutOutput = {};
	auto Fail = [OutError](const FString& Detail)
	{
		if (OutError != nullptr)
		{
			*OutError = Detail;
		}
		return false;
	};

	FAngelscriptStaticJITGenerationProfile RequiredProfile;
	FString ProfileError;
	if (!FAngelscriptStaticJITGenerationProfile::TryCreate(
		Request.BackendId, Request.Settings.TargetProfile,
		RequiredProfile, &ProfileError))
	{
		return Fail(ProfileError);
	}
	if (Request.CompiledSourceGraph.IsEmpty())
	{
		return Fail(TEXT(
			"StaticJIT generation requires a complete compiled source graph."));
	}
	if (!RegisterAngelscriptBytecodeJITBackend(OutError))
	{
		return false;
	}
	if (Request.BackendId == FAngelscriptStaticJITBackendId::TypedAST()
		&& (!Request.TypedASTJITCapabilityProfile.IsValid()
			|| !Request.TypedASTJITExecutionRequirements.IsValid()))
	{
		return Fail(TEXT(
			"TypedASTJIT generation requires one explicit valid capability profile and execution-requirements snapshot."));
	}
	if (Request.BackendId == FAngelscriptStaticJITBackendId::TypedAST()
		&& !RegisterAngelscriptTypedASTJITBackend(OutError))
	{
		return false;
	}

	asIScriptModule* const FirstModule = Request.CompiledSourceGraph[0];
	asCScriptEngine* const ScriptEngine = FirstModule != nullptr
		? reinterpret_cast<asCScriptEngine*>(FirstModule->GetEngine())
		: nullptr;
	FAngelscriptEngine* const RuntimeEngine =
		FAngelscriptEngine::TryGetByScriptEngine(ScriptEngine);
	if (ScriptEngine == nullptr || RuntimeEngine == nullptr)
	{
		return Fail(TEXT(
			"StaticJIT compiled source graph has no Runtime Engine owner."));
	}
	for (asIScriptModule* Module : Request.CompiledSourceGraph)
	{
		if (Module == nullptr || Module->GetEngine() != ScriptEngine)
		{
			return Fail(TEXT(
				"StaticJIT compiled source graph must belong to one Runtime Engine."));
		}
	}
	FAngelscriptEngineScope RuntimeEngineScope(*RuntimeEngine);

	const TConstArrayView<asIScriptModule*> EmitModules =
		Request.EmitModuleSet.IsEmpty()
		? Request.CompiledSourceGraph
		: Request.EmitModuleSet;
	const FAngelscriptStaticJITGenerationSnapshot* const GenerationSnapshot =
		Request.GenerationSnapshot.Get();
	if (GenerationSnapshot != nullptr
		&& !(GenerationSnapshot->ArtifactProfile.Hash
			== Request.Settings.ArtifactProfile.Hash))
	{
		return Fail(TEXT(
			"StaticJIT generation snapshot uses a different artifact Profile."));
	}
	if (GenerationSnapshot != nullptr
		&& GenerationSnapshot->Modules.Num()
			!= Request.CompiledSourceGraph.Num())
	{
		return Fail(FString::Printf(TEXT(
			"StaticJIT generation snapshot must exactly match the complete compiled source graph: SnapshotModules=%d CompiledModules=%d."),
			GenerationSnapshot->Modules.Num(),
			Request.CompiledSourceGraph.Num()));
	}
	const TSharedPtr<const FAngelscriptFunctionRouteSnapshot,
		ESPMode::ThreadSafe> Routes = GenerationSnapshot == nullptr
		? RuntimeEngine->GetFunctionRouteSnapshot() : nullptr;
	if (GenerationSnapshot == nullptr && !Routes.IsValid())
	{
		return Fail(TEXT(
			"StaticJIT generation cannot resolve stable module identities."));
	}
	TArray<FAngelscriptStableModuleKey> EmitModuleKeys;
	for (asIScriptModule* Module : EmitModules)
	{
		if (Module == nullptr
			|| !Request.CompiledSourceGraph.Contains(Module))
		{
			return Fail(TEXT(
				"StaticJIT EmitModuleSet must be a subset of CompiledSourceGraph."));
		}
		FAngelscriptStableModuleKey ModuleKey;
		if (GenerationSnapshot != nullptr)
		{
			const FAngelscriptStaticJITGenerationModule* const SnapshotModule =
				GenerationSnapshot->Modules.FindByPredicate(
					[Module](const auto& Candidate)
					{
						return Candidate.EngineLocalModule == Module;
					});
			if (SnapshotModule != nullptr)
			{
				ModuleKey = SnapshotModule->ModuleKey;
			}
		}
		else
		{
			const FAngelscriptFunctionRoute* const Route =
				Routes->FunctionRoutes.FindByPredicate(
					[Module](const FAngelscriptFunctionRoute& Candidate)
					{
						return Candidate.Function != nullptr
							&& static_cast<asCScriptFunction*>(Candidate.Function)->module == Module
							&& Candidate.bHasVerifiedArtifactIdentity;
					});
			if (Route != nullptr)
			{
				ModuleKey = Route->ModuleKey;
			}
		}
		if (ModuleKey.Hash.IsZero())
		{
			return Fail(TEXT(
				"StaticJIT EmitModuleSet contains a module with no stable identity."));
		}
		EmitModuleKeys.AddUnique(ModuleKey);
	}

	FAngelscriptStaticJITCompiledSourceGraph Graph;
	Graph.Settings = Request.Settings;
	Graph.TypedASTJITCapabilityProfile =
		Request.TypedASTJITCapabilityProfile;
	Graph.TypedASTJITExecutionRequirements =
		Request.TypedASTJITExecutionRequirements;
	Graph.Modules = Request.CompiledSourceGraph;
	TArray<const FAngelscriptModuleDesc*> ResolvedModuleDescriptorViews;
	TArray<FAngelscriptStaticJITCompiledFunctionView> FunctionViews;
	TArray<FAngelscriptStaticJITCompiledTypeView> TypeViews;
	TArray<FAngelscriptStaticJITCompiledGlobalView> GlobalViews;
	TArray<FAngelscriptStaticJITDescriptorView> DescriptorViews;
	TArray<FAngelscriptStaticJITDependencyView> DependencyViews;
	TArray<FAngelscriptStaticJITSemanticDependencyView>
		SemanticDependencyViews;
	TArray<FAngelscriptStaticJITDependencyView> ExternalNativeCallViews;
	auto MapDescriptorKind = [](
		const EAngelscriptStaticJITGenerationDescriptorKind Kind)
	{
		switch (Kind)
		{
		case EAngelscriptStaticJITGenerationDescriptorKind::Class:
			return EAngelscriptStaticJITDescriptorKind::Class;
		case EAngelscriptStaticJITGenerationDescriptorKind::Struct:
			return EAngelscriptStaticJITDescriptorKind::Struct;
		case EAngelscriptStaticJITGenerationDescriptorKind::Enum:
			return EAngelscriptStaticJITDescriptorKind::Enum;
		case EAngelscriptStaticJITGenerationDescriptorKind::Delegate:
			return EAngelscriptStaticJITDescriptorKind::Delegate;
		case EAngelscriptStaticJITGenerationDescriptorKind::Property:
			return EAngelscriptStaticJITDescriptorKind::Property;
		case EAngelscriptStaticJITGenerationDescriptorKind::Function:
			return EAngelscriptStaticJITDescriptorKind::Function;
		}
		checkNoEntry();
		return EAngelscriptStaticJITDescriptorKind::Class;
	};
	if (GenerationSnapshot != nullptr)
	{
		for (asIScriptModule* const ScriptModule
			: Request.CompiledSourceGraph)
		{
			const FAngelscriptStaticJITGenerationModule* const SnapshotModule =
				GenerationSnapshot->Modules.FindByPredicate(
					[ScriptModule](const auto& Candidate)
					{
						return Candidate.EngineLocalModule == ScriptModule;
					});
			if (SnapshotModule == nullptr
				|| SnapshotModule->EngineLocalDescriptor == nullptr)
			{
				return Fail(TEXT(
					"StaticJIT generation snapshot does not match the complete compiled source graph."));
			}
			ResolvedModuleDescriptorViews.Add(
				SnapshotModule->EngineLocalDescriptor);
		}
		for (const FAngelscriptStaticJITGenerationFunction& Function
			: GenerationSnapshot->Functions)
		{
			FunctionViews.Add({
				Function.EngineLocalFunction,
				Function.ModuleKey,
				Function.FunctionKey,
				Function.ExecutionHash,
				Function.DebugHash,
				Function.EntryAbiHash,
				Function.CanonicalDeclaration,
				Function.Bytecode,
				Function.SealedAST,
				Function.CanonicalFunctionDeclValue,
				Function.bRequiresCanonicalAST,
				Function.bHasVerifiedArtifactIdentity,
				Function.bHasVerifiedArtifactReferences,
				Function.bHasVMEntry,
				Function.bHasRawEntry,
				Function.bHasParmsEntry,
				Function.LiteralAssetRole,
				&Function.EntryPlan});
		}
		for (const FAngelscriptStaticJITGenerationType& Type
			: GenerationSnapshot->Types)
		{
			TypeViews.Add({Type.EngineLocalType, Type.TypeKey.Hash,
				Type.CanonicalDeclaration,
				Type.bTargetMaterializesScriptReflection});
		}
		for (const FAngelscriptStaticJITGenerationGlobal& Global
			: GenerationSnapshot->Globals)
		{
			GlobalViews.Add({Global.EngineLocalGlobal,
				Global.EngineLocalGlobalPropertyId,
				Global.GlobalKey.Hash, Global.CanonicalDeclaration,
				Global.CanonicalASTDeclKey});
		}
		for (const FAngelscriptStaticJITGenerationDescriptor& Descriptor
			: GenerationSnapshot->Descriptors)
		{
			DescriptorViews.Add({Descriptor.EngineLocalDescriptor,
				Descriptor.StableDescriptorKey,
				Descriptor.EntryPlan.EntryPlanHash,
				Descriptor.CanonicalDeclaration,
				MapDescriptorKind(Descriptor.Kind),
				Descriptor.CanonicalName,
				Descriptor.ReceiverCanonicalName,
				Descriptor.bUFunctionRoot,
				Descriptor.EntryPlan.bHasVMEntry,
				Descriptor.EntryPlan.bHasRawEntry,
				Descriptor.EntryPlan.bHasParmsEntry,
				&Descriptor.EntryPlan});
		}
		auto AppendDependencies = [](
			const TConstArrayView<FAngelscriptStaticJITGenerationDependency>
				Source,
			TArray<FAngelscriptStaticJITDependencyView>& Target)
		{
			for (const FAngelscriptStaticJITGenerationDependency& Dependency
				: Source)
			{
				Target.Add({Dependency.OwnerFunctionKey,
					Dependency.Reference,
					Dependency.CanonicalDeclaration});
			}
		};
		AppendDependencies(
			GenerationSnapshot->Dependencies, DependencyViews);
		for (const FAngelscriptStaticJITGenerationSemanticDependency&
			Dependency : GenerationSnapshot->SemanticDependencies)
		{
			SemanticDependencyViews.Add({
				Dependency.OwnerFunctionKey,
				Dependency.Kind,
				Dependency.Reference,
				Dependency.ExpectedContentOrValue,
				Dependency.EngineLocalGlobalPropertyId,
				Dependency.CanonicalASTDeclKey});
		}
		AppendDependencies(
			GenerationSnapshot->ExternalNativeCalls,
			ExternalNativeCallViews);
		Graph.ResolvedModuleDescriptors = ResolvedModuleDescriptorViews;
		Graph.Functions = FunctionViews;
		Graph.RuntimeTypeBindings =
			GenerationSnapshot->RuntimeTypeBindings;
		Graph.RuntimeTypeBindingTargetProfileKey =
			GenerationSnapshot->RuntimeTypeBindingTargetProfileKey;
		Graph.RuntimeTypeBindingNativeEnvironmentKey =
			GenerationSnapshot->RuntimeTypeBindingNativeEnvironmentKey;
		Graph.Types = TypeViews;
		Graph.Globals = GlobalViews;
		Graph.Descriptors = DescriptorViews;
		Graph.Dependencies = DependencyViews;
		Graph.SemanticDependencies = SemanticDependencyViews;
		Graph.ExternalNativeCalls = ExternalNativeCallViews;
		Graph.NativeCallTargets = GenerationSnapshot->NativeCallTargets;
		Graph.SourceCompilePassCount =
			GenerationSnapshot->SourceCompilePassCount;
	}
	Graph.CaptureProfile = GenerationSnapshot != nullptr
		? GenerationSnapshot->CaptureProfile
		: Request.CaptureProfile;
	const FAngelscriptStaticJITBackendRequest BackendRequest{
		Request.BackendId,
		Graph,
		EmitModuleKeys};
	FAngelscriptStaticJITGenerator Generator(
		GetAngelscriptStaticJITBackendRegistry());
	return Generator.Generate(BackendRequest, OutOutput, OutError);
}

#if AS_WITH_STATIC_JIT_DIAGNOSTICS && AS_CAN_GENERATE_JIT
bool GenerateStaticJITSourceTextForDiagnostics(
	asIScriptModule* Module,
	FString& OutSourceText,
	const bool bEmitDebugMetadata,
	FString* OutError)
{
	OutSourceText.Reset();
	auto Fail = [OutError](const FString& Message)
	{
		if (OutError != nullptr)
		{
			*OutError = Message;
		}
		return false;
	};

	asCModule* const ScriptModule = reinterpret_cast<asCModule*>(Module);
	if (ScriptModule == nullptr)
	{
		return Fail(TEXT(
			"GenerateStaticJITSourceTextForDiagnostics failed: module was null."));
	}

	asCScriptEngine* const ScriptEngine =
		reinterpret_cast<asCScriptEngine*>(ScriptModule->GetEngine());
	FAngelscriptEngine* const RuntimeEngine =
		FAngelscriptEngine::TryGetByScriptEngine(ScriptEngine);
	if (ScriptEngine == nullptr || RuntimeEngine == nullptr)
	{
		return Fail(TEXT(
			"GenerateStaticJITSourceTextForDiagnostics failed: module has no Runtime Engine owner."));
	}

	const TSharedPtr<const FAngelscriptFunctionRouteSnapshot,
		ESPMode::ThreadSafe> Routes =
		RuntimeEngine->GetFunctionRouteSnapshot();
	if (!Routes.IsValid())
	{
		return Fail(TEXT(
			"GenerateStaticJITSourceTextForDiagnostics failed: current function routes are unavailable."));
	}

	const TSharedPtr<FAngelscriptModuleDesc> ModuleDesc =
		RuntimeEngine->GetModuleByModuleName(
			ANSI_TO_TCHAR(ScriptModule->GetName()));
	if (!ModuleDesc.IsValid() || ModuleDesc->ScriptModule != ScriptModule)
	{
		return Fail(TEXT(
			"GenerateStaticJITSourceTextForDiagnostics failed: module has no current Runtime descriptor."));
	}

	FAngelscriptCacheService* const CacheService =
		RuntimeEngine->GetCacheService();
	const FAngelscriptCacheLifecyclePublications Publications =
		CacheService != nullptr
		? CacheService->GetLifecyclePublications()
		: FAngelscriptCacheLifecyclePublications{};
	FAngelscriptCacheCleanCaptureOptions CaptureOptions;
	if (Publications.Current.IsValid())
	{
		CaptureOptions.Compatibility = Publications.Current->Compatibility;
		CaptureOptions.Context = Publications.Current->Context;
		CaptureOptions.Profile = Publications.Current->Profile;
	}
	else
	{
		FAngelscriptCacheEnvironmentProfile DiagnosticProfile;
		const FAngelscriptPreprocessorContext PreprocessorContext =
			FAngelscriptPreprocessorContext::CreateFromCurrentEngineContext();
		const TArray<FAngelscriptSourceRoot> DiagnosticRoots{
			FAngelscriptSourceRoot::FromGameRoot(
				FPaths::Combine(FPaths::ProjectSavedDir(),
					TEXT("StaticJITDiagnostics")))
		};
		const FAngelscriptCacheEnvironmentProfileResult ProfileResult =
			BuildAngelscriptCacheEnvironmentProfile(
				*RuntimeEngine, PreprocessorContext, DiagnosticRoots,
				DiagnosticProfile);
		if (!ProfileResult.IsSuccess())
		{
			return Fail(FString::Printf(TEXT(
				"GenerateStaticJITSourceTextForDiagnostics failed to build the current Engine profile: %s"),
				*ProfileResult.Detail));
		}
		CaptureOptions = MoveTemp(DiagnosticProfile.CaptureOptions);
	}
	FAngelscriptCacheCleanModuleArtifacts DiagnosticArtifacts;
	const FAngelscriptCacheCleanCaptureResult CaptureResult =
		CaptureAngelscriptCurrentModuleFunctionArtifactsForDiagnostics(
			ModuleDesc.ToSharedRef(), CaptureOptions, DiagnosticArtifacts);
	if (!CaptureResult.IsSuccess())
	{
		return Fail(FString::Printf(TEXT(
			"GenerateStaticJITSourceTextForDiagnostics failed to validate current module artifacts: %s"),
			*CaptureResult.Detail));
	}

	FAngelscriptFunctionRouteSnapshot DiagnosticRoutes;
	DiagnosticRoutes.Generation = Routes->Generation;
	for (const FAngelscriptFunctionRoute& CurrentRoute
		: Routes->FunctionRoutes)
	{
		if (CurrentRoute.Function == nullptr
			|| static_cast<asCScriptFunction*>(CurrentRoute.Function)->module != Module)
		{
			continue;
		}
		const FAngelscriptFunctionArtifactIdentity* const Identity =
			DiagnosticArtifacts.ValidatedFunctionArtifactIdentities.
				FindByPredicate(
					[&CurrentRoute](
						const FAngelscriptFunctionArtifactIdentity& Candidate)
					{
						return Candidate.FunctionKey
							== CurrentRoute.Identity.FunctionKey;
					});
		if (Identity == nullptr)
		{
			continue;
		}
		FAngelscriptFunctionRoute Route = CurrentRoute;
		Route.ModuleKey = DiagnosticArtifacts.ModuleKey;
		Route.Identity = *Identity;
		Route.bHasVerifiedArtifactIdentity = true;
		DiagnosticRoutes.FunctionRoutes.Add(MoveTemp(Route));
	}
	const FAngelscriptFunctionRoute* const IdentityRoute =
		DiagnosticRoutes.FunctionRoutes.IsEmpty()
		? nullptr : &DiagnosticRoutes.FunctionRoutes[0];
	if (IdentityRoute == nullptr)
	{
		return Fail(TEXT(
			"GenerateStaticJITSourceTextForDiagnostics failed: validated artifacts did not match a current module function."));
	}

	FAngelscriptCacheSuccessfulPublicationDto DiagnosticPublication;
	DiagnosticPublication.Compatibility = CaptureOptions.Compatibility;
	DiagnosticPublication.Context = CaptureOptions.Context;
	DiagnosticPublication.Profile = CaptureOptions.Profile;
	DiagnosticPublication.Modules.Add(MoveTemp(DiagnosticArtifacts));

	FAngelscriptJITProviderGenerationSettings Settings;
	Settings.TargetProfile =
		FAngelscriptJITProviderRouter::ResolveTargetProfile(
			RuntimeEngine->GetRuntimeConfig());
	Settings.ProviderId.Hash = IdentityRoute->ModuleKey.Hash;
	Settings.ProviderName = TEXT("StaticJIT Diagnostics");
	Settings.OwnerModuleName = TEXT("AngelscriptRuntime");
	Settings.ArtifactProfile = IdentityRoute->Identity.Profile;
	Settings.NativeEnvironmentFingerprint =
		FAngelscriptJITTargetProfiles::
			BuildCurrentNativeEnvironmentFingerprint(Settings.TargetProfile);
	Settings.bEmitDebugMetadata = bEmitDebugMetadata;

	FAngelscriptStaticJITBackendOutput BackendOutput;
	if (!GenerateStaticJITProviderBackendOutputImpl(
		MakeArrayView(&Module, 1), Settings, BackendOutput, OutError,
		&DiagnosticRoutes, &DiagnosticPublication))
	{
		return false;
	}
	FAngelscriptStaticJITCompiledSourceGraph Graph;
	Graph.Settings = Settings;
	Graph.Modules = MakeArrayView(&Module, 1);
	const FAngelscriptStableModuleKey EmitModuleKeys[] = {
		IdentityRoute->ModuleKey};
	const FAngelscriptStaticJITBackendRequest BackendRequest{
		FAngelscriptStaticJITBackendId::Bytecode(), Graph, EmitModuleKeys};
	FAngelscriptStaticJITGeneratorOutput GeneratorOutput;
	GeneratorOutput.Functions = BackendOutput.Functions;
	if (!FAngelscriptStaticJITGenerator::PackageBackendResults(
		BackendRequest,
		BackendOutput.Modules,
		GeneratorOutput.Functions,
		MoveTemp(BackendOutput.ModuleSourcePreamble),
		MoveTemp(BackendOutput.ModuleSourceFooter),
		MoveTemp(BackendOutput.ProviderSourcePreamble),
		GeneratorOutput,
		OutError))
	{
		return false;
	}
	const FAngelscriptJITGenerationOutput& Output =
		GeneratorOutput.ProviderOutput;

	const FAngelscriptJITGeneratedModule* const GeneratedModule =
		Output.Modules.FindByPredicate(
			[&IdentityRoute](
				const FAngelscriptJITGeneratedModule& Candidate)
			{
				return Candidate.ModuleKey == IdentityRoute->ModuleKey;
			});
	if (GeneratedModule == nullptr)
	{
		return Fail(TEXT(
			"GenerateStaticJITSourceTextForDiagnostics failed: current Provider output omitted the requested AS module."));
	}

	const FAngelscriptJITGeneratedFile* const GeneratedSource =
		Output.Files.FindByPredicate(
			[GeneratedModule](
				const FAngelscriptJITGeneratedFile& Candidate)
			{
				return Candidate.Kind
						== EAngelscriptJITGeneratedFileKind::ModuleSource
					&& Candidate.RelativePath
						== GeneratedModule->SourceRelativePath;
			});
	if (GeneratedSource == nullptr)
	{
		return Fail(TEXT(
			"GenerateStaticJITSourceTextForDiagnostics failed: current Provider module source was missing."));
	}

	OutSourceText = GeneratedSource->Content;
	return true;
}
#endif

void FAngelscriptBytecodeJIT::SanitizeSymbolName(FString& InOutSymbol)
{
	for (int32 i = 0, Count = InOutSymbol.Len(); i < Count; ++i)
	{
		auto Chr = InOutSymbol[i];
		if (Chr == '_')
			continue;
		if (Chr >= '0' && Chr <= '9')
			continue;
		if (Chr >= 'a' && Chr <= 'z')
			continue;
		if (Chr >= 'A' && Chr <= 'Z')
			continue;

		// Tilde characters indicate destructors, so make that more clear
		if (Chr == '~')
		{
			InOutSymbol.RemoveAt(i, 1);
			InOutSymbol.InsertAt(i, TEXT("Destruct__"));
			Count = InOutSymbol.Len();
			continue;
		}

		// Replace anything that isn't alphanumeric or underscore with underscore
		InOutSymbol[i] = '_';
	}
}

#endif // AS_CAN_GENERATE_JIT
