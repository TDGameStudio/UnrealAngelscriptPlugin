#include "AngelscriptToolWorkspace.h"

#include "as_builder.h"
#include "as_definitions_codec.h"
#include "as_objecttype.h"
#include "as_property.h"
#include "as_scriptfunction.h"
#include "frontend/Basic/as_diagnostic_renderer.h"
#include "frontend/Basic/as_diagnostics.h"
#include "frontend/Basic/as_verify_diagnostic_consumer.h"
#include "frontend/Sema/as_ast_checks.h"

#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformTime.h"
#include "Hash/Blake3.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Policies/CondensedJsonPrintPolicy.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"

namespace UE::Angelscript::Tool
{
	namespace ToolWorkspace_Private
	{
		static FString SeverityToString(AS_NAMESPACE_QUALIFIER asEDiagnosticSeverity Severity)
		{
			switch (Severity)
			{
				case AS_NAMESPACE_QUALIFIER asEDiagnosticSeverity::Error:
					return TEXT("error");
				case AS_NAMESPACE_QUALIFIER asEDiagnosticSeverity::Warning:
					return TEXT("warning");
				case AS_NAMESPACE_QUALIFIER asEDiagnosticSeverity::Note:
					return TEXT("note");
				default:
					return TEXT("info");
			}
		}

		static FString FormatTypeKind(const asCTypeInfo* Type)
		{
			if (!Type)
			{
				return TEXT("unknown");
			}
			if (Type->GetFlags() & asOBJ_ENUM)
			{
				return TEXT("enum");
			}
			if (const asCObjectType* Obj = CastToObjectType(const_cast<asCTypeInfo*>(Type)))
			{
				if (Obj->IsInterface())
				{
					return TEXT("interface");
				}
				if (Obj->GetFlags() & asOBJ_VALUE)
				{
					return TEXT("struct");
				}
				return TEXT("class");
			}
			return TEXT("type");
		}

		static FString MakeFullSymbolName(const char* Namespace, const char* Name)
		{
			const FString Ns = Namespace ? UTF8_TO_TCHAR(Namespace) : FString();
			const FString N = Name ? UTF8_TO_TCHAR(Name) : FString();
			return Ns.IsEmpty() ? N : (Ns + TEXT("::") + N);
		}

		static FString SerializeJsonObject(const TSharedRef<FJsonObject>& Obj)
		{
			FString Output;
			TSharedRef<TJsonWriter<TCHAR, TCondensedJsonPrintPolicy<TCHAR>>> Writer =
				TJsonWriterFactory<TCHAR, TCondensedJsonPrintPolicy<TCHAR>>::Create(&Output);
			FJsonSerializer::Serialize(Obj, Writer);
			return Output;
		}

		static bool MatchesFilter(const FString& Candidate, const FString& FilterGlob)
		{
			if (FilterGlob.IsEmpty() || FilterGlob == TEXT("*"))
			{
				return true;
			}
			if (FilterGlob.Contains(TEXT("*")) || FilterGlob.Contains(TEXT("?")))
			{
				return Candidate.MatchesWildcard(FilterGlob, ESearchCase::IgnoreCase);
			}
			return Candidate.Contains(FilterGlob, ESearchCase::IgnoreCase);
		}

		static bool ComputeFileSha256OrBlake3Match(
			const FString& ScriptRoot,
			const FPackModuleEntry& Entry)
		{
			if (Entry.SourceFileHashes.IsEmpty())
			{
				return false;
			}
			for (const FPackSourceFileHash& FileHash : Entry.SourceFileHashes)
			{
				FString Rel = FileHash.RelativePath;
				if (Rel.StartsWith(TEXT("/Angelscript/Game/")))
				{
					Rel.RightChopInline(18);
				}
				else if (Rel.StartsWith(TEXT("/")))
				{
					Rel.RightChopInline(1);
				}
				const FString FullPath = FPaths::Combine(ScriptRoot, Rel);
				TArray<uint8> Bytes;
				if (!IFileManager::Get().FileExists(*FullPath) || !FFileHelper::LoadFileToArray(Bytes, *FullPath))
				{
					return false;
				}
				const FBlake3Hash LiveHash = FBlake3::HashBuffer(Bytes.GetData(), static_cast<uint64>(Bytes.Num()));
				if (LiveHash != FileHash.ContentHash.Value)
				{
					return false;
				}
			}
			return true;
		}

		static FString PreprocessUnrealDirectives(const FString& RawCode)
		{
			// Strip standalone 'import Foo.Bar;' lines so files authored with explicit imports
			// also pass cleanly through asCBuilder's automatic-import analysis mode.
			TArray<FString> Lines;
			RawCode.ParseIntoArrayLines(Lines, false);
			FString Out;
			Out.Reserve(RawCode.Len() + 16);
			for (int32 i = 0; i < Lines.Num(); ++i)
			{
				const FString Trimmed = Lines[i].TrimStart();
				if (Trimmed.StartsWith(TEXT("import ")) && Trimmed.EndsWith(TEXT(";")))
				{
					Out += TEXT("// ");
					Out += Lines[i];
				}
				else
				{
					Out += Lines[i];
				}
				if (i + 1 < Lines.Num())
				{
					Out += TEXT("\n");
				}
			}
			return Out;
		}
	}

