#pragma once
#include "IARuntime.h"
#include <REL/Relocation.h>
#include <RE/IDs.h>

namespace IA {
 // RVAs only. OG column from the 1.10.163 implementation at a181892,
 // matched to version-1-10-163-0.bin. As in TPSAimFix, OG player and
 // handle lookup correspond to 303410 and 542603, not generic OG IDs.
 // Keep the OG build independent of Address Library installation.
 struct Shared {
  std::uintptr_t player;
  std::uintptr_t processLists;
  std::uintptr_t ui;
  std::uintptr_t dataHandler;
  std::uintptr_t level;
  std::uintptr_t hostile;
  std::uintptr_t lookupForm;
  std::uintptr_t buildSound;
  std::uintptr_t attachSound;
  std::uintptr_t playSound;
  std::uintptr_t lookupHandle;
  std::uintptr_t refreshValue;
 };
 inline Shared shared{};
 inline Shared resolveShared(const REL::Version& runtime){
  const bool og=runtime==classic;
  return {
   .player=og ? 0x5aa4388 : RE::ID::PlayerCharacter::Singleton.offset(),
   .processLists=og ? 0x58cee98 : RE::ID::ProcessLists::Singleton.offset(),
   .ui=og ? 0x58d0898 : RE::ID::UI::Singleton.offset(),
   .dataHandler=og ? 0x58cf080 : RE::ID::TESDataHandler::Singleton.offset(),
   .level=og ? 0xd79e90 : RE::ID::Actor::GetLevel.offset(),
   .hostile=og ? 0xd91080 : RE::ID::Actor::GetHostileToActor.offset(),
   .lookupForm=og ? 0x152c90 : RE::ID::TESForm::GetFormByNumericID.offset(),
   .buildSound=og ? 0x1aca5d0 : RE::ID::BSAudioManager::GetSoundHandle.offset(),
   .attachSound=og ? 0x1ac8720 : RE::ID::BSSoundHandle::SetObjectToFollow.offset(),
   .playSound=og ? 0x1ac8040 : RE::ID::BSSoundHandle::Play.offset(),
   .lookupHandle=og ? 0xab60 : RE::ID::BSPointerHandle::BSPointerHandleManagerInterface::GetSmartPointer.offset(),
   .refreshValue=og ? 0x5ac7a08 : RE::ID::AITimer::fTimer.offset(),
  };
 }

 // These private functions and branch destinations belong ONLY to the
 // register/stack layout implemented in IA14Hooks.h for Fallout4 1.10.163.
 namespace OG {
  inline constexpr std::uintptr_t singleObserver=0x1027992;
  inline constexpr std::uintptr_t processVtable=0x2d46830;
  inline constexpr std::uintptr_t internString=0x1b41d40;
  inline constexpr std::uintptr_t factionChanges=0x96db0;
  inline constexpr std::uintptr_t rankOverride=0xbd6e0;
  inline constexpr std::uintptr_t directLOS=0x135b6d0;
  inline constexpr std::uintptr_t alerted=0xd73e10;
  inline constexpr std::uintptr_t combatState=0xdfe4e0;
  inline constexpr std::uintptr_t setAlert=0xd73df0;
  inline constexpr std::uintptr_t audioManager=0x1ac9a70;
  inline constexpr std::uintptr_t attenuation=0x1accf10;
  inline constexpr std::uintptr_t detection=0xdaa580;
  inline constexpr std::uintptr_t visible=0xdaa460;
  inline constexpr std::uintptr_t share=0x10278e5;
  inline constexpr std::uintptr_t location=0x100981b;
  inline constexpr std::uintptr_t refresh=0x1027a99;
  inline constexpr std::uintptr_t refreshResume=0x1027aae;
  inline constexpr std::uintptr_t refreshSkip=0x1027b17;
  inline constexpr std::uintptr_t sharedCheck=0xf5f440;
  inline constexpr std::uintptr_t shareResume=0x10278f5;
  inline constexpr std::uintptr_t shareSkip=0x102792c;
  inline constexpr std::uintptr_t locationResume=0x100982f;
  inline constexpr std::uintptr_t locationSkip=0x10099ac;
 }
}
