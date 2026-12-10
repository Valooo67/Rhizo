#include "rhizo/primitive_mesh.hpp"

#include <algorithm>
#include <cmath>
#include <limits>

namespace rhizo {
namespace {
constexpr float kPi = 3.14159265358979323846f;
void vertex(Mesh& m, Vec3 p, Vec3 n, Vec2 uv) {
  m.vertices.push_back({p, normalize(n), uv, {1,0,0,1}});
}
void quad(Mesh& m, uint32_t a, uint32_t b, uint32_t c, uint32_t d) {
  m.indices.insert(m.indices.end(), {a,b,c,a,c,d});
}
bool reserve_safe(Mesh& m, uint64_t vertices, uint64_t indices, std::string& error) {
  constexpr uint64_t kMaxVertices = 1'000'000;
  constexpr uint64_t kMaxIndices = 6'000'000;
  if (vertices == 0 || vertices > kMaxVertices || indices > kMaxIndices ||
      vertices > std::numeric_limits<uint32_t>::max()) {
    error = "Primitive tessellation exceeds RHIZO geometry limits";
    return false;
  }
  m.vertices.reserve(static_cast<size_t>(vertices));
  m.indices.reserve(static_cast<size_t>(indices));
  return true;
}
void make_cube(Mesh& m) {
  const Vec3 p[6][4] = {
    {{-1,-1, 1},{ 1,-1, 1},{ 1, 1, 1},{-1, 1, 1}},
    {{ 1,-1,-1},{-1,-1,-1},{-1, 1,-1},{ 1, 1,-1}},
    {{ 1,-1, 1},{ 1,-1,-1},{ 1, 1,-1},{ 1, 1, 1}},
    {{-1,-1,-1},{-1,-1, 1},{-1, 1, 1},{-1, 1,-1}},
    {{-1, 1, 1},{ 1, 1, 1},{ 1, 1,-1},{-1, 1,-1}},
    {{-1,-1,-1},{ 1,-1,-1},{ 1,-1, 1},{-1,-1, 1}}
  };
  const Vec3 n[6]={{0,0,1},{0,0,-1},{1,0,0},{-1,0,0},{0,1,0},{0,-1,0}};
  for (uint32_t f=0; f<6; ++f) {
    const uint32_t base=static_cast<uint32_t>(m.vertices.size());
    vertex(m,p[f][0],n[f],{0,0}); vertex(m,p[f][1],n[f],{1,0});
    vertex(m,p[f][2],n[f],{1,1}); vertex(m,p[f][3],n[f],{0,1});
    quad(m,base,base+1,base+2,base+3);
  }
}
void make_sphere(Mesh& m,uint32_t slices,uint32_t stacks) {
  for(uint32_t y=0;y<=stacks;++y) {
    const float v=static_cast<float>(y)/static_cast<float>(stacks);
    const float phi=v*kPi;
    for(uint32_t x=0;x<=slices;++x) {
      const float u=static_cast<float>(x)/static_cast<float>(slices);
      const float theta=u*2.0f*kPi;
      const Vec3 n{std::sin(phi)*std::cos(theta),std::cos(phi),std::sin(phi)*std::sin(theta)};
      vertex(m,n,n,{u,1.0f-v});
    }
  }
  for(uint32_t y=0;y<stacks;++y) for(uint32_t x=0;x<slices;++x) {
    const uint32_t a=y*(slices+1)+x,b=a+slices+1;
    if(y!=0) m.indices.insert(m.indices.end(),{a,b,a+1});
    if(y+1!=stacks) m.indices.insert(m.indices.end(),{a+1,b,b+1});
  }
}
void make_cylinder(Mesh& m,uint32_t slices,bool cone) {
  for(uint32_t y=0;y<=1;++y) {
    const float py=cone ? (y==0?-1.0f:1.0f) : (y==0?-1.0f:1.0f);
    const float radius=cone ? (y==0?1.0f:0.0f) : 1.0f;
    for(uint32_t x=0;x<=slices;++x) {
      const float u=static_cast<float>(x)/static_cast<float>(slices),a=u*2*kPi;
      const Vec3 n=cone?normalize({std::cos(a),0.5f,std::sin(a)}):Vec3{std::cos(a),0,std::sin(a)};
      vertex(m,{radius*std::cos(a),py,radius*std::sin(a)},n,{u,static_cast<float>(y)});
    }
  }
  for(uint32_t x=0;x<slices;++x) {
    const uint32_t a=x,b=slices+1+x;
    m.indices.insert(m.indices.end(),{a,b,a+1,a+1,b,b+1});
  }
  // Flat cap vertices avoid smoothing the cap into the side wall.
  for(uint32_t cap=0;cap<(cone?1u:2u);++cap) {
    const float y=cap==0?-1.0f:1.0f; const Vec3 n{0,cap==0?-1.0f:1.0f,0};
    const uint32_t center=static_cast<uint32_t>(m.vertices.size());
    vertex(m,{0,y,0},n,{0.5f,0.5f});
    const uint32_t start=static_cast<uint32_t>(m.vertices.size());
    for(uint32_t x=0;x<=slices;++x) {
      const float a=static_cast<float>(x)/static_cast<float>(slices)*2*kPi;
      vertex(m,{std::cos(a),y,std::sin(a)},n,{0.5f+0.5f*std::cos(a),0.5f+0.5f*std::sin(a)});
    }
    for(uint32_t x=0;x<slices;++x) {
      if(cap==0)m.indices.insert(m.indices.end(),{center,start+x+1,start+x});
      else m.indices.insert(m.indices.end(),{center,start+x,start+x+1});
    }
  }
}
void make_torus(Mesh& m,uint32_t segments,uint32_t sides) {
  constexpr float major=0.72f,minor=0.28f;
  for(uint32_t i=0;i<=segments;++i) {
    const float u=static_cast<float>(i)/static_cast<float>(segments),a=u*2*kPi;
    for(uint32_t j=0;j<=sides;++j) {
      const float v=static_cast<float>(j)/static_cast<float>(sides),b=v*2*kPi;
      const Vec3 n{std::cos(a)*std::cos(b),std::sin(b),std::sin(a)*std::cos(b)};
      vertex(m,{(major+minor*std::cos(b))*std::cos(a),minor*std::sin(b),(major+minor*std::cos(b))*std::sin(a)},n,{u,v});
    }
  }
  for(uint32_t i=0;i<segments;++i) for(uint32_t j=0;j<sides;++j) {
    const uint32_t a=i*(sides+1)+j,b=a+sides+1;quad(m,a,b,b+1,a+1);
  }
}
}
bool make_primitive(PrimitiveType type,uint32_t segments,uint32_t rings,Mesh& mesh,std::string& error) {
  mesh=Mesh{};
  if(segments<3||segments>256||rings<2||rings>256) {
    error="Primitive segments must be 3..256 and rings 2..256";return false;
  }
  uint64_t vc=0,ic=0;
  switch(type) {
    case PrimitiveType::Plane: vc=4;ic=6;break;
    case PrimitiveType::Cube: vc=24;ic=36;break;
    case PrimitiveType::UvSphere: vc=uint64_t(segments+1)*(rings+1);ic=uint64_t(segments)*rings*6;break;
    case PrimitiveType::Cylinder: case PrimitiveType::Cone:
      vc=uint64_t(segments+1)*2+uint64_t(segments+2)*(type==PrimitiveType::Cone?1:2);
      ic=uint64_t(segments)*12;break;
    case PrimitiveType::Torus: vc=uint64_t(segments+1)*(rings+1);ic=uint64_t(segments)*rings*6;break;
    default:error="Unknown primitive type";return false;
  }
  if(!reserve_safe(mesh,vc,ic,error))return false;
  switch(type) {
    case PrimitiveType::Plane:
      vertex(mesh,{-1,0,-1},{0,1,0},{0,0});vertex(mesh,{1,0,-1},{0,1,0},{1,0});
      vertex(mesh,{1,0,1},{0,1,0},{1,1});vertex(mesh,{-1,0,1},{0,1,0},{0,1});quad(mesh,0,1,2,3);break;
    case PrimitiveType::Cube:make_cube(mesh);break;
    case PrimitiveType::UvSphere:make_sphere(mesh,segments,rings);break;
    case PrimitiveType::Cylinder:make_cylinder(mesh,segments,false);break;
    case PrimitiveType::Cone:make_cylinder(mesh,segments,true);break;
    case PrimitiveType::Torus:make_torus(mesh,segments,rings);break;
  }
  if(mesh.vertices.empty()||mesh.indices.empty()) {error="Primitive generator produced empty geometry";return false;}
  for(uint32_t index:mesh.indices)if(index>=mesh.vertices.size()){error="Primitive generator produced an invalid index";mesh=Mesh{};return false;}
  return true;
}
}