	bool FAngelscriptToolWorkspace::LoadHostFromBytes(TConstArrayView<uint8> HostBytes, FString& OutError)
	{
		TUniquePtr<asCDefinitions> Decoded;
		FString DecodeDetail;
		const asEDefinitionsCodecStatus Status = asCDefinitionsCodec::Decode(HostBytes, {}, Decoded, &DecodeDetail);
		if (Status != asEDefinitionsCodecStatus::Succeeded || !Decoded)
		{
			OutError = FString::Printf(
				TEXT("Failed to decode HostSnapshot definitions (status=%d%s)."),
				static_cast<int32>(Status),
				DecodeDetail.IsEmpty() ? TEXT("") : *FString::Printf(TEXT(", detail=%s"), *DecodeDetail));
			return false;
		}

		AS_NAMESPACE_QUALIFIER asSTypeContextOptions TypeCtxOpts;
		TypeCtxOpts.ArrayTemplateTypeName = TEXT("TArray");
		TypeCtxOpts.AllowEditorOnlyAccess = true;
		HostTypeContext = Decoded->GetIdentityContext().IsValid()
			? MakeShared<AS_NAMESPACE_QUALIFIER asCTypeContext, ESPMode::ThreadSafe>(
				TypeCtxOpts,
				Decoded->GetIdentityContext()->GetIdentityRegistryOwner())
			: MakeShared<AS_NAMESPACE_QUALIFIER asCTypeContext, ESPMode::ThreadSafe>(TypeCtxOpts);
		asCDefinitionsCodec::HydrateVerifiedIdentityRegistry(*Decoded, HostTypeContext->GetIdentityRegistry());
		HostDefs = MoveTemp(Decoded);
		return true;
	}

	bool FAngelscriptToolWorkspace::Initialize(const FToolWorkspaceConfig& InConfig, FString& OutError)
	{
		Config = InConfig;
		bInitialized = false;
		bHasPackToc = false;
		ResolvedPackPath.Reset();
		HostDefs.Reset();
		HostTypeContext.Reset();
		CachedModuleDefs.Reset();
		CachedModuleOrder.Reset();

		if (!Config.ScriptRoot.IsEmpty())
		{
			Config.ScriptRoot = FPaths::ConvertRelativePathToFull(Config.ScriptRoot);
			FPaths::NormalizeDirectoryName(Config.ScriptRoot);
		}

		FString TargetPath = Config.ExplicitHostOrPackPath;
		const bool bExplicit = !TargetPath.IsEmpty();
		if (bExplicit)
		{
			TargetPath = FPaths::ConvertRelativePathToFull(TargetPath);
			if (!IFileManager::Get().FileExists(*TargetPath))
			{
				OutError = FString::Printf(TEXT("Explicit host/cache file not found: %s"), *TargetPath);
				return false;
			}
		}
		else if (!Config.ScriptRoot.IsEmpty())
		{
			TargetPath = FToolPackReader::AutoDiscoverPackPath(Config.ScriptRoot);
		}

		if (!TargetPath.IsEmpty())
		{
			if (FToolPackReader::IsPackFile(TargetPath))
			{
				if (!FToolPackReader::ReadToc(TargetPath, PackToc, OutError))
				{
					if (bExplicit)
					{
						return false;
					}
					// Auto-discovered corrupt pack is ignored gracefully
					OutError.Reset();
				}
				else
				{
					bHasPackToc = true;
					ResolvedPackPath = TargetPath;
					if (PackToc.HostSnapshotSize > 0)
					{
						TArray<uint8> HostBytes;
						if (!FToolPackReader::ReadHostSnapshot(TargetPath, PackToc, HostBytes, OutError))
						{
							if (bExplicit)
							{
								return false;
							}
							bHasPackToc = false;
							OutError.Reset();
						}
						else if (!LoadHostFromBytes(HostBytes, OutError))
						{
							if (bExplicit)
							{
								return false;
							}
							bHasPackToc = false;
							OutError.Reset();
						}
					}
					else if (bExplicit)
					{
						OutError = FString::Printf(TEXT("Pack file has no embedded HostSnapshot: %s"), *TargetPath);
						return false;
					}
				}
			}
			else
			{
				// Standalone .asdef HostSnapshot file
				TArray<uint8> HostBytes;
				if (!FFileHelper::LoadFileToArray(HostBytes, *TargetPath))
				{
					OutError = FString::Printf(TEXT("Failed to read HostSnapshot file: %s"), *TargetPath);
					return false;
				}
				if (!LoadHostFromBytes(HostBytes, OutError))
				{
					return false;
				}
				ResolvedPackPath = TargetPath;
			}
		}

		if (!HostTypeContext.IsValid())
		{
			HostTypeContext = MakeShared<AS_NAMESPACE_QUALIFIER asCTypeContext, ESPMode::ThreadSafe>();
		}

		bInitialized = true;
		return true;
	}

	void FAngelscriptToolWorkspace::EnsureCachedModulesDecoded() const
	{
		if (!bHasPackToc || !CachedModuleDefs.IsEmpty() || ResolvedPackPath.IsEmpty())
		{
			return;
		}

		// Topological sort of cached modules by ResolvedDependencyModules
		TArray<FString> ModuleNames;
		PackToc.Modules.GetKeys(ModuleNames);
		ModuleNames.Sort();

		TMap<FString, int32> InDegree;
		TMap<FString, TArray<FString>> Dependents;
		for (const FString& Name : ModuleNames)
		{
			InDegree.Add(Name, 0);
		}
		for (const FString& Name : ModuleNames)
		{
			const FPackModuleEntry& Entry = PackToc.Modules.FindChecked(Name);
			for (const FString& Dep : Entry.ResolvedDependencyModules)
			{
				if (Dep != Name && InDegree.Contains(Dep))
				{
					InDegree[Name] += 1;
					Dependents.FindOrAdd(Dep).Add(Name);
				}
			}
		}

		TArray<FString> Queue;
		for (const FString& Name : ModuleNames)
		{
			if (InDegree[Name] == 0)
			{
				Queue.Add(Name);
			}
		}

		TArray<FString> Ordered;
		Ordered.Reserve(ModuleNames.Num());
		int32 Head = 0;
		while (Head < Queue.Num())
		{
			const FString Current = Queue[Head++];
			Ordered.Add(Current);
			if (const TArray<FString>* NextList = Dependents.Find(Current))
			{
				for (const FString& Next : *NextList)
				{
					int32& Deg = InDegree[Next];
					--Deg;
					if (Deg == 0)
					{
						Queue.Add(Next);
					}
				}
			}
		}
		for (const FString& Name : ModuleNames)
		{
			if (!Ordered.Contains(Name))
			{
				Ordered.Add(Name);
			}
		}

		TArray<asCDefinitions*> DepList;
		if (HostDefs.IsValid())
		{
			DepList.Add(HostDefs.Get());
		}

		for (const FString& ModName : Ordered)
		{
			TArray<uint8> DefsBytes;
			FString Err;
			if (!FToolPackReader::ReadModuleDefinitionsBytes(ResolvedPackPath, PackToc, ModName, DefsBytes, Err))
			{
				continue;
			}
			TUniquePtr<asCDefinitions> Decoded;
			if (asCDefinitionsCodec::Decode(DefsBytes, DepList, Decoded) == asEDefinitionsCodecStatus::Succeeded && Decoded)
			{
				asCDefinitionsCodec::HydrateVerifiedIdentityRegistry(*Decoded, HostTypeContext->GetIdentityRegistry());
				DepList.Add(Decoded.Get());
				CachedModuleDefs.Add(ModName, MoveTemp(Decoded));
				CachedModuleOrder.Add(ModName);
			}
		}
	}

