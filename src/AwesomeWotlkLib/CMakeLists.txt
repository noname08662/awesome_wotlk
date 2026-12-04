project( AwesomeWotlkLib )

file(GLOB_RECURSE HEADERS "${CMAKE_SOURCE_DIR}/include/*.h")

add_library(
	${PROJECT_NAME} SHARED
		${HEADERS}
		"Entry.cpp"

		"Camera.h" "Camera.cpp"
		"CameraActionCam.h"
		"CameraActionCamCollision.h"
		"CameraActionCamCommand.h"
		"CameraActionCamMath.h"
		"CameraActionCamPitch.h"
		"CameraActionCamSmoothing.h"
		"CameraActionCamTarget.h"
		"CameraActionCamZoom.h"
		"CameraCollision.cpp"
		"CameraIndirect.h" "CameraIndirect.cpp"
		"CameraPitch.cpp"
		"CameraPort.h"
		"CameraSettings.h"
		"CameraSmoothing.cpp"
		"CameraTarget.cpp"
		"CameraZoom.cpp"
		"BugFixes.h" "BugFixes.cpp"
        "BugFixesShaders.h"
        "D3D.h" "D3D.cpp"
        "Extensions.h" "Extensions.cpp"
        "CommandLine.h" "CommandLine.cpp"
        "Inventory.h" "Inventory.cpp"
        "Item.h" "Item.cpp"
        "LuaSwap.h" "LuaSwap.cpp"
        "Spell.h" "Spell.cpp"
        "Misc.h" "Misc.cpp"
        "MiscCaptureFrame.h"
        "MiscCaptureFrameLua.h"
        "MiscGroundTargetClamp.h"
        "MiscInteraction.h"
        "MiscPvpTargetSelection.h"
        "MiscProjectedLayers.h"
        "MSDF.h" "MSDF.cpp"
        "MSDFCache.h" "MSDFCache.cpp"
        "MSDFFaceSweep.h" "MSDFFaceSweep.cpp"
        "MSDFFont.h" "MSDFFont.cpp"
        "MSDFManager.h" "MSDFManager.cpp"
        "MSDFPregen.h" "MSDFPregen.cpp"
        "MSDFShaders.h"
        "MSDFUtils.h"
        "MSDFValidator.h"
        "NamePlates.h" "NamePlates.cpp"
        "NamePlateSettings.h"
        "NamePlateEntry.h" "NamePlateEntry.cpp"
        "NamePlateManager.h" "NamePlateManager.cpp"
        "UnitAPI.h" "UnitAPI.cpp"
        "VoiceChat.h" "VoiceChat.cpp"
        "WorldCull.h" "WorldCull.cpp"
        "WorldCullCore.h"
        "WorldCullX87.h"
        "WorldCullViews.cpp")

target_include_directories(
    ${PROJECT_NAME} PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(
    ${PROJECT_NAME} PRIVATE
        AwesomeWotLK_Common
        luajit

        ole32
        oleaut32
        uuid
        sapi
)

target_compile_definitions(
    ${PROJECT_NAME} PRIVATE
        APP_NAME="${PROJECT_NAME}"
)
