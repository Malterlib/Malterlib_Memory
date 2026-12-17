// Copyright © Unbroken AB
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#pragma once

namespace NMib::NMemory
{
#if defined(DPlatformFamily_macOS) && defined(DMibConfig_OverrideSystemMalloc) && defined(DMibConfig_MemoryManager_UseMalterlib)
	void fg_ReturnMainHeapCheckout();
#endif

	template <typename t_CParams>
	struct TCMemoryManagerNumaArenaBackgroundCleanup
	{
		TCMemoryManagerNumaArenaBackgroundCleanup(TCMemoryManagerNumaArena<t_CParams> *_pNumaArena);
		~TCMemoryManagerNumaArenaBackgroundCleanup();

		void f_OnNeedCleanup();

		static int64 fs_GetTimestamp();

		bool f_IsWaiting();

		void f_StopThread();
		void f_CanStartThreads();

		void f_PrepareFork();
		void f_ForkedChild();
		void f_ForkedParent();
		void f_ForceStartThread();

		void f_Lock();
		void f_Unlock();

	private:
		void fp_StartupThread();

		TCMemoryManager<t_CParams> *mp_pMemoryManager;
		TCMemoryManagerNumaArena<t_CParams> *mp_pNumaArena;
		align_cacheline NAtomic::TCAtomic<uint32> mp_bStarted;
		align_cacheline NAtomic::TCAtomic<uint32> mp_bWaiting;
		NMib::NThread::CLowLevelLock mp_GarbageCollectLock;
		NThread::CEvent mp_FirstGarbageCollected;

		NStorage::TCUniquePointer<NThread::CThreadObjectNonTracked, NMemory::CAllocator_NonTrackedHeap> mp_pThread;
	};
}