	FString FAngelscriptToolWorkspace::ComputeLogicalModuleName(const FString& ScriptRoot, const FString& AbsoluteFilePath)
	{
		FString Rel = FPaths::ConvertRelativePathToFull(AbsoluteFilePath);
		FPaths::NormalizeFilename(Rel);
		if (!ScriptRoot.IsEmpty())
		{
			FString NormRoot = ScriptRoot;
			FPaths::NormalizeDirectoryName(NormRoot);
			FPaths::MakePathRelativeTo(Rel, *(NormRoot + TEXT("/")));
		}
		Rel = FPaths::ChangeExtension(Rel, TEXT(""));
		Rel.ReplaceInline(TEXT("\\"), TEXT("."));
		Rel.ReplaceInline(TEXT("/"), TEXT("."));
		while (Rel.StartsWith(TEXT(".")))
		{
			Rel.RightChopInline(1);
		}
		return Rel;
	}

	FToolCheckResult FAngelscriptToolWorkspace::Check(const TArray<FString>& TargetFiles, bool bEnableStaticChecks) const
	{
		const double StartSec = FPlatformTime::Seconds();
		FToolCheckResult Result;

		if (!bInitialized)
		{
			Result.bInfrastructureError = true;
			Result.ErrorMessage = TEXT("Workspace is not initialized.");
			Result.ElapsedMs = (FPlatformTime::Seconds() - StartSec) * 1000.0;
			return Result;
		}

		// 1. Resolve list of files to compile/check
		TArray<FString> FilesToCheck;
		if (!TargetFiles.IsEmpty())
		{
			for (const FString& InputPath : TargetFiles)
			{
				FString FullPath = InputPath;
				if (FPaths::IsRelative(FullPath) && !Config.ScriptRoot.IsEmpty())
				{
					const FString UnderRoot = FPaths::Combine(Config.ScriptRoot, FullPath);
					if (IFileManager::Get().FileExists(*UnderRoot))
					{
						FullPath = UnderRoot;
					}
				}
				FullPath = FPaths::ConvertRelativePathToFull(FullPath);
				if (!IFileManager::Get().FileExists(*FullPath))
				{
					Result.bInfrastructureError = true;
					Result.ErrorMessage = FString::Printf(TEXT("Target script file not found: %s"), *InputPath);
					Result.ElapsedMs = (FPlatformTime::Seconds() - StartSec) * 1000.0;
					return Result;
				}
				FilesToCheck.AddUnique(FullPath);
			}
		}
		else if (!Config.ScriptRoot.IsEmpty())
		{
			if (!IFileManager::Get().DirectoryExists(*Config.ScriptRoot))
			{
				Result.bInfrastructureError = true;
				Result.ErrorMessage = FString::Printf(TEXT("Script root directory not found: %s"), *Config.ScriptRoot);
				Result.ElapsedMs = (FPlatformTime::Seconds() - StartSec) * 1000.0;
				return Result;
			}
			IFileManager::Get().FindFilesRecursive(FilesToCheck, *Config.ScriptRoot, TEXT("*.as"), true, false);
			FilesToCheck.Sort();
		}
		else
		{
			Result.bInfrastructureError = true;
			Result.ErrorMessage = TEXT("No target files or --script-root specified.");
			Result.ElapsedMs = (FPlatformTime::Seconds() - StartSec) * 1000.0;
			return Result;
		}

		if (FilesToCheck.IsEmpty())
		{
			Result.bSuccess = true;
			Result.ElapsedMs = (FPlatformTime::Seconds() - StartSec) * 1000.0;
			return Result;
		}

		// 2. Build dependencies: HostDefs + any unchanged cached sibling modules from ModuleCache.aspack
		TSet<FString> TargetModuleNames;
		for (const FString& File : FilesToCheck)
		{
			TargetModuleNames.Add(ComputeLogicalModuleName(Config.ScriptRoot, File));
		}

		AS_NAMESPACE_QUALIFIER asSTypeContextOptions TypeCtxOpts;
		TypeCtxOpts.ArrayTemplateTypeName = TEXT("TArray");
		TypeCtxOpts.AllowEditorOnlyAccess = true;
		TSharedRef<AS_NAMESPACE_QUALIFIER asCTypeContext, ESPMode::ThreadSafe> RunTypeContext =
			(HostDefs.IsValid() && HostDefs->GetIdentityContext().IsValid())
				? MakeShared<AS_NAMESPACE_QUALIFIER asCTypeContext, ESPMode::ThreadSafe>(
					TypeCtxOpts,
					HostDefs->GetIdentityContext()->GetIdentityRegistryOwner())
				: MakeShared<AS_NAMESPACE_QUALIFIER asCTypeContext, ESPMode::ThreadSafe>(TypeCtxOpts);
		TArray<asCDefinitions*> Dependencies;
		if (HostDefs.IsValid())
		{
			Dependencies.Add(HostDefs.Get());
		}

		if (bHasPackToc && !TargetFiles.IsEmpty())
		{
			EnsureCachedModulesDecoded();
			for (const FString& ModName : CachedModuleOrder)
			{
				if (TargetModuleNames.Contains(ModName))
				{
					continue;
				}
				if (const TUniquePtr<asCDefinitions>* ModDefs = CachedModuleDefs.Find(ModName))
				{
					if (ModDefs->IsValid())
					{
						Dependencies.Add(ModDefs->Get());
						++Result.CachedModulesReused;
					}
				}
			}
		}

		// 3. Load target source files into asCBuilder
		TArray<TSharedRef<const FAngelscriptSource, ESPMode::ThreadSafe>> Sources;
		Sources.Reserve(FilesToCheck.Num());
		for (const FString& File : FilesToCheck)
		{
			FString RawCode;
			if (!FFileHelper::LoadFileToString(RawCode, *File))
			{
				Result.bInfrastructureError = true;
				Result.ErrorMessage = FString::Printf(TEXT("Failed to read script file: %s"), *File);
				Result.ElapsedMs = (FPlatformTime::Seconds() - StartSec) * 1000.0;
				return Result;
			}

			FString LogicalPath = FPaths::ConvertRelativePathToFull(File);
			FPaths::NormalizeFilename(LogicalPath);
			if (!Config.ScriptRoot.IsEmpty())
			{
				FString NormRoot = Config.ScriptRoot;
				FPaths::NormalizeDirectoryName(NormRoot);
				FPaths::MakePathRelativeTo(LogicalPath, *(NormRoot + TEXT("/")));
			}
			const FString Processed = ToolWorkspace_Private::PreprocessUnrealDirectives(RawCode);
			FString NormalizedLogical = LogicalPath;
			NormalizedLogical.ReplaceInline(TEXT("\\"), TEXT("/"));
			while (NormalizedLogical.StartsWith(TEXT("/")))
			{
				NormalizedLogical.RemoveAt(0);
			}
			FAngelscriptSource Src(NormalizedLogical, FUtf8String(Processed));
			Src.AbsoluteFilename = File;
			Src.RelativeFilename = NormalizedLogical;
			Src.ModuleName = ComputeLogicalModuleName(Config.ScriptRoot, File);
			Sources.Add(MakeShared<const FAngelscriptSource, ESPMode::ThreadSafe>(MoveTemp(Src)));
		}

		Result.FilesChecked = Sources.Num();

		AS_NAMESPACE_QUALIFIER asSBuilderOptions Options;
		Options.StableScope = TEXT("angelscript-tool-check");
		Options.TypeContext = RunTypeContext;
		Options.Dependencies = Dependencies;
		Options.Diagnostics.bEnableWarnings = bEnableStaticChecks;
		for (const FString& Def : Config.PreprocessorDefines)
		{
			Options.PreprocessorFlags.Add(Def, true);
		}
		if (!Options.PreprocessorFlags.Contains(TEXT("EDITOR")))
		{
			Options.PreprocessorFlags.Add(TEXT("EDITOR"), true);
		}

		asCBuilder Builder(Sources, Options);
		const bool bVerified = Builder.RunThrough(AS_NAMESPACE_QUALIFIER asEBuilderStage::ASTVerified);

		if (bEnableStaticChecks && Builder.GetCompilationSession() != nullptr)
		{
			AS_NAMESPACE_QUALIFIER asCASTCheckRunner CheckRunner;
			CheckRunner.AddDefaultAICodeChecks();
			CheckRunner.Run(*Builder.GetCompilationSession(), Builder.GetCompilationSession()->GetDiagnosticsEngine());
		}

		// 4. Extract structured diagnostics and Clang-style rendered text
		const TSharedRef<const AS_NAMESPACE_QUALIFIER asCDiagnosticResult, ESPMode::ThreadSafe> DiagResult =
			Builder.CaptureDiagnosticResult();
		AS_NAMESPACE_QUALIFIER asCDiagnosticRenderer Renderer;
		Result.RenderedClangText = Renderer.FormatAllClang(*DiagResult);

		for (const AS_NAMESPACE_QUALIFIER asSDiagnosticGroup& Group : DiagResult->GetVisibleGroups())
		{
			const AS_NAMESPACE_QUALIFIER asSDiagnosticRecord& Record = Group.Primary;
			FToolDiagnosticItem Item;
			Item.Severity = ToolWorkspace_Private::SeverityToString(Record.Severity);
			Item.Code = FString::Printf(TEXT("AS%04u"), static_cast<uint32>(Record.DiagnosticID));
			Item.File = Record.StableSourceKey;
			if (Record.bHasLocation)
			{
				AS_NAMESPACE_QUALIFIER asSSourceLineColumn LineCol;
				if (DiagResult->GetSources().TryGetLineColumn(Record.PrimaryRange.Begin, LineCol))
				{
					Item.Line = static_cast<int32>(LineCol.Line);
					Item.Column = static_cast<int32>(LineCol.Column);
				}
			}
			const AS_NAMESPACE_QUALIFIER asSDiagnosticCatalogDescriptor* Desc =
				AS_NAMESPACE_QUALIFIER asFindDiagnosticCatalog(Record.DiagnosticID);
			Item.Message = AS_NAMESPACE_QUALIFIER asCDiagnosticRenderer::Render(
				Desc ? FStringView(Desc->Format) : FStringView(TEXT("{0}")),
				Record);
			for (const AS_NAMESPACE_QUALIFIER asSDiagnosticRecord& Note : Group.Notes)
			{
				const AS_NAMESPACE_QUALIFIER asSDiagnosticCatalogDescriptor* NoteDesc =
					AS_NAMESPACE_QUALIFIER asFindDiagnosticCatalog(Note.DiagnosticID);
				Item.Notes.Add(AS_NAMESPACE_QUALIFIER asCDiagnosticRenderer::Render(
					NoteDesc ? FStringView(NoteDesc->Format) : FStringView(TEXT("{0}")),
					Note));
			}
			for (const AS_NAMESPACE_QUALIFIER asSDiagnosticFixIt& FixIt : Record.FixIts)
			{
				const FUTF8ToTCHAR FixConv(
					reinterpret_cast<const ANSICHAR*>(FixIt.ReplacementUtf8.GetData()),
					FixIt.ReplacementUtf8.Num());
				Item.Fixes.Add(FString(FixConv.Length(), FixConv.Get()));
			}

			if (Record.Severity == AS_NAMESPACE_QUALIFIER asEDiagnosticSeverity::Error)
			{
				++Result.ErrorCount;
			}
			else if (Record.Severity == AS_NAMESPACE_QUALIFIER asEDiagnosticSeverity::Warning)
			{
				++Result.WarningCount;
			}
			Result.Diagnostics.Add(MoveTemp(Item));
		}

		// If RunThrough failed without structured records, surface stage failure message
		if (!bVerified && Result.ErrorCount == 0)
		{
			for (int32 S = 0; S <= static_cast<int32>(AS_NAMESPACE_QUALIFIER asEBuilderStage::Failed); ++S)
			{
				if (const AS_NAMESPACE_QUALIFIER asSBuilderStageResult* StageRes =
					Builder.GetStageResult(static_cast<AS_NAMESPACE_QUALIFIER asEBuilderStage>(S)))
				{
					if (!StageRes->Succeeded && !StageRes->Error.IsEmpty())
					{
						FToolDiagnosticItem Fallback;
						Fallback.Severity = TEXT("error");
						Fallback.Code = TEXT("AS0001");
						Fallback.Message = StageRes->Error;
						Result.Diagnostics.Add(MoveTemp(Fallback));
						++Result.ErrorCount;
						break;
					}
				}
			}
		}

		Result.bSuccess = bVerified && Result.ErrorCount == 0;
		Result.ElapsedMs = (FPlatformTime::Seconds() - StartSec) * 1000.0;
		return Result;
	}

