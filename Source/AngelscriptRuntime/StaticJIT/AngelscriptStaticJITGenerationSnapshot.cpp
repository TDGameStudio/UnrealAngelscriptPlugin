#include "StaticJIT/AngelscriptStaticJITGenerationSnapshot.h"

#if AS_CAN_GENERATE_JIT

#include "AngelscriptEngine.h"
#include "Cache/AngelscriptCacheEnvironment.h"
#include "Cache/AngelscriptCacheStableSymbolIdentity.h"
#include "Hash/Blake3.h"
#include "Misc/ScopeLock.h"

#include "StartAngelscriptHeaders.h"
#include "as_builder.h"
#include "as_module.h"
#include "as_scriptengine.h"
#include "as_definitions.h"
#include "as_scriptfunction.h"
#include "as_scriptobject.h"
#include "frontend/Compile/as_compilation_session.h"
#include "EndAngelscriptHeaders.h"

namespace AngelscriptStaticJITGenerationSnapshot_Private
{
	static FAngelscriptHash256 HashDomainUtf8(const ANSICHAR* Domain, TConstArrayView<FString> Parts)
	{
		FBlake3 Hasher;
		Hasher.Update(Domain, FCStringAnsi::Strlen(Domain) + 1);
		for (const FString& Part : Parts)
		{
			FTCHARToUTF8 Utf8(*Part);
			const uint32 Len = static_cast<uint32>(Utf8.Length());
			Hasher.Update(&Len, sizeof(Len));
			if (Len > 0)
			{
				Hasher.Update(Utf8.Get(), Len);
			}
		}
		FAngelscriptHash256 Out;
		Out.Value = Hasher.Finalize();
		return Out;
	}

