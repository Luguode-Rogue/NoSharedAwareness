#include <F4SE/Impl/PCH.h>
#include <F4SE/API.h>
#include <F4SE/Interfaces.h>
#include <F4SE/Version.h>

#include "Source/IARuntime.h"

F4SE_PLUGIN_VERSION = []() noexcept {
    F4SE::PluginVersionData v{};
    v.PluginName("IsolatedAwareness");
    v.AuthorName("Luguode-Rogue");
    v.PluginVersion({14, 5, 0, 0});
    v.CompatibleVersions({IA::classic});
    return v;
}();

static bool supported(const F4SE::QueryInterface* api)
{
    return api && !api->IsEditor() && IA::supported(api->RuntimeVersion());
}

extern "C" __declspec(dllexport) bool F4SEPlugin_Query(const F4SE::QueryInterface* api, F4SE::PluginInfo* info)
{
    if (info) *info = { F4SE::PluginInfo::kVersion, "IsolatedAwareness", 19 };
    return supported(api);
}

bool StartPlugin();

extern "C" __declspec(dllexport) bool F4SEPlugin_Load(const F4SE::LoadInterface* api)
{
    if (!supported(api)) return false;
    F4SE::Init(api, F4SE::InitInfo{ .log = false, .hook = false });
    return StartPlugin();
}