	FToolCheckResult FAngelscriptToolWorkspace::Verify(
		const TArray<FString>& TargetFiles,
		bool bEnableStaticChecks,
		const FString& Prefix) const
	{
		FToolCheckResult Result;
		const double StartSec = FPlatformTime::Seconds();
		if (!bInitialized)
		{
			Result.bInfrastructureError = true;
			Result.ErrorMessage = TEXT("Workspace is not initialized");
			return Result;
		}
		if (TargetFiles.IsEmpty())
		{
			Result.bInfrastructureError = true;
			Result.ErrorMessage = TEXT("Verify requires at least one target .as file");
			return Result;
		}

		TArray<TSharedRef<const FAngelscriptSource, ESPMode::ThreadSafe>> Sources;
		for (const FString& File : TargetFiles)
		{
			FString RawCode;
			if (!FFileHelper::LoadFileToString(RawCode, *File))
			{
				Result.bInfrastructureError = true;
				Result.ErrorMessage = FString::Printf(TEXT("Failed to read source file: %s"), *File);
				return Result;
			}
			const FString Processed = ToolWorkspace_Private::PreprocessUnrealDirectives(RawCode);
			FString LogicalPath = FPaths::GetCleanFilename(File);
			FAngelscriptSource Src(LogicalPath, FUtf8String(Processed));
			Src.AbsoluteFilename = File;
			Src.RelativeFilename = LogicalPath;
			Src.ModuleName = FPaths::GetBaseFilename(File);
			Sources.Add(MakeShared<const FAngelscriptSource, ESPMode::ThreadSafe>(MoveTemp(Src)));
		}

		Result.FilesChecked = Sources.Num();
		AS_NAMESPACE_QUALIFIER asSBuilderOptions Options;
		Options.StableScope = TEXT("angelscript-tool-verify");
		Options.TypeContext = HostTypeContext;
		if (HostDefs.IsValid())
		{
			Options.Dependencies.Add(HostDefs.Get());
		}
		Options.Diagnostics.bEnableWarnings = bEnableStaticChecks;
		for (const FString& Def : Config.PreprocessorDefines)
		{
			Options.PreprocessorFlags.Add(Def, true);
		}
		if (!Options.PreprocessorFlags.Contains(TEXT("EDITOR")))
		{
			Options.PreprocessorFlags.Add(TEXT("EDITOR"), true);
		}

		asCBuilder Builder(Sources, Options);
		Builder.RunThrough(AS_NAMESPACE_QUALIFIER asEBuilderStage::ASTVerified);
		if (bEnableStaticChecks && Builder.GetCompilationSession() != nullptr)
		{
			AS_NAMESPACE_QUALIFIER asCASTCheckRunner CheckRunner;
			CheckRunner.AddDefaultAICodeChecks();
			CheckRunner.Run(*Builder.GetCompilationSession(), Builder.GetCompilationSession()->GetDiagnosticsEngine());
		}

		const TSharedRef<const AS_NAMESPACE_QUALIFIER asCDiagnosticResult, ESPMode::ThreadSafe> DiagResult =
			Builder.CaptureDiagnosticResult();
		AS_NAMESPACE_QUALIFIER asCVerifyDiagnosticConsumer Verifier;
		Verifier.SetPrefix(Prefix);
		Verifier.SetRequireDirectives(true);
		Verifier.HandleDiagnosticResult(*DiagResult);

		Result.bSuccess = Verifier.Passed();
		Result.RenderedClangText = Verifier.FormatReport();
		for (const FString& Mismatch : Verifier.GetMismatches())
		{
			FToolDiagnosticItem Item;
			Item.Severity = TEXT("error");
			Item.Code = TEXT("VERIFY");
			Item.Message = Mismatch;
			Result.Diagnostics.Add(MoveTemp(Item));
			++Result.ErrorCount;
		}
		Result.ElapsedMs = (FPlatformTime::Seconds() - StartSec) * 1000.0;
		return Result;
	}

