#include "sparke_base_IK.hpp"

#include <algorithm>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>

namespace
{
constexpr float position_tolerance = 2e-6f;
constexpr float angle_tolerance = 2e-5f;

struct LegCase
{
    int id;
    Eigen::Matrix4f body;
    Eigen::Vector3f angles;
    Eigen::Vector3f foot;
};

void check(bool condition, const std::string& message)
{
    if (!condition)
    {
        throw std::runtime_error(message);
    }
}

LegCase read_case(std::string line)
{
    std::replace(line.begin(), line.end(), ',', ' ');
    std::istringstream row(line);
    int id;
    float x, y, z, roll, pitch, yaw;
    Eigen::Vector3f angles, foot;
    check(static_cast<bool>(row >> id >> x >> y >> z >> roll >> pitch >> yaw
                                >> angles.x() >> angles.y() >> angles.z()
                                >> foot.x() >> foot.y() >> foot.z()),
          "Invalid kinematics fixture row: " + line);
    return {id, create_base_transformation(x, y, z, roll, pitch, yaw), angles, foot};
}

Eigen::Vector3f forward(const LegCase& fixture, const Eigen::Vector3f& angles)
{
    const int x_dir = fixture.id <= 2 ? 1 : -1;
    const int y_dir = fixture.id % 2 ? 1 : -1;
    return create_base_to_ee_transformation(fixture.body, angles.x(), angles.y(), angles.z(),
                                             fixture.id, x_dir, y_dir).block<3, 1>(0, 3);
}

void check_reach(const LegCase& fixture)
{
    const int x_dir = fixture.id <= 2 ? 1 : -1;
    const int y_dir = fixture.id % 2 ? 1 : -1;
    const auto leg_frame = create_Tb0(fixture.body, x_dir, y_dir);
    SparkeLeg leg(fixture.id);
    const std::string context = " for leg " + std::to_string(fixture.id);

    for (const auto& local : {Eigen::Vector4f(0, 0.03f, -0.01f, 1),
                              Eigen::Vector4f(0, 0.055f, -0.005f, 1),
                              Eigen::Vector4f(0, 0.055f, -0.27f, 1)})
    {
        const Eigen::Vector4f world = leg_frame * local;
        bool rejected = false;
        try
        {
            leg.solve_angles(fixture.body, world.x(), world.y(), world.z());
        }
        catch (const std::domain_error&)
        {
            rejected = true;
        }
        check(rejected, "Unreachable foot accepted" + context);
    }

    for (const auto& local : {Eigen::Vector4f(0.12f, 0.055f, 0, 1),
                              Eigen::Vector4f(0, 0.055f, -0.01f, 1),
                              Eigen::Vector4f(0, 0.055f, -0.26f, 1)})
    {
        const Eigen::Vector4f world = leg_frame * local;
        leg.solve_angles(fixture.body, world.x(), world.y(), world.z());
        const Eigen::Vector3f angles(leg.theta1, leg.theta2, leg.theta3);
        // Small target rounding is amplified at the shoulder limit.
        check((forward(fixture, angles) - world.head<3>()).norm() < 2e-5f,
              "Reach boundary failed to round trip" + context);
    }
}

void check_body(const std::array<LegCase, 4>& cases)
{
    std::array<float, 4> x, y, z;
    for (std::size_t i = 0; i < cases.size(); ++i)
    {
        const auto& fixture = cases[i];
        const std::string context = " for leg " + std::to_string(fixture.id);
        check(fixture.id == static_cast<int>(i + 1), "Unexpected fixture leg order");

        check((forward(fixture, fixture.angles) - fixture.foot).norm() < position_tolerance,
              "FK disagrees with the reference position" + context);

        SparkeLeg leg(fixture.id);
        leg.solve_angles(fixture.body, fixture.foot.x(), fixture.foot.y(), fixture.foot.z());
        const Eigen::Vector3f solved(leg.theta1, leg.theta2, leg.theta3);
        check((solved - fixture.angles).norm() < angle_tolerance,
              "IK disagrees with the reference angles" + context);
        check((forward(fixture, solved) - fixture.foot).norm() < position_tolerance,
              "IK/FK round trip failed" + context);
        check_reach(fixture);

        x[i] = fixture.foot.x();
        y[i] = fixture.foot.y();
        z[i] = fixture.foot.z();
    }

    SparkeBase base;
    const auto joint_angles = base.get_angles_from_trajectory(cases.front().body, x, y, z);
    const std::array<int, 4> servo_order = {1, 3, 2, 0};
    for (std::size_t i = 0; i < servo_order.size(); ++i)
    {
        const Eigen::Vector3f expected = cases[servo_order[i]].angles.reverse();
        const Eigen::Map<const Eigen::Vector3f> actual(joint_angles.data() + 3*i);
        check((actual - expected).norm() < angle_tolerance, "Incorrect trajectory servo order");
    }
}
}

int main(int argc, char** argv)
{
    try
    {
        check(argc == 2, "Pass the path to kinematics_cases.csv");
        std::ifstream fixtures(argv[1]);
        std::string line;
        check(static_cast<bool>(std::getline(fixtures, line)), "Cannot read kinematics fixture header");
        int bodies = 0;
        while (std::getline(fixtures, line))
        {
            std::array<LegCase, 4> cases;
            cases.front() = read_case(line);
            for (std::size_t i = 1; i < cases.size(); ++i)
            {
                check(static_cast<bool>(std::getline(fixtures, line)), "Incomplete kinematics fixture");
                cases[i] = read_case(line);
            }
            check_body(cases);
            ++bodies;
        }
        check(bodies > 0, "No kinematics fixtures found");
    }
    catch (const std::exception& error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
