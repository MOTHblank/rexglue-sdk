#pragma once
/**
 ******************************************************************************
 * Xenia : Xbox 360 Emulator Research Project                                 *
 ******************************************************************************
 * Copyright 2013 Ben Vanik. All rights reserved.                             *
 * Released under the BSD license - see LICENSE in the root for more details. *
 ******************************************************************************
 *
 * @modified    Tom Clay, 2026 - Adapted for ReXGlue runtime
 */

#include <memory>
#include <mutex>
#include <unordered_map>
#include <vector>

#include <rex/input/device_assignment.h>
#include <rex/input/input.h>
#include <rex/input/input_driver.h>
#include <rex/input/state_merge.h>
#include <rex/system/interfaces/input.h>

namespace rex::ui {
class Window;
}

namespace rex::input {

class InputSystem : public system::IInputSystem {
 public:
  explicit InputSystem(rex::ui::Window* window);
  ~InputSystem() override;

  rex::ui::Window* window() const { return window_; }

  X_STATUS Setup() override;
  void Shutdown() override;

  void AddDriver(std::unique_ptr<InputDriver> driver);
  void AttachWindow(rex::ui::Window* window);
  void SetActiveCallback(std::function<bool()> callback);

  /// Replaces any previous assignment. Call before the guest starts polling.
  void SetDeviceAssignment(std::unique_ptr<DeviceAssignment> assignment);

  X_RESULT GetCapabilities(uint32_t user_index, uint32_t flags, X_INPUT_CAPABILITIES* out_caps);
  X_RESULT GetState(uint32_t user_index, X_INPUT_STATE* out_state);
  X_RESULT SetState(uint32_t user_index, X_INPUT_VIBRATION* vibration);
  X_RESULT GetKeystroke(uint32_t user_index, uint32_t flags, X_INPUT_KEYSTROKE* out_keystroke);

 private:
  /// Re-enumerates every driver and notifies the assignment when the set
  /// changed.
  void RefreshDevices();
  InputDriver* DriverForDevice(DeviceId id);
  const DeviceInfo* DeviceInfoFor(DeviceId id) const;

  rex::ui::Window* window_ = nullptr;

  std::vector<std::unique_ptr<InputDriver>> drivers_;

  std::unique_ptr<DeviceAssignment> assignment_;
  ActiveDeviceTracker active_devices_;

  // Previous physical/synthetic pad snapshots used only for last-used prompt
  // ownership. Keep these on the InputSystem instance so disconnect/reconnect
  // and runtime recreation cannot inherit stale button/stick state.
  std::unordered_map<uint64_t, X_INPUT_GAMEPAD> prompt_previous_states_;

  // Ordered by ordinal. Ordinals are never recycled, so unplugging pad one
  // does not renumber pad two.
  std::vector<DeviceInfo> devices_;
  std::vector<InputDriver*> device_owners_;

  // Xam input entries execute on whatever guest thread made the call, and
  // several guest threads can enter RefreshDevices concurrently. Recursive
  // because the locked public methods re-enter through RefreshDevices.
  mutable std::recursive_mutex mutex_;
};

// Poll the same merged host devices as XamInputGetState without entering
// guest code. The caller must keep the InputSystem alive for the call.
// The output is cleared on failure. Stable C ABI for title DLL imports.
extern "C" bool rex_poll_host_pad(InputSystem* system, uint32_t user_index,
                                   X_INPUT_STATE* out_state);

// Optional same-poll provenance for a title's user-0 XInput wrapper.
// Plain fixed-width fields form a stable DLL ABI (no guest-endian wrappers).
struct MnkPollSample {
  uint32_t valid = 0;
  uint32_t keyboard_present = 0;
  uint32_t keyboard_buttons = 0;
  uint32_t other_active = 0;
  int32_t other_lx = 0, other_ly = 0, other_rx = 0, other_ry = 0;
};
static_assert(sizeof(MnkPollSample) == 32);
// Install a caller-owned destination on this calling thread only, returning
// the previous destination. Restore it immediately after the guest poll.
// The SDK never retains the pointer beyond the scoped call, and other threads
// (including host camera polls) do not participate.
extern "C" MnkPollSample* rex_set_mnk_poll_sample(MnkPollSample* sample);

/// Create a default InputSystem with SDL + NOP drivers.
/// In tool mode, only the NOP driver is added.
std::unique_ptr<InputSystem> CreateDefaultInputSystem(bool tool_mode);

}  // namespace rex::input
