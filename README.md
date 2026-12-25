<div align="center">

# Teleop RViz Plugin

**Drive any ROS 2 robot from RViz, with a joystick or the keyboard.**

[![ROS 2 Jazzy](https://img.shields.io/badge/ROS_2-Jazzy-22314E?logo=ros)](https://docs.ros.org/en/jazzy/)
[![C++17](https://img.shields.io/badge/C%2B%2B-17-00599C?logo=cplusplus)](CMakeLists.txt)
[![License](https://img.shields.io/badge/License-BSD--3--Clause-2e7d32)](LICENSE)

[About](#about) • [Install](#install) • [Use](#use) • [Settings](#settings) • [License](#license)

<img src="docs/images/teleop_views.png" alt="Joystick, keyboard and settings views of the plugin" width="900" />

</div>

## About

The plugin adds a docked control window to RViz, so you can watch your robot while you drive it.

- **Works with your robot:** sends `Twist` or `TwistStamped` on any topic.
- **Stops by itself:** the robot stops when you release the control or click outside the window.
- **Shows the connection:** you see if a robot listens on the topic.
- **Keeps your settings:** RViz saves them for each project.

## Install

You need [ROS 2 Jazzy](https://docs.ros.org/en/jazzy/Installation.html) with RViz.

```bash
mkdir -p ~/ros2_ws/src && cd ~/ros2_ws/src
git clone https://github.com/Nithish-Kumar19181/teleop_rviz_plugin.git
cd ~/ros2_ws
source /opt/ros/jazzy/setup.bash
rosdep install --from-paths src --ignore-src -r -y
colcon build --packages-select teleop_rviz_plugin
```

## Use

1. Start RViz:

   ```bash
   source ~/ros2_ws/install/setup.bash
   rviz2
   ```

2. Click **Add**, select **teleop_rviz_plugin > Teleop** and click **OK**.
3. In the **Settings** tab, set the topic and the message type of your robot.
4. Drive the robot from the **Drive** tab. Press **Ctrl+S** to save the settings.

| Action | Joystick | Keyboard |
| --- | --- | --- |
| Drive and turn | Drag the knob | **W A S D** or the arrow keys |
| Move sideways | **Shift** + drag | **Shift** + **A** or **D** |
| Stop | Release, **Space** or **Stop** | Release, **Space** or **Stop** |

> [!WARNING]
> This is not an emergency stop. Your robot must stop by itself when the commands stop.

## Settings

| Setting | Default | Description |
| --- | --- | --- |
| Topic | `/cmd_vel` | Topic that your robot listens to |
| Message type | `Twist` | `Twist` or `TwistStamped` |
| Frame name | `base_link` | Frame of the command, only for `TwistStamped` |
| Input | Joystick | Joystick or keyboard |
| Speed | 0.5 m/s | Largest forward and backward speed |
| Yaw rate | 1.0 rad/s | Largest turn rate |
| Sideways speed | Off | Largest sideways speed, for mecanum or omni wheels |

## License

Released under the [BSD-3-Clause](LICENSE) license.