	FToolInspectResult FAngelscriptToolWorkspace::InspectSymbol(const FString& SymbolName) const
	{
		FToolInspectResult Out;
		Out.Query = SymbolName;
		if (!bInitialized || SymbolName.IsEmpty())
		{
			return Out;
		}

		EnsureCachedModulesDecoded();

		TArray<const asCDefinitions*> AllDefs;
		if (HostDefs.IsValid())
		{
			AllDefs.Add(HostDefs.Get());
		}
		for (const FString& ModName : CachedModuleOrder)
		{
			if (const TUniquePtr<asCDefinitions>* Mod = CachedModuleDefs.Find(ModName))
			{
				if (Mod->IsValid())
				{
					AllDefs.Add(Mod->Get());
				}
			}
		}

		// 1. Search types first (exact match on FullName or bare Name)
		for (const asCDefinitions* Defs : AllDefs)
		{
			for (asCTypeInfo* Type : Defs->GetTypes())
			{
				if (!Type)
				{
					continue;
				}
				const FString BareName = UTF8_TO_TCHAR(Type->GetName());
				const FString FullName = ToolWorkspace_Private::MakeFullSymbolName(Type->GetNamespace(), Type->GetName());
				if (!SymbolName.Equals(FullName, ESearchCase::IgnoreCase)
					&& !SymbolName.Equals(BareName, ESearchCase::IgnoreCase))
				{
					continue;
				}

				Out.bFound = true;
				Out.Kind = ToolWorkspace_Private::FormatTypeKind(Type);
				Out.Name = BareName;
				Out.Namespace = UTF8_TO_TCHAR(Type->GetNamespace());

				if (Type->GetFlags() & asOBJ_ENUM)
				{
					const asCEnumType* EnumType = static_cast<const asCEnumType*>(Type);
					for (asUINT i = 0; i < EnumType->enumValues.GetLength(); ++i)
					{
						if (EnumType->enumValues[i])
						{
							Out.EnumValues.Add(FString::Printf(
								TEXT("%s = %lld"),
								UTF8_TO_TCHAR(EnumType->enumValues[i]->name.AddressOf()),
								static_cast<long long>(EnumType->enumValues[i]->value)));
						}
					}
				}
				else if (const asCObjectType* Obj = CastToObjectType(Type))
				{
					if (Obj->derivedFrom)
					{
						Out.BaseType = ToolWorkspace_Private::MakeFullSymbolName(
							Obj->derivedFrom->GetNamespace(),
							Obj->derivedFrom->GetName());
					}
					for (asUINT i = 0; i < Obj->interfaces.GetLength(); ++i)
					{
						if (Obj->interfaces[i])
						{
							Out.Interfaces.Add(ToolWorkspace_Private::MakeFullSymbolName(
								Obj->interfaces[i]->GetNamespace(),
								Obj->interfaces[i]->GetName()));
						}
					}
					for (asUINT i = 0; i < Obj->localProperties.GetLength(); ++i)
					{
						if (const asCObjectProperty* Prop = Obj->localProperties[i])
						{
							Out.Properties.Add(FString::Printf(
								TEXT("%s %s"),
								UTF8_TO_TCHAR(Prop->type.Format(Obj->nameSpace).AddressOf()),
								UTF8_TO_TCHAR(Prop->name.AddressOf())));
						}
					}
					for (asUINT i = 0; i < Obj->metadataMethods.GetLength(); ++i)
					{
						if (const asCScriptFunction* Fn = Obj->metadataMethods[i])
						{
							const asCString Decl = Fn->GetDeclaration(false, true, true);
							Out.Methods.Add(FString(UTF8_TO_TCHAR(Decl.AddressOf())));
						}
					}
				}
				return Out;
			}
		}

		// 2. Search global functions (collect all overloads)
		for (const asCDefinitions* Defs : AllDefs)
		{
			for (asCScriptFunction* Fn : Defs->GetFunctions())
			{
				if (!Fn || Fn->objectType)
				{
					continue;
				}
				const FString BareName = UTF8_TO_TCHAR(Fn->GetName());
				const FString FullName = ToolWorkspace_Private::MakeFullSymbolName(Fn->GetNamespace(), Fn->GetName());
				if (SymbolName.Equals(FullName, ESearchCase::IgnoreCase)
					|| SymbolName.Equals(BareName, ESearchCase::IgnoreCase))
				{
					Out.bFound = true;
					Out.Kind = TEXT("function");
					Out.Name = BareName;
					Out.Namespace = UTF8_TO_TCHAR(Fn->GetNamespace());
					const asCString Decl = Fn->GetDeclaration(false, true, true);
					Out.Overloads.Add(FString(UTF8_TO_TCHAR(Decl.AddressOf())));
				}
			}
		}
		if (Out.bFound)
		{
			return Out;
		}

		// 3. Search global properties
		for (const asCDefinitions* Defs : AllDefs)
		{
			for (asCGlobalProperty* Prop : Defs->GetGlobals())
			{
				if (!Prop)
				{
					continue;
				}
				const FString BareName = UTF8_TO_TCHAR(Prop->name.AddressOf());
				const FString Ns = Prop->nameSpace ? UTF8_TO_TCHAR(Prop->nameSpace->name.AddressOf()) : FString();
				const FString FullName = Ns.IsEmpty() ? BareName : (Ns + TEXT("::") + BareName);
				if (SymbolName.Equals(FullName, ESearchCase::IgnoreCase)
					|| SymbolName.Equals(BareName, ESearchCase::IgnoreCase))
				{
					Out.bFound = true;
					Out.Kind = TEXT("global");
					Out.Name = BareName;
					Out.Namespace = Ns;
					Out.GlobalType = UTF8_TO_TCHAR(Prop->type.Format(Prop->nameSpace).AddressOf());
					return Out;
				}
			}
		}

		return Out;
	}

