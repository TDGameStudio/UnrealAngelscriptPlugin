#include "Core/AngelscriptRuntimeModule.h"
#include "Core/AngelscriptRuntimeBindRegistration.h"

IMPLEMENT_MODULE(FAngelscriptRuntimeModule, AngelscriptRuntime);

FAngelscriptRuntimeModule::FAngelscriptRuntimeModule() = default;
FAngelscriptRuntimeModule::~FAngelscriptRuntimeModule() = default;

void FAngelscriptRuntimeModule::StartupModule()
{
	RegisterAngelscriptRuntimeBinds();
}

void FAngelscriptRuntimeModule::ShutdownModule()
{
}
