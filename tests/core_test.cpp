#include "rhizo/primitive_mesh.hpp"

#include <cassert>
#include <cmath>
#include <cstdint>
#include <iostream>

using namespace rhizo;

static bool finite(float v) { return std::isfinite(v); }

int main() {
  const PrimitiveType types[] = {
    PrimitiveType::Plane, PrimitiveType::Cube, PrimitiveType::UvSphere,
    PrimitiveType::Cylinder, PrimitiveType::Cone, PrimitiveType::Torus
  };
  for (PrimitiveType type : types) {
    Mesh mesh;
    std::string error;
    assert(make_primitive(type, 24, 12, mesh, error));
    assert(!mesh.vertices.empty());
    assert(!mesh.indices.empty());
    assert(mesh.indices.size() % 3 == 0);
    for (const Vertex& v : mesh.vertices) {
      assert(finite(v.position.x) && finite(v.position.y) && finite(v.position.z));
      assert(finite(v.normal.x) && finite(v.normal.y) && finite(v.normal.z));
      assert(finite(v.uv.x) && finite(v.uv.y));
      const float normal_length = length(v.normal);
      assert(normal_length > 0.99f && normal_length < 1.01f);
    }
    for (uint32_t index : mesh.indices) assert(index < mesh.vertices.size());
  }

  Mesh invalid;
  std::string error;
  assert(!make_primitive(PrimitiveType::Cube, 2, 1, invalid, error));
  assert(invalid.vertices.empty());

  Scene scene;
  const EntityId root = scene.create("Root");
  const EntityId child = scene.create("Child", root);
  const EntityId grandchild = scene.create("Grandchild", child);
  assert(root && child && grandchild);
  scene.get(child)->local.position = {1.0f, 2.0f, 3.0f};
  scene.get(child)->visible = false;
  scene.get(grandchild)->has_camera = true;

  const EntityId copy = scene.duplicate_subtree(root);
  assert(copy && copy != root);
  const SceneNode* copied_root = scene.get(copy);
  assert(copied_root && copied_root->children.size() == 1);
  const EntityId copied_child_id = copied_root->children.front();
  const SceneNode* copied_child = scene.get(copied_child_id);
  assert(copied_child && copied_child->parent == copy);
  assert(!copied_child->visible);
  assert(copied_child->local.position.x == 1.0f);
  assert(copied_child->children.size() == 1);
  const SceneNode* copied_grandchild = scene.get(copied_child->children.front());
  assert(copied_grandchild && copied_grandchild->has_camera);
  assert(!scene.set_parent(copy, copied_grandchild->id));
  assert(scene.destroy(copy));
  assert(scene.get(copied_child_id) == nullptr);
  assert(scene.get(root) != nullptr);
  std::cout << "RHIZO core geometry and scene tests passed\\n";
  return 0;
}