	TArray<FToolSymbolSummary> FAngelscriptToolWorkspace::ListSymbols(const FString& FilterGlob, int32 MaxResults) const
	{
		TArray<FToolSymbolSummary> Out;
		if (!bInitialized)
		{
			return Out;
		}

		EnsureCachedModulesDecoded();

		auto CollectFromDefs = [&](const asCDefinitions* Defs, const FString& SourceLabel)
		{
			if (!Defs)
			{
				return;
			}
			for (asCTypeInfo* Type : Defs->GetTypes())
			{
				if (!Type || (MaxResults > 0 && Out.Num() >= MaxResults))
				{
					break;
				}
				const FString FullName = ToolWorkspace_Private::MakeFullSymbolName(Type->GetNamespace(), Type->GetName());
				if (!ToolWorkspace_Private::MatchesFilter(FullName, FilterGlob))
				{
					continue;
				}
				FToolSymbolSummary S;
				S.Kind = ToolWorkspace_Private::FormatTypeKind(Type);
				S.Name = UTF8_TO_TCHAR(Type->GetName());
				S.Namespace = UTF8_TO_TCHAR(Type->GetNamespace());
				S.FullName = FullName;
				S.Source = SourceLabel;
				Out.Add(MoveTemp(S));
			}
			for (asCScriptFunction* Fn : Defs->GetFunctions())
			{
				if (!Fn || Fn->objectType || (MaxResults > 0 && Out.Num() >= MaxResults))
				{
					continue;
				}
				const FString FullName = ToolWorkspace_Private::MakeFullSymbolName(Fn->GetNamespace(), Fn->GetName());
				if (!ToolWorkspace_Private::MatchesFilter(FullName, FilterGlob))
				{
					continue;
				}
				FToolSymbolSummary S;
				S.Kind = TEXT("function");
				S.Name = UTF8_TO_TCHAR(Fn->GetName());
				S.Namespace = UTF8_TO_TCHAR(Fn->GetNamespace());
				S.FullName = FullName;
				S.Source = SourceLabel;
				Out.Add(MoveTemp(S));
			}
		};

		CollectFromDefs(HostDefs.Get(), TEXT("host"));
		for (const FString& ModName : CachedModuleOrder)
		{
			if (const TUniquePtr<asCDefinitions>* Mod = CachedModuleDefs.Find(ModName))
			{
				CollectFromDefs(Mod->Get(), ModName);
			}
		}

		return Out;
	}

