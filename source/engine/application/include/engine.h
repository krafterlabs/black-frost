#pragma once

// clang-format off

// The game interface, its input actions and the frame loop
#include <application/application.h>
#include <application/commands.h>
#include <application/debugReport.h>
#include <application/editorWindow.h>
#include <application/game.h>
#include <application/hud.h>
#include <application/inputActions.h>
#include <application/modelLibrary.h>

// World and drawing
#include <renderer/renderer.h>
#include <world/world.h>

// Audio and packed assets
#include <assets/assetPack.h>
#include <assets/packFormat.h>
#include <audio/audio.h>

// Window and input
#include <platform/childProcess.h>
#include <platform/input.h>
#include <platform/process.h>
#include <platform/programFolder.h>
#include <platform/window.h>

// Math
#include <math/types/transform.h>
#include <math/types/types.h>

// Settings, logging, checks and number types
#include <base/assertMacros.h>
#include <base/buildConfig.h>
#include <base/config/config.h>
#include <base/config/engineSettings.h>
#include <base/diagnostics/log.h>
#include <base/diagnostics/logMacros.h>
#include <base/types.h>

// clang-format on
