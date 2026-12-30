# SPARKE Kinematics

Python and C++ implementations of forward and inverse kinematics for the
[SPARKE robot](https://github.com/Infinite-Echo/sparke).

## Python

From the repository root, install the package in a virtual environment and run
the tests.

```sh
python -m pip install .
python -m unittest discover -s tests/python
```

The GUI also uses SciPy for Bézier trajectories.

```sh
python -m pip install scipy
python -m sparke_kinematics_tools.kinematics_gui
```

To build the wheel and source distribution locally:

```sh
python -m pip install build
python -m build
```

```python
from sparke_kinematics.base_transformations import create_base_transformation
from sparke_kinematics.leg_transformations import create_base_to_ee_transformation
from sparke_kinematics.sparke_leg_IK import SparkeLeg

body = create_base_transformation(0, 0, 0, 0, 0, 0)
foot = (0.1080710678, 0.11, -0.1838477631)
leg = SparkeLeg(1)
leg.solve_angles(body, *foot)
angles = (leg.theta1, leg.theta2, leg.theta3)
foot_transform = create_base_to_ee_transformation(body, *foot, *angles, 1)
print(foot_transform[:3, 3])
```

## C++

Install CMake 3.20 or later, a C++11-capable compiler, and Eigen 3.3 or 3.4.
On Debian or Ubuntu, install `cmake`, `g++`, and `libeigen3-dev`.
On macOS, install `cmake` and `eigen@3` with Homebrew and append
`-DCMAKE_PREFIX_PATH="$(brew --prefix eigen@3)"` to the configure command.
[Homebrew Eigen 3 formula](https://formulae.brew.sh/formula/eigen%403)

```sh
cmake -S . -B build/cpp
cmake --build build/cpp
ctest --test-dir build/cpp --output-on-failure
```

For a custom Eigen installation, pass `-DCMAKE_PREFIX_PATH=/path/to/eigen` when
configuring. To use the libraries in another CMake project, add this repository
with `add_subdirectory` and link your target to `sparke_leg_IK` for leg
kinematics or `sparke_base_IK` for all four legs. The transformation targets
`base_transformations` and `leg_transformations` are also available separately.

```cpp
#include <iostream>

#include "base_transformations.hpp"
#include "leg_transformations.hpp"
#include "sparke_leg_IK.hpp"

int main()
{
    const auto body = create_base_transformation(0, 0, 0, 0, 0, 0);
    SparkeLeg leg(1);
    leg.solve_angles(body, 0.1080710678f, 0.11f, -0.1838477631f);
    // Front left uses x_dir = 1 and y_dir = 1.
    const auto foot_transform = create_base_to_ee_transformation(
        body, leg.theta1, leg.theta2, leg.theta3, 1, 1, 1);
    std::cout << foot_transform.block<3, 1>(0, 3).transpose() << '\n';
}
```

## Conventions

- Positions are in metres and angles are in radians. Foot targets are in the
  world frame. The body transform rotates by `Rx(roll) * Ry(pitch) * Rz(yaw)`
  and applies that rotation to the supplied translation.
- Leg IDs 1–4 are front left, front right, back left, and back right. The C++ FK
  helper takes direction signs explicitly. Use `x_dir = +1` at the front and
  `-1` at the back, and `y_dir = +1` on the left and `-1` on the right.
- Both solvers choose the leg-local downward branch and expose the shoulder,
  hip, and knee angles as `theta1`, `theta2`, and `theta3`. Unreachable
  targets raise `ValueError` in Python and `std::domain_error` in C++.
- `SparkeBase.get_angles_from_trajectory` in Python and
  `SparkeBase::get_angles_from_trajectory` in C++ accept one array per axis in
  leg ID order. They return angles in servo order (front right, back right,
  back left, front left), with each leg reported as `theta3, theta2, theta1`.
