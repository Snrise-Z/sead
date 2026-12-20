project(sead CXX ASM)

# see https://github.com/open-ead/nnheaders/blob/master/MIGRATE.md#phase-2-compatibility-gate-of-open-ead-libraries-sead-and-nintendosdk-nex
option(SEAD_USE_OLD_NNHEADERS_REPO "Migration setting for the nnsdk and nnware repo split" ON)

option(SEAD_DEBUG "Enable debug assertions and warnings" OFF)
set(SEAD_PLATFORM "nin" CACHE STRING "Target platform (default: nin)")
set_property(
  CACHE SEAD_PLATFORM
  PROPERTY STRINGS "nin"
)

add_library(sead OBJECT
  include/audio/seadAudioDrcVsCtrlCafe.h
  include/audio/seadAudioFsSoundArchiveCafe.h
  include/audio/seadAudioGlobal.h
  include/audio/seadAudioMgr.h
  include/audio/seadAudioMemorySoundArchiveCafe.h
  include/audio/seadAudioPlayer.h
  include/audio/seadAudioPlayerCafe.h
  include/audio/seadAudioResourceLoader.h
  include/audio/seadAudioResetter.h
  include/audio/seadAudioResetterCafe.h
  include/audio/seadAudioSettingParameter.h
  include/audio/seadAudioSoundArchiveBaseCafe.h
  include/audio/seadAudioSoundDataMgrCafe.h
  include/audio/seadAudioSoundHeapCafe.h
  include/audio/seadAudioSubsetBase.h
  include/audio/seadAudioTask.h
  include/audio/seadAudioSystem.h
  include/audio/seadAudioSystemCafe.h
  modules/src/audio/seadAudioDrcVsCtrlCafe.cpp
  modules/src/audio/seadAudioFsSoundArchiveCafe.cpp
  modules/src/audio/seadAudioMemorySoundArchiveCafe.cpp
  modules/src/audio/seadAudioMgr.cpp
  modules/src/audio/seadAudioPlayer.cpp
  modules/src/audio/seadAudioResetter.cpp
  modules/src/audio/seadAudioResetterCafe.cpp
  modules/src/audio/seadAudioSettingParameter.cpp
  modules/src/audio/seadAudioSoundArchiveBaseCafe.cpp
  modules/src/audio/seadAudioSoundDataMgrCafe.cpp
  modules/src/audio/seadAudioSoundHeapCafe.cpp
  modules/src/audio/seadAudioSystemCafe.cpp
  modules/src/audio/seadAudioTaskThreadCafe.cpp

  include/basis/seadNew.h
  include/basis/seadRawPrint.h
  include/basis/seadTypes.h
  modules/src/basis/seadNew.cpp

  include/codec/seadBase64.h
  include/codec/seadHashCRC16.h
  include/codec/seadHashCRC32.h
  modules/src/codec/seadBase64.cpp
  modules/src/codec/seadHashCRC16.cpp
  modules/src/codec/seadHashCRC32.cpp

  include/container/seadBuffer.h
  include/container/seadFreeList.h
  include/container/seadListImpl.h
  include/container/seadObjArray.h
  include/container/seadObjList.h
  include/container/seadOffsetList.h
  include/container/seadOrderedSet.h
  include/container/seadPtrArray.h
  include/container/seadRingBuffer.h
  include/container/seadSafeArray.h
  include/container/seadStrTreeMap.h
  include/container/seadTList.h
  include/container/seadTreeMap.h
  include/container/seadTreeNode.h
  modules/src/container/seadBuffer.cpp
  modules/src/container/seadListImpl.cpp
  modules/src/container/seadPtrArray.cpp
  modules/src/container/seadSafeArray.cpp
  modules/src/container/seadStrTreeMap.cpp
  modules/src/container/seadTreeMap.cpp
  modules/src/container/seadTreeNode.cpp

  include/controller/seadAccelerometerAddon.h
  include/controller/seadControlDevice.h
  include/controller/seadController.h
  include/controller/seadControllerAddon.h
  include/controller/seadControllerBase.h
  include/controller/seadControllerDefine.h
  include/controller/seadControllerMgr.h
  include/controller/seadControllerWrapper.h
  include/controller/seadControllerWrapperBase.h
  include/controller/seadMaskControllerWrapper.h
  include/controller/seadPatternRumbleAddon.h
  modules/src/controller/seadController.cpp
  modules/src/controller/seadControllerBase.cpp
  modules/src/controller/seadControllerMgr.cpp
  modules/src/controller/seadControllerWrapper.cpp
  modules/src/controller/seadControllerWrapperBase.cpp
  modules/src/controller/seadMaskControllerWrapper.cpp
  modules/src/controller/seadPatternRumbleAddon.cpp

  include/debug/seadDebugMenu.h
  include/debug/seadDebugMenuPageBase.h
  include/debug/seadDebugMenuSkinBase.h
  include/debug/seadDebugMenuSkinDefault.h
  include/debug/seadSeadMenuMgr.h
  modules/src/debug/seadDebugMenu.cpp
  modules/src/debug/seadDebugMenuPageBase.cpp
  modules/src/debug/seadDebugMenuSkinDefault.cpp
  modules/src/debug/seadSeadMenuMgr.cpp

  include/devenv/seadAssertConfig.h
  include/devenv/seadEnvUtil.h
  include/devenv/seadExceptionHandler.h
  include/devenv/seadGameConfig.h
  include/devenv/seadPerformanceMgrNx.h
  include/devenv/seadPrintConfig.h
  include/devenv/seadRegionLanguageMgr.h
  include/devenv/seadStackSymbolResolver.h
  include/devenv/seadStackTrace.h
  modules/src/devenv/seadAssertConfig.cpp
  modules/src/devenv/seadEnvUtil.cpp
  modules/src/devenv/seadFontMgr.cpp
  modules/src/devenv/seadGameConfig.cpp
  modules/src/devenv/seadPerformanceMgrNx.cpp
  modules/src/devenv/seadPrintConfig.cpp
  modules/src/devenv/seadRegionLanguageMgr.cpp
  modules/src/devenv/seadStackTrace.cpp

  include/filedevice/seadArchiveFileDevice.h
  include/filedevice/seadFileDevice.h
  include/filedevice/seadFileDeviceMgr.h
  include/filedevice/seadMainFileDevice.h
  include/filedevice/seadPath.h
  include/filedevice/seadPathPrefixFileDevice.h
  modules/src/filedevice/seadArchiveFileDevice.cpp
  modules/src/filedevice/seadFileDevice.cpp
  modules/src/filedevice/seadFileDeviceMgr.cpp
  modules/src/filedevice/seadMainFileDevice.cpp
  modules/src/filedevice/seadPath.cpp
  modules/src/filedevice/seadPathPrefixFileDevice.cpp

  include/framework/nx/seadGameFrameworkNx.h
  include/framework/seadCalculateTask.h
  include/framework/seadFaderTaskBase.h
  include/framework/seadFramework.h
  include/framework/seadHeapPolicies.h
  include/framework/seadGameFramework.h
  include/framework/seadInfLoopChecker.h
  include/framework/seadMethodTree.h
  include/framework/seadMethodTreeMgr.h
  include/framework/seadNullFaderTask.h
  include/framework/seadProcessMeter.h
  include/framework/seadProcessMeterBar.h
  include/framework/seadSingleScreenMethodTreeMgr.h
  include/framework/seadTask.h
  include/framework/seadTaskBase.h
  include/framework/seadTaskEvent.h
  include/framework/seadTaskID.h
  include/framework/seadTaskMgr.h
  include/framework/seadTaskParameter.h
  modules/src/framework/seadCalculateTask.cpp
  modules/src/framework/seadFaderTaskBase.cpp
  modules/src/framework/seadFramework.cpp
  modules/src/framework/seadGameFramework.cpp
  modules/src/framework/seadMethodTree.cpp
  modules/src/framework/seadMethodTreeMgr.cpp
  modules/src/framework/seadNullFaderTask.cpp
  modules/src/framework/seadProcessMeter.cpp
  modules/src/framework/seadProcessMeterBar.cpp
  modules/src/framework/seadSingleScreenMethodTreeMgr.cpp
  modules/src/framework/seadTask.cpp
  modules/src/framework/seadTaskBase.cpp
  modules/src/framework/seadTaskMgr.cpp

  include/gfx/nin/seadDisplayBufferNvn.h
  include/gfx/nin/seadFrameBufferNvn.h
  include/gfx/nin/seadGraphicsNvn.h
  include/gfx/nvn/seadDebugFontFragmentUniformBlock.h
  include/gfx/nvn/seadDebugFontMgrNvn.h
  include/gfx/nvn/seadDebugFontVertexUniformBlock.h
  include/gfx/nvn/seadPrimitiveDrawMgrNvn.h
  include/gfx/seadCamera.h
  include/gfx/seadColor.h
  include/gfx/seadDrawContext.h
  include/gfx/seadDrawLockContext.h
  include/gfx/seadDisplayBuffer.h
  include/gfx/seadFrameBuffer.h
  include/gfx/seadGraphics.h
  include/gfx/seadGraphicsContext.h
  include/gfx/seadPrimitiveDrawMgrBase.h
  include/gfx/seadPrimitiveDrawUtil.h
  include/gfx/seadPrimitiveRenderer.h
  include/gfx/seadPrimitiveRendererUtil.h
  include/gfx/seadProjection.h
  include/gfx/seadTextWriter.h
  include/gfx/seadTexture.h
  include/gfx/seadViewport.h
  modules/src/gfx/nin/seadFrameBufferNvn.cpp
  modules/src/gfx/nin/seadGraphicsNvn.cpp
  modules/src/gfx/nvn/seadDebugFontMgrNvn.cpp
  modules/src/gfx/nvn/seadGraphicsContext.cpp
  modules/src/gfx/nvn/seadPrimitiveDrawMgrNvn.cpp
  modules/src/gfx/seadCamera.cpp
  modules/src/gfx/seadColor.cpp
  modules/src/gfx/seadDrawLockContext.cpp
  modules/src/gfx/seadFrameBuffer.cpp
  modules/src/gfx/seadGraphics.cpp
  modules/src/gfx/seadPrimitiveDrawer.cpp
  modules/src/gfx/seadPrimitiveRenderer.cpp
  # modules/src/gfx/seadPrimitiveRendererUtil.cpp
  modules/src/gfx/seadProjection.cpp
  modules/src/gfx/seadTextWriter.cpp
  modules/src/gfx/seadViewport.cpp

  include/heap/seadArena.h
  include/heap/seadDisposer.h
  include/heap/seadExpHeap.h
  include/heap/seadFrameHeap.h
  include/heap/seadHeap.h
  include/heap/seadHeapMgr.h
  include/heap/seadMemBlock.h
  include/heap/seadSeparateHeap.h
  include/heap/seadUnitHeap.h
  modules/src/heap/seadArena.cpp
  modules/src/heap/seadDisposer.cpp
  modules/src/heap/seadExpHeap.cpp
  modules/src/heap/seadFrameHeap.cpp
  modules/src/heap/seadHeap.cpp
  modules/src/heap/seadHeapMgr.cpp
  modules/src/heap/seadSeparateHeap.cpp
  modules/src/heap/seadUnitHeap.cpp

  include/math/seadBoundBox.h
  include/math/seadBoundBox.hpp
  include/math/seadMathBase.h
  include/math/seadMathCalcCommon.h
  include/math/seadMathCalcCommon.hpp
  include/math/seadMathNumbers.h
  include/math/seadMathPolicies.h
  include/math/seadMatrix.h
  include/math/seadMatrix.hpp
  include/math/seadMatrixCalcCommon.h
  include/math/seadMatrixCalcCommon.hpp
  include/math/seadPlane3.h
  include/math/seadQuat.h
  include/math/seadQuat.hpp
  include/math/seadQuatCalcCommon.h
  include/math/seadQuatCalcCommon.hpp
  include/math/seadRay.h
  include/math/seadSphere.h
  include/math/seadVector.h
  include/math/seadVector.hpp
  include/math/seadVectorCalcCommon.h
  include/math/seadVectorCalcCommon.hpp
  include/math/seadVectorFwd.h
  modules/src/math/seadBoundBox.cpp
  modules/src/math/seadMathCalcCommon.cpp
  modules/src/math/seadMatrix.cpp
  modules/src/math/seadMatrixCalcCommon.cpp
  modules/src/math/seadQuat.cpp
  modules/src/math/seadVector.cpp

  include/mc/seadCoreInfo.h
  include/mc/seadJob.h
  include/mc/seadJobQueue.h
  include/mc/seadWorker.h
  include/mc/seadWorkerMgr.h
  modules/src/mc/seadCoreInfo.cpp
  modules/src/mc/seadJob.cpp
  modules/src/mc/seadJobQueue.cpp
  modules/src/mc/seadWorker.cpp
  modules/src/mc/seadWorkerMgr.cpp

  include/prim/seadBitFlag.h
  include/prim/seadBitUtil.h
  include/prim/seadContainerIterator.h
  include/prim/seadDelegate.h
  include/prim/seadDelegateDefaultValue.h
  include/prim/seadDelegateEventSlot.h
  include/prim/seadEndian.h
  include/prim/seadEnum.h
  include/prim/seadFormatPrint.h
  include/prim/seadLongBitFlag.h
  include/prim/seadMemUtil.h
  include/prim/seadMessageSetBase.h
  include/prim/seadNamable.h
  include/prim/seadPtrUtil.h
  include/prim/seadRuntimeTypeInfo.h
  include/prim/seadSafeString.h
  include/prim/seadSafeString.hpp
  include/prim/seadScopedLock.h
  include/prim/seadScopeGuard.h
  include/prim/seadSizedEnum.h
  include/prim/seadStorageFor.h
  include/prim/seadStringBuilder.h
  include/prim/seadStringUtil.h
  include/prim/seadTypedBitFlag.h
  include/prim/seadTypedLongBitFlag.h
  include/prim/seadXmlDocument.h
  include/prim/seadXmlElement.h
  include/prim/seadXmlUtil.h
  modules/src/prim/seadBitFlag.cpp
  modules/src/prim/seadDelegate.cpp
  modules/src/prim/seadEndian.cpp
  modules/src/prim/seadEnum.cpp
  modules/src/prim/seadFormatPrint.cpp
  modules/src/prim/seadLongBitFlag.cpp
  modules/src/prim/seadMemUtil.cpp
  modules/src/prim/seadMessageSetBase.cpp
  modules/src/prim/seadSafeString.cpp
  modules/src/prim/seadSafeStringFormat.cpp
  modules/src/prim/seadSafeStringInst.cpp
  modules/src/prim/seadStringBuilder.cpp
  modules/src/prim/seadStringUtil.cpp
  modules/src/prim/seadXmlDocument.cpp
  modules/src/prim/seadXmlElement.cpp
  modules/src/prim/seadXmlUtil.cpp

  include/ptcl/seadEmitterSet.h
  include/ptcl/seadIPtclModelEnumerator.h
  include/ptcl/seadPtclConfig.h
  include/ptcl/seadPtclEditorInterface.h
  include/ptcl/seadPtclHeap.h
  include/ptcl/seadPtclSystem.h
  include/ptcl/seadPtclWorldScale.h
  modules/src/ptcl/seadIPtclModelEnumerator.cpp
  modules/src/ptcl/seadPtclEditorInterface.cpp
  modules/src/ptcl/seadPtclHeap.cpp
  modules/src/ptcl/seadPtclSystem.cpp
  modules/src/ptcl/seadPtclWorldScale.cpp

  include/random/seadGlobalRandom.h
  include/random/seadRandom.h
  modules/src/random/seadGlobalRandom.cpp
  modules/src/random/seadRandom.cpp

  include/resource/seadArchiveRes.h
  include/resource/seadDecompressor.h
  include/resource/seadParallelSZSDecompressor.h
  include/resource/seadResource.h
  include/resource/seadResourceMgr.h
  include/resource/seadSharcArchiveRes.h
  include/resource/seadSZSDecompressor.h
  modules/src/resource/seadArchiveRes.cpp
  modules/src/resource/seadParallelSZSDecompressor.cpp
  modules/src/resource/seadResource.cpp
  modules/src/resource/seadResourceMgr.cpp
  modules/src/resource/seadSharcArchiveRes.cpp
  modules/src/resource/seadSZSDecompressor.cpp

  include/stream/seadBufferStream.h
  include/stream/seadFileDeviceStream.h
  include/stream/seadRamStream.h
  include/stream/seadStream.h
  include/stream/seadStreamFormat.h
  include/stream/seadStreamSrc.h
  modules/src/stream/seadBufferStream.cpp
  modules/src/stream/seadFileDeviceStream.cpp
  modules/src/stream/seadRamStream.cpp
  modules/src/stream/seadStream.cpp
  modules/src/stream/seadStreamFormat.cpp

  include/thread/seadAsyncPatternRumbleThread.h
  include/thread/seadAtomic.h
  include/thread/seadCriticalSection.h
  include/thread/seadDelegateThread.h
  include/thread/seadEvent.h
  include/thread/seadMessageQueue.h
  include/thread/seadMutex.h
  include/thread/seadReadWriteLock.h
  include/thread/seadSemaphore.h
  include/thread/seadSpinLock.h
  include/thread/seadThread.h
  include/thread/seadThreadLocalStorage.h
  include/thread/seadThreadUtil.h
  modules/src/thread/seadAsyncPatternRumbleThread.cpp
  modules/src/thread/seadDelegateThread.cpp
  modules/src/thread/seadReadWriteLock.cpp
  modules/src/thread/seadSpinLock.cpp
  modules/src/thread/seadThread.cpp
  modules/src/thread/seadThreadUtil.cpp

  include/time/seadCalendarSpan.h
  include/time/seadCalendarTime.h
  include/time/seadDateSpan.h
  include/time/seadDateTime.h
  include/time/seadDateUtil.h
  include/time/seadTickSpan.h
  include/time/seadTickTime.h
  modules/src/time/seadCalendarTime.cpp
  modules/src/time/seadDateSpan.cpp
  modules/src/time/seadDateTime.cpp
  modules/src/time/seadDateTimeUtc.cpp
  modules/src/time/seadDateUtil.cpp
  modules/src/time/seadTickSpan.cpp
)

