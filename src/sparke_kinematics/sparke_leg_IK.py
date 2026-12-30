import numpy as np
import sparke_kinematics.leg_transformations as legtf
import sparke_kinematics.base_transformations as basetf

class SparkeLeg():
    def __init__(self, leg_id):
        self.init_variables(leg_id)
        self.initialize_leg_transforms()

    def init_variables(self, leg_id):
        self.x_dir, self.y_dir = legtf.get_dirs(leg_id)
        self.len1 = 0.055
        self.len2 = 0.125
        self.len3 = 0.135

    def initialize_leg_transforms(self):
        self.t_01 = legtf.create_T01(0)
        self.t_12 = legtf.create_T12(0)
        self.t_23 = legtf.create_T23(0)

    def update_Tb0(self, Tm):
        self.t_b0 = legtf.create_Tb0(Tm, self.x_dir, self.y_dir)

    def solve_angles(self, Tm, x_ee, y_ee, z_ee):
        self.update_Tb0(Tm)

        target = np.array([x_ee, y_ee, z_ee, 1.0])
        x, y, z, _ = np.linalg.solve(
            np.asarray(self.t_b0), target
        )

        depth = self.solve_theta1(y, z)
        self.solve_theta3(x, depth)
        self.solve_theta2(x, depth)

    def solve_theta1(self, y, z):
        r_squared = y**2 + z**2
        depth_squared = r_squared - self.len1**2

        if depth_squared < -1e-12:
            raise ValueError("Unreachable shoulder position")

        depth = np.sqrt(max(0, depth_squared))

        self.theta1 = (
            np.arctan2(z, y)
            + np.arctan2(depth, self.len1)
        )

        return depth

    def solve_theta3(self, x, depth):
        r = np.hypot(x, depth)

        if (r < abs(self.len2 - self.len3) - 1e-12
                or r > self.len2 + self.len3 + 1e-12):
            raise ValueError("Unreachable foot position")

        a = self.len2**2 + self.len3**2 - r**2
        b = 2 * self.len2 * self.len3

        self.theta3 = np.arccos(np.clip(a / b, -1, 1))

    def solve_theta2(self, x, depth):
        r = np.hypot(x, depth)

        alpha = np.arctan2(depth, -x)

        a = self.len2**2 + r**2 - self.len3**2
        b = 2 * self.len2 * r

        beta = np.arccos(np.clip(a / b, -1, 1))

        self.theta2 = alpha - beta

    def get_tb1(self):
        self.t_01 = legtf.create_T01(self.theta1)
        t_b1 = np.matmul(self.t_b0, self.t_01)
        return t_b1
    
    def get_tb2(self):
        self.t_12 = legtf.create_T12(self.theta2)
        t_b2 = np.matmul(self.get_tb1(), self.t_12)
        return t_b2
    
    def get_tb3(self):
        self.t_23 = legtf.create_T23(self.theta3)
        t_b3 = np.matmul(self.get_tb2(), self.t_23)
        return t_b3