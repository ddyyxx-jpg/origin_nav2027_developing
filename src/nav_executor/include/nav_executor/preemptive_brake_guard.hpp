#pragma once

#include <chrono>

namespace nav_executor
{
// 预安全制动只看门狗：事件持续时租约续期，长时间冲突由最大持有时间兜底，
// 事件消失超过租约后自动解除，避免永久挂旧路径。
class PreemptiveBrakeGuard
{
public:
  using Clock = std::chrono::steady_clock;
  enum class TickState {INACTIVE, ACTIVE, RELEASED, HOLD_EXCEEDED};

  explicit PreemptiveBrakeGuard(double max_hold_s = 2.0, double lease_s = 0.5)
  : max_hold_s_(max_hold_s > 0.0 ? max_hold_s : 2.0),
    lease_s_(lease_s > 0.0 ? lease_s : 0.5) {}

  bool active() const {return active_;}
  double maxHoldSeconds() const {return max_hold_s_;}
  double leaseSeconds() const {return lease_s_;}

  void activate(Clock::time_point now)
  {
    active_ = true;
    started_ = now;
    last_request_ = now;
  }

  // 事件持续触发时刷新租约；最大持有时间不因刷新而延长。
  bool refresh(Clock::time_point now)
  {
    if (!active_) {return false;}
    if (now - started_ > std::chrono::duration<double>(max_hold_s_)) {
      clear();
      return false;
    }
    last_request_ = now;
    return true;
  }

  // 每个控制周期调用，返回当前应保持、解除还是因超时失败。
  TickState tick(Clock::time_point now)
  {
    if (!active_) {return TickState::INACTIVE;}
    if (now - started_ > std::chrono::duration<double>(max_hold_s_)) {
      clear();
      return TickState::HOLD_EXCEEDED;
    }
    if (now - last_request_ > std::chrono::duration<double>(lease_s_)) {
      clear();
      return TickState::RELEASED;
    }
    return TickState::ACTIVE;
  }

  void clear()
  {
    active_ = false;
    started_ = {};
    last_request_ = {};
  }

private:
  bool active_{false};
  double max_hold_s_;
  double lease_s_;
  Clock::time_point started_{};
  Clock::time_point last_request_{};
};
} // namespace nav_executor