target_sources(sead PRIVATE
  include/hostio/seadHostIOContext.h
  include/hostio/seadHostIOCurve.h
  modules/src/hostio/seadHostIOCurve.cpp
  modules/src/hostio/seadHostIOMgr.cpp
)

# The game-tree physics constraint wrappers are declared in sead because game tasks report them as
# library gaps; this header mirrors src/KingSystem/Physics/Constraint.
target_sources(sead PRIVATE
  include/KingSystem/Physics/Constraint/physHingeCs.h
)

# The Priest Boss AI tree variable is declared in sead because game tasks report its entry-actor
# helpers as library gaps; the header gathers the declarations that are split between
# src/Game/Actor/actPriestBossMetaAIUnit.h and src/Game/Actor/System/actPriestBossMetaAIUnit.h.
target_sources(sead PRIVATE
  include/uking/act/actPriestBossMetaAIUnit.h
)

# The grass-height actor utility is declared in sead because game tasks report it as a library gap;
# the header mirrors src/Game/Actor/actActorUtil.h.
target_sources(sead PRIVATE
  include/uking/act/actActorUtil.h
)
if(SEAD_DEBUG)
  target_sources(sead PRIVATE
    include/hostio/seadHostIOEventListener.h
    include/hostio/seadHostIOMgr.h
    include/hostio/seadHostIONode.h
    include/hostio/seadHostIOReflexible.h
    include/hostio/seadHostIOThreadLock.h
    modules/src/hostio/seadHostIOEventListener.cpp
    modules/src/hostio/seadHostIONode.cpp
    modules/src/hostio/seadHostIOReflexible.cpp
    modules/src/hostio/seadHostIOThreadLock.cpp
  )