	static FAngelscriptHash256 HashBytecodeExecution(
		const asIScriptEngine* ScriptEngine,
		const FString& CanonicalDeclaration,
		const asDWORD* ByteCode,
		asUINT ByteCodeLength)
	{
		FBlake3 Hasher;
		static constexpr ANSICHAR Domain[] = "AS.StaticJIT.BytecodeExec.v3";
		Hasher.Update(Domain, sizeof(Domain));
		FTCHARToUTF8 DeclUtf8(*CanonicalDeclaration);
		const uint32 DeclLen = static_cast<uint32>(DeclUtf8.Length());
		Hasher.Update(&DeclLen, sizeof(DeclLen));
		if (DeclLen > 0)
		{
			Hasher.Update(DeclUtf8.Get(), DeclLen);
		}
		Hasher.Update(&ByteCodeLength, sizeof(ByteCodeLength));
		auto HashAnsiTag = [&Hasher](const ANSICHAR* Str)
		{
			const uint32 Len = Str != nullptr ? static_cast<uint32>(FCStringAnsi::Strlen(Str)) : 0u;
			Hasher.Update(&Len, sizeof(Len));
			if (Len > 0)
			{
				Hasher.Update(Str, Len);
			}
		};
		if (ByteCode != nullptr && ByteCodeLength > 0)
		{
			asUINT Offset = 0;
			while (Offset < ByteCodeLength)
			{
				const asEBCInstr Op = static_cast<asEBCInstr>(
					*reinterpret_cast<const asBYTE*>(&ByteCode[Offset]));
				if (static_cast<int32>(Op) > static_cast<int32>(asBC_MAXBYTECODE))
				{
					break;
				}
				const asEBCType Type = asBCInfo[Op].type;
				const int32 Size = asBCTypeSize[Type];
				if (Size <= 0 || Offset + static_cast<asUINT>(Size) > ByteCodeLength)
				{
					break;
				}
				asDWORD Normalized[8] = {};
				const int32 CopyCount = FMath::Min(Size, 8);
				FMemory::Memcpy(Normalized, &ByteCode[Offset], CopyCount * sizeof(asDWORD));
				// Scrub process-local ASLR pointers and parallel-compile-order-dependent
				// numeric funcId/typeId values so ExecutionHash is 100% deterministic across runs.
				switch (Type)
				{
				case asBCTYPE_PTR_ARG:
				case asBCTYPE_PTR_DW_ARG:
				case asBCTYPE_wW_PTR_ARG:
				case asBCTYPE_rW_PTR_ARG:
					if (1 + AS_PTR_SIZE <= CopyCount)
					{
						FMemory::Memzero(&Normalized[1], AS_PTR_SIZE * sizeof(asDWORD));
					}
					break;
				default:
					break;
				}
				switch (Op)
				{
				case asBC_CALLSYS:
				case asBC_Thiscall1:
				case asBC_FuncPtr:
					if (1 + AS_PTR_SIZE <= CopyCount)
					{
						const asIScriptFunction* Callee =
							reinterpret_cast<const asIScriptFunction*>(asBC_PTRARG(&ByteCode[Offset]));
						HashAnsiTag(Callee != nullptr ? Callee->GetDeclaration(true, true, true) : "");
					}
					break;
				case asBC_CALL:
				case asBC_CALLBND:
				case asBC_CALLINTF:
					if (CopyCount >= 2)
					{
						const int FuncId = static_cast<int>(Normalized[1]);
						Normalized[1] = 0;
						const asIScriptFunction* Callee =
							ScriptEngine != nullptr ? ScriptEngine->GetFunctionById(FuncId) : nullptr;
						HashAnsiTag(Callee != nullptr ? Callee->GetDeclaration(true, true, true) : "");
					}
					break;
				case asBC_ALLOC:
					if (1 + AS_PTR_SIZE < CopyCount)
					{
						const int CtorId = static_cast<int>(Normalized[1 + AS_PTR_SIZE]);
						Normalized[1 + AS_PTR_SIZE] = 0;
						const asIScriptFunction* Ctor =
							(ScriptEngine != nullptr && CtorId != 0) ? ScriptEngine->GetFunctionById(CtorId) : nullptr;
						HashAnsiTag(Ctor != nullptr ? Ctor->GetDeclaration(true, true, true) : "");
					}
					break;
				case asBC_TYPEID:
				case asBC_Cast:
					if (CopyCount >= 2)
					{
						const int TypeId = static_cast<int>(Normalized[1]);
						Normalized[1] = 0;
						const ANSICHAR* TypeDecl =
							ScriptEngine != nullptr ? ScriptEngine->GetTypeDeclaration(TypeId, true) : nullptr;
						HashAnsiTag(TypeDecl);
					}
					break;
				case asBC_RefCast:
					if (CopyCount >= 3)
					{
						const int FromTypeId = static_cast<int>(Normalized[1]);
						const int ToTypeId = static_cast<int>(Normalized[2]);
						Normalized[1] = 0;
						Normalized[2] = 0;
						HashAnsiTag(ScriptEngine != nullptr ? ScriptEngine->GetTypeDeclaration(FromTypeId, true) : nullptr);
						HashAnsiTag(ScriptEngine != nullptr ? ScriptEngine->GetTypeDeclaration(ToTypeId, true) : nullptr);
					}
					break;
				case asBC_SetListType:
					if (CopyCount >= 3)
					{
						const int TypeId = static_cast<int>(Normalized[2]);
						Normalized[2] = 0;
						HashAnsiTag(ScriptEngine != nullptr ? ScriptEngine->GetTypeDeclaration(TypeId, true) : nullptr);
					}
					break;
				default:
					break;
				}
				Hasher.Update(Normalized, CopyCount * sizeof(asDWORD));
				Offset += static_cast<asUINT>(Size);
			}
		}
		FAngelscriptHash256 Out;
		Out.Value = Hasher.Finalize();
		return Out;
	}
}

FAngelscriptStaticJITGenerationASTLease::
	FAngelscriptStaticJITGenerationASTLease(asIASTSnapshot* InSnapshot)
	: Snapshot(InSnapshot)
{
}

FAngelscriptStaticJITGenerationASTLease::
	~FAngelscriptStaticJITGenerationASTLease()
{
	ReleaseBeforeEngineShutdown();
}

const void* FAngelscriptStaticJITGenerationASTLease::GetContext() const
{
	return nullptr;
}

