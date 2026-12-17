#include <iostream>
#include <fstream>
#include <array>
#include <vector>
#include "geom_view.h"

typedef std::array<float, 3> vec3f;

vec3f operator+(const vec3f& a, const vec3f& b) {
  return vec3f{ a[0] + b[0], a[1] + b[1] ,a[2] + b[2] };
}

vec3f operator-(const vec3f& a, const vec3f& b) {
  return vec3f{ a[0] - b[0], a[1] - b[1] ,a[2] - b[2] };
}

vec3f operator*(float a, const vec3f& b) {
	return vec3f{ a * b[0], a * b[1] , a * b[2] };
}

vec3f operator*(const vec3f& b, float a) {
	return vec3f{ a * b[0], a * b[1] , a * b[2] };
}

struct geo {
  std::array<vec3f, 4> controlPts;
  bool origin = false;
  vec3f h0, h1;
  void solve() {
    
    const auto& A = controlPts[0];
    const auto& B = controlPts[1];
    const auto& C = controlPts[2];
    const auto& D = controlPts[3];
    
    //min |A*t+(1-t)*B-C*q-(1-q)*D|
    //t: A[0]-B[0]
    //q: D[0]-C[0]
    //cont: B[0]-D[0]
    vec3f a = A-B;
    vec3f b = D-C;
    vec3f c = B-D;
    //min |t*a + q*b + c|
    
    // a.x(a.x*t+b.x*q+c.x)+a.y(a.y*t+b.y*q+c.y)+a.z(a.z*t+b.z*q+c.z) = 0
    // b.x(a.x*t+b.x*q+c.x)+b.y(a.y*t+b.y*q+c.y)+b.z(a.z*t+b.z*q+c.z) = 0
    // aa * t + ab * q = c0
    // ab * t + bb * q = c1
    
    float aa = .0;
    float ab = .0;
    float bb = .0;
    float c0 = .0;
    float c1 = .0;
    for(int i=0;i<3;i++) {
      aa += a[i]*a[i];
      ab += a[i]*b[i];
      bb += b[i]*b[i];
      c0 -= a[i]*c[i];
      c1 -= b[i]*c[i];
    }
    float t = (c0*bb - c1*ab) / (aa*bb - ab*ab);
    float q = (c0*ab - c1*aa) / (ab*ab - bb*aa);
    h0 = A*t+(1-t)*B;
    h1 = C*q+(1-q)*D;
  }
};

void dumpPoint(std::ostream& o, const vec3f& v, float r = 7.3) {
  o << "(" << v[0] << ", " << v[1] << ", " << v[2] << ") " << r << " (1, 0, 0)\n";
}

void dumpLine(std::ostream& o, const vec3f& v0, const vec3f& v1) {
  o << "(" << v0[0] << ", " << v0[1] << ", " << v0[2] << ") (" << v1[0] << ", " << v1[1] << ", " << v1[2] << ") (1, 1, 0)\n";
}

void dump_geo(geo g) {
  std::ofstream of("3dseg.txt");
  of << "control_points: c\n";
  for(int i=0;i<4;i++)
    dumpPoint(of, g.controlPts[i]);
  of << "lines: a\n";
  for(int i=0;i<2;i++)
    dumpLine(of, g.controlPts[i*2], g.controlPts[i*2+1]);
  g.solve();
  of << "lines: medial_line\n";
  dumpLine(of, g.h0, g.h1);
  of << "points: medial_point\n";
  dumpPoint(of, .5 * (g.h0 + g.h1), 3.1);
  of.close();
}

void moveControl(void* callback_data, std::vector<std::string>& sId, double x, double y, double z) {
  auto data = static_cast<std::array<void*,2>*>(callback_data);
  geo* g = static_cast<geo*>((*data)[1]);
  geom_view* gv = static_cast<geom_view*>((*data)[0]);
  
  int id = atoi(sId.back().c_str());
  g->controlPts[id] = vec3f{(float) x, (float) y, (float) z};
  dump_geo(*g);
  gv->reload();
}

int main() {
  geo g;

  g.controlPts[0] = vec3f{0.f,0.f,.1f};
  g.controlPts[1] = vec3f{3.f,0.f,.2f};

  g.controlPts[2] = vec3f{1.1f,-1.f,-.1f};
  g.controlPts[3] = vec3f{1.7f,1.f,-.3f};

  dump_geo(g);

  geom_view gv;
  gv.init("3dseg.txt");

  std::array<void*,2> callback_data {(void*) &gv, (void*) &g};

  gv.setCallBack((void*) &callback_data, &moveControl);

  std::string cmd;
  while(cmd != "exit") {
    std::cin >> cmd;
    if(cmd == "exit")
      break;
    else if(cmd == "originON")
      g.origin = true;
    else if(cmd == "originOFF")
      g.origin = false;
    else if(cmd == "reload")
      gv.reload();
    else if(cmd == "init")
      gv.init("triangle.txt");
    else {
      std::cout << "unknown command\n";
      continue;
    }
    dump_geo(g);
    gv.reload();
  }
  return 0;
}
