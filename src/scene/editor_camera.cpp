#include "rhizo/editor_camera.hpp"

#include <algorithm>
#include <cmath>

namespace rhizo {
namespace {
constexpr float kPi = 3.14159265358979323846f;
constexpr float kMinPitch = -1.55334306f;
constexpr float kMaxPitch = 1.55334306f;
constexpr float kMinFov = 0.174532925f;
constexpr float kMaxFov = 1.74532925f;
constexpr float kMinDistance = 0.02f;
constexpr float kMaxDistance = 100000.0f;

bool finite_vec3(Vec3 v) {
  return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z);
}
}  // namespace

float EditorCamera::clamp_distance(float value) {
  return std::clamp(value, kMinDistance, kMaxDistance);
}

bool EditorCamera::set_state(const EditorCameraState& s) {
  if (!finite_vec3(s.target) || !std::isfinite(s.yaw) ||
      !std::isfinite(s.pitch) || !std::isfinite(s.distance) ||
      !std::isfinite(s.vertical_fov) || !std::isfinite(s.near_plane) ||
      !std::isfinite(s.far_plane) || s.distance <= 0.0f ||
      s.near_plane <= 0.0f || s.far_plane <= s.near_plane ||
      s.vertical_fov <= 0.0f || s.vertical_fov >= kPi) {
    return false;
  }
  state_ = s;
  state_.pitch = std::clamp(state_.pitch, kMinPitch, kMaxPitch);
  state_.distance = clamp_distance(state_.distance);
  state_.vertical_fov = std::clamp(state_.vertical_fov, kMinFov, kMaxFov);
  return true;
}

void EditorCamera::reset() {
  state_ = EditorCameraState{};
}

void EditorCamera::orbit(float dx, float dy, float sensitivity) {
  if (!std::isfinite(dx) || !std::isfinite(dy) ||
      !std::isfinite(sensitivity) || sensitivity <= 0.0f) return;
  state_.yaw = std::remainder(state_.yaw - dx * sensitivity, 2.0f * kPi);
  state_.pitch = std::clamp(state_.pitch + dy * sensitivity,
                            kMinPitch, kMaxPitch);
}

void EditorCamera::dolly(float pinch_scale) {
  if (!std::isfinite(pinch_scale) || pinch_scale <= 0.0f) return;
  // Expanding fingers (scale > 1) moves the camera toward the focus point.
  state_.distance = clamp_distance(state_.distance / pinch_scale);
}

void EditorCamera::pan(float dx, float dy, float viewport_height,
                       float sensitivity) {
  if (!std::isfinite(dx) || !std::isfinite(dy) ||
      !std::isfinite(viewport_height) || !std::isfinite(sensitivity) ||
      viewport_height <= 0.0f || sensitivity <= 0.0f) return;

  const Vec3 offset = position() - state_.target;
  const Vec3 forward = normalize(offset * -1.0f);
  const Vec3 right = normalize(cross(forward, {0.0f, 1.0f, 0.0f}));
  const Vec3 up = normalize(cross(right, forward));
  const float world_per_pixel =
      (2.0f * state_.distance * std::tan(state_.vertical_fov * 0.5f)) /
      viewport_height * sensitivity;
  state_.target = state_.target +
      right * (-dx * world_per_pixel) +
      up * (dy * world_per_pixel);
}

void EditorCamera::focus(Vec3 point, float radius) {
  if (!finite_vec3(point) || !std::isfinite(radius)) return;
  state_.target = point;
  state_.distance = clamp_distance(std::max(0.1f, std::max(radius, 0.01f) * 3.5f));
}

Vec3 EditorCamera::position() const {
  const float cp = std::cos(state_.pitch);
  const Vec3 direction{
      std::sin(state_.yaw) * cp,
      std::sin(state_.pitch),
      std::cos(state_.yaw) * cp};
  return state_.target + direction * state_.distance;
}

Mat4 EditorCamera::view_projection(float aspect) const {
  const float safe_aspect = std::isfinite(aspect) && aspect > 0.0f
      ? aspect : 1.0f;
  const Vec3 eye = position();
  const Mat4 view = look_at(eye, state_.target, {0.0f, 1.0f, 0.0f});
  const Mat4 projection = perspective(state_.vertical_fov, safe_aspect,
                                      state_.near_plane, state_.far_plane);
  return multiply(projection, view);
}

}  // namespace rhizo