	FString FAngelscriptToolWorkspace::FormatCheckResultJson(const FToolCheckResult& Result)
	{
		TSharedRef<FJsonObject> Root = MakeShared<FJsonObject>();
		Root->SetBoolField(TEXT("ok"), Result.bSuccess);
		Root->SetBoolField(TEXT("infrastructureError"), Result.bInfrastructureError);
		if (!Result.ErrorMessage.IsEmpty())
		{
			Root->SetStringField(TEXT("error"), Result.ErrorMessage);
		}
		Root->SetNumberField(TEXT("filesChecked"), Result.FilesChecked);
		Root->SetNumberField(TEXT("cachedModulesReused"), Result.CachedModulesReused);
		Root->SetNumberField(TEXT("errorCount"), Result.ErrorCount);
		Root->SetNumberField(TEXT("warningCount"), Result.WarningCount);
		Root->SetNumberField(TEXT("elapsedMs"), Result.ElapsedMs);

		TArray<TSharedPtr<FJsonValue>> DiagArray;
		DiagArray.Reserve(Result.Diagnostics.Num());
		for (const FToolDiagnosticItem& Item : Result.Diagnostics)
		{
			TSharedRef<FJsonObject> D = MakeShared<FJsonObject>();
			D->SetStringField(TEXT("file"), Item.File);
			D->SetNumberField(TEXT("line"), Item.Line);
			D->SetNumberField(TEXT("column"), Item.Column);
			D->SetStringField(TEXT("code"), Item.Code);
			D->SetStringField(TEXT("severity"), Item.Severity);
			D->SetStringField(TEXT("message"), Item.Message);
			if (!Item.Notes.IsEmpty())
			{
				TArray<TSharedPtr<FJsonValue>> NotesArr;
				for (const FString& Note : Item.Notes)
				{
					NotesArr.Add(MakeShared<FJsonValueString>(Note));
				}
				D->SetArrayField(TEXT("notes"), NotesArr);
			}
			if (!Item.Fixes.IsEmpty())
			{
				TArray<TSharedPtr<FJsonValue>> FixesArr;
				for (const FString& Fix : Item.Fixes)
				{
					FixesArr.Add(MakeShared<FJsonValueString>(Fix));
				}
				D->SetArrayField(TEXT("fixes"), FixesArr);
			}
			DiagArray.Add(MakeShared<FJsonValueObject>(D));
		}
		Root->SetArrayField(TEXT("diagnostics"), DiagArray);
		return ToolWorkspace_Private::SerializeJsonObject(Root);
	}

