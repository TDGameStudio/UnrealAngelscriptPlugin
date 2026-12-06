using UnrealBuildTool;

public class AngelscriptClangBindTool : ModuleRules
{
	public AngelscriptClangBindTool(ReadOnlyTargetRules Target) : base(Target)
	{
		PublicIncludePathModuleNames.Add("Launch");

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"Json",
			"Projects",
			"LLVM",
		});

		PrivateDefinitions.Add("WITH_ANGELSCRIPT_CLANG_LIBTOOLING=1");

		// Clang AST / LibTooling headers use standard C++ constructs that trigger some MSVC warnings.
		CppCompileWarningSettings.UndefinedIdentifierWarningLevel = WarningLevel.Off;
	}
}
