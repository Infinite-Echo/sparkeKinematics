#include "sparke_leg_IK.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace
{
// The public transforms and targets are floats, including at the reach limits.
constexpr double reach_tolerance = 1e-7;

double clamp_cosine(double value)
{
    return std::max(-1.0, std::min(1.0, value));
}
}

SparkeLeg::SparkeLeg(int leg_id)
{
    get_dirs(leg_id);
}

SparkeLeg::~SparkeLeg() = default;

void SparkeLeg::solve_angles(Eigen::Matrix4f Tm, float x_ee, float y_ee, float z_ee)
{
    // Convert to the leg's frame, including the reflection on the right legs.
    const Eigen::Matrix4f Tb0 = create_Tb0(Tm, x_dir, y_dir);
    const Eigen::FullPivLU<Eigen::Matrix4d> leg_frame_solver(Tb0.cast<double>());
    if (!leg_frame_solver.isInvertible())
    {
        throw std::invalid_argument("Singular leg base transform");
    }

    const Eigen::Vector4d target = leg_frame_solver.solve(Eigen::Vector4d(x_ee, y_ee, z_ee, 1.0));
    const double x = target.x();
    const double y = target.y();
    const double z = target.z();

    const double shoulder_radius = std::hypot(y, z);
    if (!target.allFinite() || shoulder_radius < LEN_1 - reach_tolerance)
    {
        throw std::domain_error("Unreachable shoulder position");
    }

    const double depth = std::sqrt(std::max(0.0, y*y + z*z - LEN_1*LEN_1));
    const double radius = std::hypot(x, depth);
    if (radius < std::abs(LEN_2 - LEN_3) - reach_tolerance ||
        radius > LEN_2 + LEN_3 + reach_tolerance)
    {
        throw std::domain_error("Unreachable foot position");
    }

    // Positive depth and the principal acos select the same IK branch as Python.
    const double knee_cosine = (LEN_2*LEN_2 + LEN_3*LEN_3 - radius*radius) / (2*LEN_2*LEN_3);
    const double hip_cosine = (LEN_2*LEN_2 + radius*radius - LEN_3*LEN_3) / (2*LEN_2*radius);

    theta1 = static_cast<float>(std::atan2(z, y) + std::atan2(depth, LEN_1));
    theta2 = static_cast<float>(std::atan2(depth, -x) - std::acos(clamp_cosine(hip_cosine)));
    theta3 = static_cast<float>(std::acos(clamp_cosine(knee_cosine)));
}

void SparkeLeg::get_dirs(int leg_id)
{
    switch (leg_id)
    {
    case 1:
        x_dir = 1;
        y_dir = 1;
        break;
    case 2:
        x_dir = 1;
        y_dir = -1;
        break;
    case 3:
        x_dir = -1;
        y_dir = 1;
        break;
    case 4:
        x_dir = -1;
        y_dir = -1;
        break;
    default:
        throw std::invalid_argument("Leg ID must be between 1 and 4");
    }
}
