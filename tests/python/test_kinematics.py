import csv
from itertools import groupby
from pathlib import Path
import unittest

import numpy as np

from sparke_kinematics.base_transformations import create_base_transformation
from sparke_kinematics.leg_transformations import create_base_to_ee_transformation, create_Tb0, get_dirs
from sparke_kinematics.sparke_base_IK import SparkeBase
from sparke_kinematics.sparke_leg_IK import SparkeLeg


def load_cases():
    path = Path(__file__).resolve().parents[1] / "kinematics_cases.csv"
    with path.open(newline="") as fixture:
        rows = csv.reader(fixture)
        next(rows)
        cases = [(int(row[0]),) + tuple(map(float, row[1:])) for row in rows]

    for pose, legs in groupby(cases, key=lambda case: case[1:7]):
        yield pose, [(case[0], case[7:10], case[10:13]) for case in legs]


class KinematicsTests(unittest.TestCase):
    def test_leg_forward_and_inverse(self):
        for pose, legs in load_cases():
            body = create_base_transformation(*pose)
            for leg_id, angles, foot in legs:
                with self.subTest(pose=pose, leg=leg_id):
                    transform = create_base_to_ee_transformation(body, *foot, *angles, leg_id)
                    np.testing.assert_allclose(np.asarray(transform)[:3, 3], foot, atol=1e-12, rtol=0)

                    leg = SparkeLeg(leg_id)
                    leg.solve_angles(body, *foot)
                    solved = (leg.theta1, leg.theta2, leg.theta3)
                    np.testing.assert_allclose(solved, angles, atol=1e-12, rtol=0)
                    np.testing.assert_allclose(np.asarray(leg.get_tb3())[:3, 3], foot, atol=1e-12, rtol=0)

    def test_unreachable_positions_and_reach_boundaries(self):
        unreachable = [
            ((0, 0.03, -0.01), "Unreachable shoulder position"),
            ((0, 0.055, -0.005), "Unreachable foot position"),
            ((0, 0.055, -0.27), "Unreachable foot position"),
        ]
        boundaries = [(0.12, 0.055, 0), (0, 0.055, -0.01), (0, 0.055, -0.26)]
        for pose, legs in load_cases():
            body = create_base_transformation(*pose)
            for leg_id, _, _ in legs:
                leg = SparkeLeg(leg_id)
                frame = np.asarray(create_Tb0(body, *get_dirs(leg_id)))
                for local, error in unreachable:
                    with self.subTest(pose=pose, leg=leg_id, target=local):
                        world = (frame @ [*local, 1])[:3]
                        with self.assertRaisesRegex(ValueError, error):
                            leg.solve_angles(body, *world)
                for local in boundaries:
                    with self.subTest(pose=pose, leg=leg_id, target=local):
                        world = (frame @ [*local, 1])[:3]
                        leg.solve_angles(body, *world)
                        solved = np.asarray(leg.get_tb3())[:3, 3]
                        np.testing.assert_allclose(solved, world, atol=1e-8, rtol=0)

    def test_trajectory_servo_order(self):
        for pose, legs in load_cases():
            with self.subTest(pose=pose):
                self.assertEqual([leg_id for leg_id, _, _ in legs], [1, 2, 3, 4])
                body = create_base_transformation(*pose)
                feet = np.asarray([foot for _, _, foot in legs])
                angles = SparkeBase().get_angles_from_trajectory(body, *feet.T)
                expected = np.asarray([legs[i][1][::-1] for i in (1, 3, 2, 0)]).ravel()
                np.testing.assert_allclose(angles, expected, atol=1e-12, rtol=0)
