#!/usr/bin/env python3
# filepath: ~/myVScodes/ROS2_fishbot/auto_explore/frontier_exploration_ws/src/frontier_exploration/launch/turtlebot3_frontier.launch.py

import os
from ament_index_python.packages import get_package_share_directory
from launch import LaunchDescription
from launch.actions import IncludeLaunchDescription, DeclareLaunchArgument
from launch.launch_description_sources import PythonLaunchDescriptionSource
from launch.substitutions import LaunchConfiguration
from launch_ros.actions import Node

def generate_launch_description():
    # 获取包路径
    pkg_turtlebot3_gazebo = get_package_share_directory('turtlebot3_gazebo')
    pkg_turtlebot3_navigation2 = get_package_share_directory('turtlebot3_navigation2')
    pkg_frontier_exploration = get_package_share_directory('frontier_exploration')
    
    # Launch参数
    use_sim_time = LaunchConfiguration('use_sim_time', default='true')
    map_dir = LaunchConfiguration(
        'map',
        default=os.path.join(pkg_turtlebot3_navigation2, 'map', 'map.yaml'))
    
    param_file_name = 'turtlebot3_world.yaml'
    param_dir = LaunchConfiguration(
        'params_file',
        default=os.path.join(
            pkg_turtlebot3_navigation2,
            'param',
            param_file_name))
    
    # Turtlebot3 Gazebo 仿真
    turtlebot3_world_cmd = IncludeLaunchDescription(
        PythonLaunchDescriptionSource(
            os.path.join(pkg_turtlebot3_gazebo, 'launch', 'turtlebot3_world.launch.py')
        ),
        launch_arguments={'use_sim_time': use_sim_time}.items()
    )
    
    # Navigation2 启动
    navigation2_cmd = IncludeLaunchDescription(
        PythonLaunchDescriptionSource(
            os.path.join(pkg_turtlebot3_navigation2, 'launch', 'navigation2.launch.py')
        ),
        launch_arguments={
            'use_sim_time': use_sim_time,
            'map': map_dir,
            'params_file': param_dir,
        }.items()
    )
    
    # 前沿探测器节点
    frontier_detector_cmd = Node(
        package='frontier_exploration',
        executable='classical_frontier_detector',
        name='classical_frontier_detector',
        parameters=[{'use_sim_time': use_sim_time}],
        output='screen'
    )
    
    ld = LaunchDescription()
    
    ld.add_action(turtlebot3_world_cmd)
    ld.add_action(navigation2_cmd)
    ld.add_action(frontier_detector_cmd)
    
    return ld