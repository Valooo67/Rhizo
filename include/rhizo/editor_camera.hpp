#pragma once
#include "rhizo/math.hpp"

namespace rhizo {

struct EditorCameraState {
  Vec3 target{0.0f, 0.0f, 0.0f};
  float yaw = 0.785398163f;
  float pitch = 0.35f;
  float distance = 6.0f;
  float vertical_fov = 0.785398163f;
  float near_plane = 0.05f;
  float far_plane = 2000.0f;
};

class EditorCamera {
 public:
  EditorCamera() = default;
  const EditorCameraState& state() const { return state_; }
  bool set_state(const EditorCameraState& state);
  void reset();
  void orbit(float delta_x, float delta_y, float sensitivity = 0.006f);
  void dolly(float pinch_scale);
  void pan(float delta_x_pixels, float delta_y_pixels,
           float viewport_height, float sensitivity = 1.0f);
  void focus(Vec3 point, float bounds_radius = 1.0f);
  Vec3 position() const;
  Mat4 view_projection(float aspect) const;

 private:
  EditorCameraState state_{};
  static float clamp_distance(float value);
};

}  // namespace rhizo
