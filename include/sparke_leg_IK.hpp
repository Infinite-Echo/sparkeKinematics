#pragma once

#include "base_transformations.hpp"
#include "leg_transformations.hpp"

class SparkeLeg
{
    private:
        int x_dir, y_dir;
        void get_dirs(int leg_id);

    public:
        SparkeLeg(int leg_id);
        ~SparkeLeg();
        // Throws std::domain_error when the foot target is unreachable.
        void solve_angles(Eigen::Matrix<float, 4, 4> Tm, float x_ee,
                                                     float y_ee, float z_ee);
        float theta1, theta2, theta3;
};
