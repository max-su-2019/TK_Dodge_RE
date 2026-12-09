#pragma once

namespace Hooks
{
	void install();

	class SprintHandlerHook
	{
	public:
		static void Hook()
		{
			REL::Relocation<std::uintptr_t> SprintHandlerVtbl{ RE::VTABLE_SprintHandler[0] };  // 166F1D8
			std::size_t idx = 0x4;
#ifdef TKDODGE_NG_BUILD
			// Skyrim 1.7.99+ added ProcessMotionGesture/ProcessSixaxis to PlayerInputHandler before ProcessButton.
			if (REL::Module::IsAtLeast(SKSE::RUNTIME_SSE_1_7_99)) {
				idx += RE::PlayerInputHandler::kAE1799AddedVFuncCount;
			}
#endif
			_ProcessButton = SprintHandlerVtbl.write_vfunc(idx, ProcessButton);
		}

	private:
		static void ProcessButton(RE::SprintHandler* a_this, RE::ButtonEvent* a_event, RE::PlayerControlsData* a_data);

		static inline REL::Relocation<decltype(ProcessButton)> _ProcessButton;
	};

}