void FAngelscriptStaticJITGenerationASTLease::ReleaseBeforeEngineShutdown()
{
	asIASTSnapshot* SnapshotToRelease = nullptr;
	{
		FScopeLock Lock(&LeaseMutex);
		SnapshotToRelease = Snapshot;
		Snapshot = nullptr;
		SealedContext = nullptr;
	}
	if (SnapshotToRelease != nullptr)
	{
		SnapshotToRelease->Release();
	}
}

bool ValidateAngelscriptStaticJITInstalledNativeCallDispatch(
	const FAngelscriptStaticJITNativeCallInventoryEntry& Entry,
	FString* OutError)
{
	(void)Entry;
	if (OutError)
	{
		*OutError = TEXT("StaticJIT Canonical AST generation is isolated");
	}
	return false;
}

bool BuildAngelscriptStaticJITGenerationSnapshot(
	FAngelscriptEngine& Engine,
	TConstArrayView<TSharedRef<FAngelscriptModuleDesc>> Modules,
	TConstArrayView<FAngelscriptCacheCleanModuleArtifacts> Artifacts,
	const FAngelscriptArtifactProfileKey& ArtifactProfile,
	TSharedPtr<const FAngelscriptStaticJITGenerationSnapshot,
		ESPMode::ThreadSafe>& OutSnapshot,
	FString* OutError)
{
	(void)Artifacts;
	OutSnapshot.Reset();

	const bool bRequireCanonicalAST =
		Engine.GetRuntimeConfig().bRequireCanonicalASTForStaticJITGeneration;

	if (Modules.IsEmpty())
	{
		if (OutError != nullptr)
		{
			*OutError = TEXT("StaticJIT generation snapshot requires at least one compiled module.");
		}
		return false;
	}

	TSharedRef<FAngelscriptStaticJITGenerationSnapshot, ESPMode::ThreadSafe> Snapshot =
		MakeShared<FAngelscriptStaticJITGenerationSnapshot, ESPMode::ThreadSafe>();
	Snapshot->CaptureProfile = bRequireCanonicalAST
		? EAngelscriptStaticJITCaptureProfile::VerifiedCanonicalAST
		: EAngelscriptStaticJITCaptureProfile::Bytecode;
	Snapshot->bDescriptorAnalysisComplete = true;
	Snapshot->SourceCompilePassCount = 1;
	Snapshot->ArtifactProfile = ArtifactProfile;
	if (Snapshot->ArtifactProfile.Hash.IsZero())
	{
		Snapshot->ArtifactProfile.Hash = AngelscriptStaticJITGenerationSnapshot_Private::HashDomainUtf8(
			bRequireCanonicalAST ? "AS.StaticJIT.CanonicalASTProfile.v1" : "AS.StaticJIT.BytecodeProfile.v1",
			{ bRequireCanonicalAST ? TEXT("CanonicalAST") : TEXT("Bytecode") });
	}

	for (const TSharedRef<FAngelscriptModuleDesc>& ModuleDesc : Modules)
	{
		asIScriptModule* ScriptModule = ModuleDesc->ScriptModule;
		if (ScriptModule == nullptr)
		{
			continue;
		}

		const FString ModuleName = ModuleDesc->ModuleName.IsEmpty()
			? FString(UTF8_TO_TCHAR(ScriptModule->GetName()))
			: ModuleDesc->ModuleName;
		FAngelscriptStableModuleKey ModuleKey;
		if (!FAngelscriptCacheStableSymbolIdentity::TryBuildModuleKey(*ModuleDesc, ModuleKey))
		{
			ModuleKey.Hash = AngelscriptStaticJITGenerationSnapshot_Private::HashDomainUtf8(
				"AS.StaticJIT.Module.v1", { ModuleName });
		}

		FString VirtualSourcePath = ModuleName;
		if (!ModuleDesc->Code.IsEmpty() && !ModuleDesc->Code[0].RelativeFilename.IsEmpty())
		{
			VirtualSourcePath = ModuleDesc->Code[0].RelativeFilename;
		}

		const asCCompilationSession* ModuleCompilationSession =
			ModuleDesc->StaticJITRetainedBuilder.IsValid()
				? ModuleDesc->StaticJITRetainedBuilder->GetCompilationSession()
				: nullptr;
		const bool bModuleHasVerifiedAST =
			ModuleCompilationSession != nullptr && ModuleCompilationSession->IsASTVerified();
		if (bModuleHasVerifiedAST)
		{
			Snapshot->bHasVerifiedCanonicalAST = true;
		}

		FAngelscriptStaticJITGenerationModule& ModEntry = Snapshot->Modules.Emplace_GetRef();
		ModEntry.EngineLocalModule = ScriptModule;
		ModEntry.EngineLocalDescriptor = &ModuleDesc.Get();
		ModEntry.ModuleKey = ModuleKey;
		ModEntry.CanonicalModuleName = ModuleName;
		ModEntry.VirtualSourcePath = VirtualSourcePath;

		TSet<asCScriptFunction*> SeenModuleFunctions;
		TArray<asCScriptFunction*> PendingModuleFunctions;
		auto AppendScriptFunction = [&](asIScriptFunction* RawFn)
		{
			if (RawFn == nullptr)
			{
				return;
			}
			asCScriptFunction* ScriptFn = static_cast<asCScriptFunction*>(RawFn);
			if (ScriptFn->funcType != asFUNC_SCRIPT)
			{
				return;
			}
			if (SeenModuleFunctions.Contains(ScriptFn))
			{
				return;
			}
			SeenModuleFunctions.Add(ScriptFn);

			const FString CanonicalDecl = UTF8_TO_TCHAR(RawFn->GetDeclaration(true, true, true));
			const FAngelscriptStableFunctionKey FunctionKey{
				AngelscriptStaticJITGenerationSnapshot_Private::HashDomainUtf8(
					"AS.StaticJIT.Function.v1", { ModuleName, CanonicalDecl })
			};

			asUINT ByteCodeLen = 0;
			const asDWORD* ByteCodePtr = RawFn->GetByteCode(&ByteCodeLen);
			const FAngelscriptHash256 ExecHash =
				AngelscriptStaticJITGenerationSnapshot_Private::HashBytecodeExecution(
					Engine.GetScriptEngine(), CanonicalDecl, ByteCodePtr, ByteCodeLen);
			const FAngelscriptHash256 DebugHash =
				AngelscriptStaticJITGenerationSnapshot_Private::HashDomainUtf8(
					"AS.StaticJIT.Debug.v1", { ExecHash.ToHexString(), CanonicalDecl });

			if (ScriptFn->parameterOffsets.GetLength() != ScriptFn->parameterTypes.GetLength())
			{
				ScriptFn->CalculateParameterOffsets();
			}

			const bool bHasVMEntry = true;
			const bool bHasRawEntry = true;
			const bool bHasParmsEntry = CanGenerateAngelscriptStaticJITParmsEntry(ScriptFn);

			FStaticJITEntryPlan EntryPlan;
			FString PlanError;
			if (!BuildAngelscriptStaticJITEntryPlan(
				*ScriptFn, bHasVMEntry, bHasRawEntry, bHasParmsEntry, EntryPlan, &PlanError))
			{
				UE_LOG(Angelscript, Warning,
					TEXT("[StaticJITGeneration] Skipping function %s::%s: %s"),
					*ModuleName, *CanonicalDecl, *PlanError);
				return;
			}

			FAngelscriptStaticJITGenerationFunction& FnEntry = Snapshot->Functions.Emplace_GetRef();
			FnEntry.EngineLocalFunction = RawFn;
			FnEntry.ModuleKey = ModuleKey;
			FnEntry.FunctionKey = FunctionKey;
			FnEntry.ExecutionHash = ExecHash;
			FnEntry.DebugHash = DebugHash;
			FnEntry.EntryAbiHash = EntryPlan.EntryPlanHash;
			FnEntry.CanonicalDeclaration = CanonicalDecl;
			if (ByteCodePtr != nullptr && ByteCodeLen > 0)
			{
				const int32 ByteCount = static_cast<int32>(ByteCodeLen * sizeof(asDWORD));
				FnEntry.Bytecode.SetNumUninitialized(ByteCount);
				FMemory::Memcpy(FnEntry.Bytecode.GetData(), ByteCodePtr, ByteCount);
			}
			FnEntry.bHasVerifiedArtifactIdentity = true;
			FnEntry.bHasVerifiedArtifactReferences = true;
			FnEntry.bHasVMEntry = bHasVMEntry;
			FnEntry.bHasRawEntry = bHasRawEntry;
			FnEntry.bHasParmsEntry = bHasParmsEntry;
			FnEntry.EntryPlan = MoveTemp(EntryPlan);
			if (bModuleHasVerifiedAST)
			{
				FnEntry.SealedAST = ModuleCompilationSession;
				FnEntry.bRequiresCanonicalAST = true;
			}

			// Collect native type & function environment references used by this function's bytecode
			struct FRefKeyFuncs : BaseKeyFuncs<FAngelscriptArtifactReference, FAngelscriptArtifactReference, false>
			{
				static const FAngelscriptArtifactReference& GetSetKey(const FAngelscriptArtifactReference& Element) { return Element; }
				static bool Matches(const FAngelscriptArtifactReference& A, const FAngelscriptArtifactReference& B) { return A == B; }
				static uint32 GetKeyHash(const FAngelscriptArtifactReference& Key)
				{
					return HashCombineFast(
						HashCombineFast(static_cast<uint32>(Key.Kind), GetTypeHash(Key.StableKey)),
						GetTypeHash(Key.ExpectedAbi));
				}
			};
			TSet<FAngelscriptArtifactReference, FRefKeyFuncs> SeenDepsForFn;
			auto AddDependency = [&](const FAngelscriptArtifactReference& Ref, const FString& Decl)
			{
				if (!Ref.IsValid())
				{
					return;
				}
				if (!SeenDepsForFn.Contains(Ref))
				{
					SeenDepsForFn.Add(Ref);
					FnEntry.RequiredReferences.Add(Ref);
					Snapshot->Dependencies.Add({ FunctionKey, Ref, Decl });
				}
			};
			auto FindModuleKeyForScriptModule = [&](asIScriptModule* InScriptMod) -> FAngelscriptStableModuleKey
			{
				if (InScriptMod == nullptr)
				{
					return {};
				}
				if (InScriptMod == ScriptModule)
				{
					return ModuleKey;
				}
				if (const FAngelscriptStaticJITGenerationModule* FoundMod =
					Snapshot->Modules.FindByPredicate([&](const FAngelscriptStaticJITGenerationModule& M)
					{
						return M.EngineLocalModule == InScriptMod;
					}))
				{
					return FoundMod->ModuleKey;
				}
				const FString TargetModName = UTF8_TO_TCHAR(InScriptMod->GetName());
				return FAngelscriptStableModuleKey{
					AngelscriptStaticJITGenerationSnapshot_Private::HashDomainUtf8(
						"AS.StaticJIT.Module.v1", { TargetModName })
				};
			};
			auto AddFuncRef = [&](asCScriptFunction* TargetFn)
			{
				if (TargetFn == nullptr)
				{
					return;
				}
				asCModule* OwnerMod = TargetFn->module != nullptr
					? TargetFn->module
					: (TargetFn->objectType != nullptr ? TargetFn->objectType->module : nullptr);
				if (TargetFn->funcType == asFUNC_SCRIPT && OwnerMod != nullptr)
				{
					if (OwnerMod == ScriptModule && !SeenModuleFunctions.Contains(TargetFn))
					{
						PendingModuleFunctions.AddUnique(TargetFn);
					}
					const FString TargetModName = UTF8_TO_TCHAR(OwnerMod->GetName());
					const FString TargetDecl = UTF8_TO_TCHAR(TargetFn->GetDeclaration(true, true, true));
					FAngelscriptArtifactReference Ref;
					Ref.Kind = EAngelscriptArtifactReferenceKind::ScriptFunction;
					Ref.StableKey = AngelscriptStaticJITGenerationSnapshot_Private::HashDomainUtf8(
						"AS.StaticJIT.Function.v1", { TargetModName, TargetDecl });
					Ref.ExpectedAbi = AngelscriptStaticJITGenerationSnapshot_Private::HashDomainUtf8(
						"AS.StaticJIT.ScriptFuncAbi.v1", { TargetModName, TargetDecl });
					AddDependency(Ref, TargetDecl);
					return;
				}
				FAngelscriptArtifactReference Ref;
				if (FAngelscriptCacheEnvironmentIdentity::TryBuildFunctionReference(*TargetFn, Ref))
				{
					AddDependency(Ref, UTF8_TO_TCHAR(TargetFn->GetDeclaration(true, true, true)));
					return;
				}
				if (OwnerMod != nullptr)
				{
					const FString TargetModName = UTF8_TO_TCHAR(OwnerMod->GetName());
					const FString TargetDecl = UTF8_TO_TCHAR(TargetFn->GetDeclaration(true, true, true));
					Ref.Kind = EAngelscriptArtifactReferenceKind::ScriptFunction;
					Ref.StableKey = AngelscriptStaticJITGenerationSnapshot_Private::HashDomainUtf8(
						"AS.StaticJIT.Function.v1", { TargetModName, TargetDecl });
					Ref.ExpectedAbi = AngelscriptStaticJITGenerationSnapshot_Private::HashDomainUtf8(
						"AS.StaticJIT.ScriptFuncAbi.v1", { TargetModName, TargetDecl });
					AddDependency(Ref, TargetDecl);
				}
			};
			auto AddTypeRef = [&](asCTypeInfo* TypeInfo)
			{
				if (TypeInfo == nullptr)
				{
					return;
				}
				if (TypeInfo->module != nullptr)
				{
					const FAngelscriptStableModuleKey TypeModKey = FindModuleKeyForScriptModule(TypeInfo->module);
					FAngelscriptStableTypeKey TypeKey;
					if (FAngelscriptCacheStableSymbolIdentity::TryBuildLocalTypeKey(TypeModKey, *TypeInfo, TypeKey))
					{
						FAngelscriptArtifactReference Ref;
						Ref.Kind = EAngelscriptArtifactReferenceKind::ScriptType;
						Ref.StableKey = TypeKey.Hash;
						Ref.ExpectedAbi = AngelscriptStaticJITGenerationSnapshot_Private::HashDomainUtf8(
							"AS.StaticJIT.ScriptTypeAbi.v1", { UTF8_TO_TCHAR(TypeInfo->GetName()) });
						AddDependency(Ref, UTF8_TO_TCHAR(TypeInfo->GetName()));
					}
				}
				else
				{
					FAngelscriptArtifactReference Ref;
					if (FAngelscriptCacheEnvironmentIdentity::TryBuildTypeReference(*TypeInfo, Ref))
					{
						AddDependency(Ref, UTF8_TO_TCHAR(TypeInfo->GetName()));
					}
				}
				if (asCObjectType* ObjType = CastToObjectType(TypeInfo))
				{
					if (asCScriptEngine* RawEng = static_cast<asCScriptEngine*>(Engine.GetScriptEngine()))
					{
						const int BehFuncs[] = {
							ObjType->beh.construct,
							ObjType->beh.destruct,
							ObjType->beh.copy,
							ObjType->beh.copyconstruct
						};
						for (int BehId : BehFuncs)
						{
							if (BehId != 0)
							{
								AddFuncRef(static_cast<asCScriptFunction*>(RawEng->GetFunctionById(BehId)));
							}
						}
						for (asUINT CtorIdx = 0; CtorIdx < ObjType->beh.constructors.GetLength(); ++CtorIdx)
						{
							const int CtorId = ObjType->beh.constructors[CtorIdx];
							if (CtorId != 0)
							{
								AddFuncRef(static_cast<asCScriptFunction*>(RawEng->GetFunctionById(CtorId)));
							}
						}
					}
				}
			};

			auto AddGlobalRef = [&](void* GlobalStorage)
			{
				asCScriptEngine* RawEng = static_cast<asCScriptEngine*>(Engine.GetScriptEngine());
				if (GlobalStorage == nullptr || RawEng == nullptr)
				{
					return;
				}
				const asCGlobalProperty* Prop = nullptr;
				if (asCGlobalProperty* const* const PropPtr = RawEng->varAddressMap.Find(GlobalStorage))
				{
					Prop = *PropPtr;
				}
				else
				{
					for (const asCDefinitions* Set : RawEng->GetRegisteredDefinitions())
					{
						if (Set == nullptr)
						{
							continue;
						}
						for (asCGlobalProperty* Candidate : Set->GetGlobals())
						{
							if (Candidate != nullptr
								&& (Candidate->GetAddressOfValue() == GlobalStorage
									|| &Candidate->storage == GlobalStorage
									|| RawEng->FindBoundGlobalStorage(Candidate->GetStableKey()) == GlobalStorage))
							{
								Prop = Candidate;
								break;
							}
						}
						if (Prop != nullptr)
						{
							break;
						}
					}
				}
				if (Prop == nullptr)
				{
					return;
				}
				const char* const CanonicalType = RawEng->GetTypeDeclaration(
					RawEng->GetTypeIdFromDataType(Prop->type), true);
				if (CanonicalType == nullptr)
				{
					return;
				}
				FAngelscriptGlobalIdentityDescriptor Identity;
				if (Prop->module != nullptr)
				{
					const FAngelscriptStaticJITGenerationModule* FoundMod =
						Snapshot->Modules.FindByPredicate([&](const FAngelscriptStaticJITGenerationModule& M)
						{
							return M.EngineLocalModule == Prop->module;
						});
					if (FoundMod == nullptr)
					{
						return;
					}
					Identity.ModuleKey = FoundMod->ModuleKey;
				}
				Identity.Namespace = Prop->nameSpace != nullptr
					? UTF8_TO_TCHAR(Prop->nameSpace->name.AddressOf()) : FString();
				Identity.Kind = EAngelscriptArtifactEntityKind::GlobalVariable;
				Identity.Name = UTF8_TO_TCHAR(Prop->name.AddressOf());
				Identity.CanonicalType = UTF8_TO_TCHAR(CanonicalType);
				FAngelscriptArtifactReference Ref;
				Ref.Kind = EAngelscriptArtifactReferenceKind::ScriptGlobal;
				Ref.StableKey = FAngelscriptArtifactIdentityBuilder::BuildGlobalKey(Identity).Hash;
				Ref.ExpectedAbi = AngelscriptStaticJITGenerationSnapshot_Private::HashDomainUtf8(
					"AS.StaticJIT.GlobalAbi.v1", { Identity.CanonicalType, Identity.Name });
				if (!Ref.StableKey.IsZero() && !Ref.ExpectedAbi.IsZero())
				{
					AddDependency(Ref, Identity.Name);
				}
			};

			AddTypeRef(ScriptFn->returnType.GetTypeInfo());
			for (asUINT ParamIdx = 0; ParamIdx < ScriptFn->parameterTypes.GetLength(); ++ParamIdx)
			{
				AddTypeRef(ScriptFn->parameterTypes[ParamIdx].GetTypeInfo());
			}
			if (ScriptFn->scriptData != nullptr)
			{
				for (asUINT VarIdx = 0; VarIdx < ScriptFn->scriptData->variables.GetLength(); ++VarIdx)
				{
					if (const asSScriptVariable* Var = ScriptFn->scriptData->variables[VarIdx])
					{
						AddTypeRef(Var->type.GetTypeInfo());
					}
				}
				for (asUINT ObjIdx = 0; ObjIdx < ScriptFn->scriptData->objVariableTypes.GetLength(); ++ObjIdx)
				{
					AddTypeRef(ScriptFn->scriptData->objVariableTypes[ObjIdx]);
				}
				const asDWORD* BC = ScriptFn->scriptData->byteCode.AddressOf();
				const asDWORD* BCEnd = BC + ScriptFn->scriptData->byteCode.GetLength();
				while (BC < BCEnd)
				{
					const asEBCInstr Op = static_cast<asEBCInstr>(*reinterpret_cast<const asBYTE*>(BC));
					switch (Op)
					{
					case asBC_ALLOC:
						AddTypeRef(reinterpret_cast<asCTypeInfo*>(asBC_PTRARG(BC)));
						if (asCScriptEngine* RawEng = static_cast<asCScriptEngine*>(Engine.GetScriptEngine()))
						{
							const int FnId = asBC_INTARG(BC + AS_PTR_SIZE);
							if (FnId != 0)
							{
								AddFuncRef(static_cast<asCScriptFunction*>(RawEng->GetFunctionById(FnId)));
							}
						}
						break;
					case asBC_FREE:
					case asBC_OBJTYPE:
					case asBC_CopyScript:
					case asBC_FinConstruct:
					case asBC_REFCPY:
					case asBC_RefCpyV:
					case asBC_DestructScript:
						AddTypeRef(reinterpret_cast<asCTypeInfo*>(asBC_PTRARG(BC)));
						break;
					case asBC_RefCast:
						if (asCScriptEngine* RawEng = static_cast<asCScriptEngine*>(Engine.GetScriptEngine()))
						{
							AddTypeRef(RawEng->GetObjectTypeFromTypeId(BC[1]));
							AddTypeRef(RawEng->GetObjectTypeFromTypeId(BC[2]));
						}
						break;
					case asBC_CALL:
					case asBC_CALLINTF:
						if (asCScriptEngine* RawEng = static_cast<asCScriptEngine*>(Engine.GetScriptEngine()))
						{
							const int FnId = asBC_INTARG(BC);
							if (FnId != 0)
							{
								if (asCScriptFunction* TargetFn = static_cast<asCScriptFunction*>(RawEng->GetFunctionById(FnId)))
								{
									if (TargetFn->objectType != nullptr)
									{
										AddTypeRef(TargetFn->objectType);
									}
									AddFuncRef(TargetFn);
								}
							}
						}
						break;
					case asBC_CALLSYS:
					case asBC_Thiscall1:
					case asBC_FuncPtr:
						if (asCScriptFunction* TargetFn = reinterpret_cast<asCScriptFunction*>(asBC_PTRARG(BC)))
						{
							if (TargetFn->objectType != nullptr)
							{
								AddTypeRef(TargetFn->objectType);
							}
							AddFuncRef(TargetFn);
						}
						break;
					case asBC_PGA:
					case asBC_PshGPtr:
					case asBC_PshG4:
					case asBC_LDG:
					case asBC_LdGRdR4:
					case asBC_CpyVtoG4:
					case asBC_CpyGtoV4:
					case asBC_SetG4:
						AddGlobalRef(reinterpret_cast<void*>(asBC_PTRARG(BC)));
						break;
					default:
						break;
					}
					BC += asBCTypeSize[asBCInfo[Op].type];
				}
			}
			FnEntry.RequiredReferences.Sort();
		};

		const asUINT FuncCount = ScriptModule->GetFunctionCount();
		for (asUINT Idx = 0; Idx < FuncCount; ++Idx)
		{
			AppendScriptFunction(ScriptModule->GetFunctionByIndex(Idx));
		}

		const asUINT TypeCount = ScriptModule->GetObjectTypeCount();
		for (asUINT TypeIdx = 0; TypeIdx < TypeCount; ++TypeIdx)
		{
			if (asITypeInfo* TypeInfo = ScriptModule->GetObjectTypeByIndex(TypeIdx))
			{
				const asUINT MethodCount = TypeInfo->GetMethodCount();
				for (asUINT MethodIdx = 0; MethodIdx < MethodCount; ++MethodIdx)
				{
					AppendScriptFunction(TypeInfo->GetMethodByIndex(MethodIdx));
				}
			}
		}

		while (PendingModuleFunctions.Num() > 0)
		{
			asCScriptFunction* PendingFn = PendingModuleFunctions.Pop(EAllowShrinking::No);
			AppendScriptFunction(PendingFn);
		}
	}

	if (Snapshot->Modules.IsEmpty() || Snapshot->Functions.IsEmpty())
	{
		if (OutError != nullptr)
		{
			*OutError = TEXT("StaticJIT Bytecode generation snapshot captured zero script functions.");
		}
		return false;
	}

	OutSnapshot = Snapshot;
	return true;
}

#endif
