// SPDX-License-Identifier: LGPL-2.1-or-later
#include "MonoSLAM/models_impulse.h"
#include <cmath>
#include <iostream>

struct Motion : Impulse_ThreeD_Motion_Model {
  using Impulse_ThreeD_Motion_Model::dqomegadt_by_domega;
};

int main() {
  Motion model;
  const double dt=1.0/30, epsilon=1e-6;
  for (double speed : {0.0,1e-10,1e-6,0.3}) {
    VW::Vector3D omega(speed,-speed/2,speed/3);
    VNL::MatrixFixed<4,3,double> jacobian;
    model.dqomegadt_by_domega(omega,dt,jacobian);
    for(int col=0;col<3;++col) {
      double w[3]={omega.GetX(),omega.GetY(),omega.GetZ()};
      w[col]+=epsilon;
      auto plus=VW::Quaternion(VW::Vector3D(w[0],w[1],w[2])*dt).GetRXYZ();
      w[col]-=2*epsilon;
      auto minus=VW::Quaternion(VW::Vector3D(w[0],w[1],w[2])*dt).GetRXYZ();
      for(int row=0;row<4;++row) {
        const double numerical=(plus[row]-minus[row])/(2*epsilon);
        if(!std::isfinite(jacobian(row,col)) || std::abs(jacobian(row,col)-numerical)>1e-8) {
          std::cerr << "Quaternion Jacobian regression at " << speed << '\n';
          return 1;
        }
      }
    }
  }
  std::cout << "PASS: finite small-angle quaternion Jacobian\n";
}
