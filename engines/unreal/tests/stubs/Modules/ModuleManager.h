#pragma once
class FDefaultModuleImpl {};
#define IMPLEMENT_MODULE(Impl, Name) [[maybe_unused]] static Impl Name##_module_instance;
class FDefaultGameModuleImpl {};
#define IMPLEMENT_PRIMARY_GAME_MODULE(Impl, Name, Text) [[maybe_unused]] static Impl Name##_module_instance;