endif()

if(SEAD_PLATFORM STREQUAL "nin")
  if(SEAD_USE_OLD_NNHEADERS_REPO)
    target_link_libraries(sead PUBLIC NintendoSDK)
    target_compile_definitions(sead PUBLIC SEAD_USE_OLD_NNHEADERS_REPO)
  else()
    message(STATUS "Using new nnsdk repo! Please see https://github.com/open-ead/nnheaders/blob/master/MIGRATE.md")
      message(STATUS "If you do not wish to migrate at this time, put `set(SEAD_USE_OLD_NNHEADERS_REPO ON CACHE BOOL \"Disable nnsdk migration\") in your CMakeLists.txt, or pass -DSEAD_USE_OLD_NNHEADERS_REPO=ON to cmake command")
    if(NOT TARGET nnSdk)
      message(FATAL_ERROR "Cannot find NintendoSDK. You need to add open-ead/nnsdk to your project, and put `add_subdirectory(path/to/nnsdk)` somewhere in your CMakeLists.txt")
    endif()
    target_link_libraries(sead PUBLIC nnSdk nn_gfx nn_vfx)
  endif()

  target_sources(sead PRIVATE
    include/controller/nin/seadNinJoyNpadDevice.h
    modules/src/controller/nin/seadNinJoyNpadDevice.cpp

    include/filedevice/nin/seadNinAocFileDeviceNin.h
    include/filedevice/nin/seadNinContentFileDeviceNin.h
    include/filedevice/nin/seadNinFileDeviceBaseNin.h
    include/filedevice/nin/seadNinHostIOFileDevice.h
    include/filedevice/nin/seadNinSaveFileDeviceNin.h
    include/filedevice/nin/seadNinSDFileDeviceNin.h
    modules/src/filedevice/nin/seadNinAocFileDeviceNin.cpp
    modules/src/filedevice/nin/seadNinContentFileDeviceNin.cpp
    modules/src/filedevice/nin/seadNinFileDeviceBaseNin.cpp
    modules/src/filedevice/nin/seadNinHostIOFileDevice.cpp
    modules/src/filedevice/nin/seadNinSaveFileDeviceNin.cpp
    modules/src/filedevice/nin/seadNinSDFileDeviceNin.cpp

    include/thread/nin/seadThreadLocalStorageNin.hpp
    modules/src/prim/nin/seadMemUtilNin.cpp
    modules/src/thread/nin/seadCriticalSectionNin.cpp
    modules/src/thread/nin/seadEventNin.cpp
    modules/src/thread/nin/seadMessageQueueNin.cpp
    modules/src/thread/nin/seadMutexNin.cpp
    modules/src/thread/nin/seadSemaphoreNin.cpp
    modules/src/thread/nin/seadThreadNin.cpp
  )