	FString FAngelscriptToolWorkspace::FormatCheckResultText(const FToolCheckResult& Result)
	{
		if (Result.bInfrastructureError)
		{
			return FString::Printf(TEXT("error: %s\n"), *Result.ErrorMessage);
		}
		if (!Result.RenderedClangText.IsEmpty())
		{
			return Result.RenderedClangText.EndsWith(TEXT("\n"))
				? Result.RenderedClangText
				: (Result.RenderedClangText + TEXT("\n"));
		}
		FString Out;
		for (const FToolDiagnosticItem& Item : Result.Diagnostics)
		{
			Out += FString::Printf(
				TEXT("%s:%d:%d: %s[%s]: %s\n"),
				*Item.File,
				Item.Line,
				Item.Column,
				*Item.Severity,
				*Item.Code,
				*Item.Message);
		}
		if (Out.IsEmpty())
		{
			Out = FString::Printf(
				TEXT("OK: %d file(s) checked (%d cached reused) in %.1f ms.\n"),
				Result.FilesChecked,
				Result.CachedModulesReused,
				Result.ElapsedMs);
		}
		return Out;
	}

	FString FAngelscriptToolWorkspace::FormatInspectResultJson(const FToolInspectResult& Result)
	{
		TSharedRef<FJsonObject> Root = MakeShared<FJsonObject>();
		Root->SetBoolField(TEXT("found"), Result.bFound);
		Root->SetStringField(TEXT("query"), Result.Query);
		if (Result.bFound)
		{
			Root->SetStringField(TEXT("kind"), Result.Kind);
			Root->SetStringField(TEXT("name"), Result.Name);
			Root->SetStringField(TEXT("namespace"), Result.Namespace);
			if (!Result.BaseType.IsEmpty())
			{
				Root->SetStringField(TEXT("baseType"), Result.BaseType);
			}
			auto MakeStrArr = [](const TArray<FString>& Arr)
			{
				TArray<TSharedPtr<FJsonValue>> Vals;
				Vals.Reserve(Arr.Num());
				for (const FString& S : Arr)
				{
					Vals.Add(MakeShared<FJsonValueString>(S));
				}
				return Vals;
			};
			if (!Result.Interfaces.IsEmpty())
			{
				Root->SetArrayField(TEXT("interfaces"), MakeStrArr(Result.Interfaces));
			}
			if (!Result.Properties.IsEmpty())
			{
				Root->SetArrayField(TEXT("properties"), MakeStrArr(Result.Properties));
			}
			if (!Result.Methods.IsEmpty())
			{
				Root->SetArrayField(TEXT("methods"), MakeStrArr(Result.Methods));
			}
			if (!Result.EnumValues.IsEmpty())
			{
				Root->SetArrayField(TEXT("enumValues"), MakeStrArr(Result.EnumValues));
			}
			if (!Result.Overloads.IsEmpty())
			{
				Root->SetArrayField(TEXT("overloads"), MakeStrArr(Result.Overloads));
			}
			if (!Result.GlobalType.IsEmpty())
			{
				Root->SetStringField(TEXT("type"), Result.GlobalType);
			}
		}
		return ToolWorkspace_Private::SerializeJsonObject(Root);
	}

	FString FAngelscriptToolWorkspace::FormatInspectResultText(const FToolInspectResult& Result)
	{
		if (!Result.bFound)
		{
			return FString::Printf(TEXT("Symbol not found: %s\n"), *Result.Query);
		}
		FString Out = FString::Printf(
			TEXT("%s %s%s\n"),
			*Result.Kind,
			Result.Namespace.IsEmpty() ? TEXT("") : *(Result.Namespace + TEXT("::")),
			*Result.Name);
		if (!Result.BaseType.IsEmpty())
		{
			Out += FString::Printf(TEXT("  base: %s\n"), *Result.BaseType);
		}
		for (const FString& P : Result.Properties)
		{
			Out += FString::Printf(TEXT("  prop: %s\n"), *P);
		}
		for (const FString& M : Result.Methods)
		{
			Out += FString::Printf(TEXT("  method: %s\n"), *M);
		}
		for (const FString& E : Result.EnumValues)
		{
			Out += FString::Printf(TEXT("  enum: %s\n"), *E);
		}
		for (const FString& O : Result.Overloads)
		{
			Out += FString::Printf(TEXT("  overload: %s\n"), *O);
		}
		if (!Result.GlobalType.IsEmpty())
		{
			Out += FString::Printf(TEXT("  type: %s\n"), *Result.GlobalType);
		}
		return Out;
	}

	FString FAngelscriptToolWorkspace::FormatSymbolsJson(const TArray<FToolSymbolSummary>& Symbols)
	{
		TSharedRef<FJsonObject> Root = MakeShared<FJsonObject>();
		Root->SetNumberField(TEXT("count"), Symbols.Num());
		TArray<TSharedPtr<FJsonValue>> Items;
		Items.Reserve(Symbols.Num());
		for (const FToolSymbolSummary& S : Symbols)
		{
			TSharedRef<FJsonObject> Obj = MakeShared<FJsonObject>();
			Obj->SetStringField(TEXT("kind"), S.Kind);
			Obj->SetStringField(TEXT("name"), S.Name);
			Obj->SetStringField(TEXT("namespace"), S.Namespace);
			Obj->SetStringField(TEXT("fullName"), S.FullName);
			Obj->SetStringField(TEXT("source"), S.Source);
			Items.Add(MakeShared<FJsonValueObject>(Obj));
		}
		Root->SetArrayField(TEXT("symbols"), Items);
		return ToolWorkspace_Private::SerializeJsonObject(Root);
	}

	FString FAngelscriptToolWorkspace::FormatSymbolsText(const TArray<FToolSymbolSummary>& Symbols)
	{
		FString Out;
		for (const FToolSymbolSummary& S : Symbols)
		{
			Out += FString::Printf(TEXT("%-10s %-40s [%s]\n"), *S.Kind, *S.FullName, *S.Source);
		}
		return Out;
	}
}
