#include <fstream> 
#include <iostream>
#include <cmath>
#include <vector>
#include <fstream> 
#include <stdio.h>

#define K 1.5f              // Scalar from design convention, used for r_f4 calculation.
#define CURVE_RES 100.0f    // Higher res = More points = Higher accuracy CAD model

// Radii:
float r_c = 0;           // Chamber (m)
float r_t = 0;           // Throat (m)
float r_f4 = K * r_t;    // f4 curvature (m)

constexpr float ANGLE_OF_CHAMBER = 60 * (M_PI / 180); // Angle of curve

/// @brief f4: r4 & z4 points
class _f4 {
private:
  void calc_f4(float t4) {
    r_i = (r_f4 * std::sin(t4)) + r_t + r_f4;
    z_i = r_f4 * std::cos(t4);
  }

  float calc_t4(float angle_chamber) {
    return std::atan((1 / (std::tan(angle_chamber))) + M_PI);
  }

public:
  float z_i = 0;
  float r_i = 0;
  std::vector<float> z4;
  std::vector<float> r4;

  _f4() : z4(CURVE_RES), r4(CURVE_RES) {}

  void calc_points_f4() {
  float angle_start = 0;
  float t_start = calc_t4(0);
  float t_end = calc_t4(ANGLE_OF_CHAMBER);

  for(int i = 0; i < CURVE_RES; ++i) {
    calc_f4(t_start);

    r4[i] = r_i;
    z4[i] = z_i;

    angle_start += (ANGLE_OF_CHAMBER / CURVE_RES);

    t_start = calc_t4(angle_start);
  }
}
};

class _f3 {
private:
  _f4 m_f4;
  const float f2vp = 0.5; // Function 2, vertical percentage

public:
  _f3(_f4 f4) : m_f4(f4), r3_vec(CURVE_RES), z3_vec(CURVE_RES) {}

  std::vector<float> z3_vec;
  std::vector<float> r3_vec;

  float r3 = r_c - (f2vp * (r_c - m_f4.r_i));
  float z3 = ((r3 - m_f4.r_i) / (std::tan(ANGLE_OF_CHAMBER))) + m_f4.z_i;

  void calc_points_f3() {
    for (int i = 0; i < CURVE_RES; ++i) {
      float t = static_cast<float>(i) / (CURVE_RES - 1);

      z3_vec[i] = z3 + t * (m_f4.z_i - z3);
      r3_vec[i] = r3 + t * (m_f4.r_i - r3);
    }
  }
};

int main() {
  std::cout << "Input radius of throat in meters: ";
  std::cin >> r_t;

  std::cout << "Input radius of chamber in meters: ";
  std::cin >> r_c;

  if (r_t < 0.01) {
    std::cout << "Throat radius too small" << std::endl;
    return -1;
  }

  _f4 f4;
  f4.calc_points_f4();

  _f3 f3(f4);
  f3.calc_points_f3();

  std::vector<float> r_wall;
  std::vector<float> z_wall;

  for (size_t i = 0; i < f3.r3_vec.size(); ++i) {
    r_wall.push_back(f3.r3_vec[i]);
    z_wall.push_back(f3.z3_vec[i]);
  }

  for (size_t i = 1; i < f4.r4.size(); ++i) {
    r_wall.push_back(f4.r4[i]);
    z_wall.push_back(f4.z4[i]);
  }


  std::ofstream file("f4_points.csv");

  for (size_t i = 0; i < r_wall.size(); ++i) {
    file << r_wall[i] << "," << z_wall[i] << "\n";
  }

    file.close();
    std::cout << "CSV file created!\n";

    return 0;
}