endif()

target_compile_options(sead PRIVATE -fno-exceptions)
target_compile_options(sead PRIVATE -fno-strict-aliasing)
target_compile_options(sead PRIVATE -Wall -Wextra -Wdeprecated)
target_compile_options(sead PRIVATE -Wno-invalid-offsetof)
target_include_directories(sead PUBLIC include/)
# The Cafe audio classes sit on top of the nn::atk sound library, whose headers live in the
# in-tree aal library.
target_include_directories(sead PUBLIC ${CMAKE_SOURCE_DIR}/lib/aal/include)
# The Cafe audio system also uses nn::atk classes (the sound system and its effect commands) that
# the nnware library declares.
target_include_directories(sead PRIVATE ${CMAKE_SOURCE_DIR}/lib/nnware/lib/atk/include)
target_include_directories(sead PRIVATE ../../src)
target_include_directories(sead PRIVATE ${CMAKE_SOURCE_DIR}/lib/aal/include)
target_include_directories(sead PRIVATE ${CMAKE_SOURCE_DIR}/lib/agl/include)
target_include_directories(sead PRIVATE ${CMAKE_SOURCE_DIR}/lib/gsys/include)
target_include_directories(sead PRIVATE ${CMAKE_SOURCE_DIR}/lib/xlink2/include)
target_include_directories(sead PRIVATE ${CMAKE_SOURCE_DIR}/lib/nnsdk/lib/gfx/src)

# The original applies more loop unrolling to the large SafeArray constructor emitted in
# seadSafeArray.cpp; the extra unroll count reproduces that code shape more closely (clang-only flag).
if(CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
  set_source_files_properties(modules/src/container/seadSafeArray.cpp
    PROPERTIES COMPILE_FLAGS "-mllvm -unroll-count=40")
endif()

if(SEAD_DEBUG)
  target_compile_definitions(sead PUBLIC SEAD_DEBUG=1)
endif()
