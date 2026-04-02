import launch
import launch_ros
from ament_index_python.packages import get_package_share_directory
import os

import launch_ros.parameter_descriptions


def generate_launch_description():
    # 获取功能包的share路径
    urdf_package_path = get_package_share_directory('fishbot_description')
    default_xacero_path = os.path.join(urdf_package_path, 'urdf', 'fishbot/fishbot.urdf.xacro')
    # default_config_path = os.path.join(urdf_package_path, 'config', 'rviz', 'dispaly_slam_map.rviz')
    default_gazebo_world_path = os.path.join(urdf_package_path, 'world', 'custom_room.world')
    # 声明一个urdf目录的参数，方便修改
    action_declare_arg_mode_path = launch.actions.DeclareLaunchArgument(
        name='model', default_value=str(default_xacero_path), 
        description='加载的模型文件路径'
    )

    # 通过文件路径，获取内容，并转换成参数值对象，以供传入 robot_state_publisher
    substitutions_command_result = launch.substitutions.Command(['xacro ', launch.substitutions.LaunchConfiguration('model')])
    robot_description_value = launch_ros.parameter_descriptions.ParameterValue(substitutions_command_result, value_type=str)

    # 状态发布节点
    action_robot_state_publisher = launch_ros.actions.Node(
        package='robot_state_publisher', 
        executable='robot_state_publisher',
        parameters=[{'robot_description': robot_description_value}]
    )

    # 启动 gazebo
    action_launch_gazebo = launch.actions.IncludeLaunchDescription(
        launch.launch_description_sources.PythonLaunchDescriptionSource(
            [get_package_share_directory("gazebo_ros"), "/launch", "/gazebo.launch.py"]
        ),
        # 传递参数
        launch_arguments=[("world", default_gazebo_world_path), ("verbose", "ture")]
    )
    
    # 请求 Gazebo 加载机器人模型
    action_spwan_entity = launch_ros.actions.Node(
        package="gazebo_ros",
        executable="spawn_entity.py",
        arguments=["-topic", "/robot_description", "-entity", "fishbot"]
    )

    # 加载并激活 fishbot_joint_state_broadcaster 控制器
    action_load_joint_state_controller = launch.actions.ExecuteProcess(
        cmd = 'ros2 control load_controller fishbot_joint_state_broadcaster --set-state active'.split(' '),
        output='screen'
    )

    # 加载并激活 fishbot_effort_controller 控制器
    action_load_effort_controller = launch.actions.ExecuteProcess(
        cmd = 'ros2 control load_controller fishbot_effort_controller --set-state active'.split(' '),
        output='screen'
    )

    # 加载并激活 fishbot_diff_drive_controller 控制器
    action_load_diff_drive_controller = launch.actions.ExecuteProcess(
        cmd = 'ros2 control load_controller fishbot_diff_drive_controller --set-state active'.split(' '),
        output='screen'
    )

    return launch.LaunchDescription([
        action_declare_arg_mode_path,
        action_robot_state_publisher,
        action_launch_gazebo,
        action_spwan_entity,
        # 事件动作，当加载机器人结束后执行
        launch.actions.RegisterEventHandler(
            event_handler=launch.event_handlers.OnProcessExit(
                target_action=action_spwan_entity,
                on_exit=[action_load_joint_state_controller],
            )
        ),
        # # 事件动作，当加载关节状态控制器结束后执行
        # launch.actions.RegisterEventHandler(
        #     event_handler=launch.event_handlers.OnProcessExit(
        #         target_action=action_spwan_entity,
        #         on_exit=[action_load_effort_controller],
        #     )
        # )
        
        # 事件动作，当加载关节状态控制器结束后执行
        launch.actions.RegisterEventHandler(
            event_handler=launch.event_handlers.OnProcessExit(
                target_action=action_spwan_entity,
                on_exit=[action_load_diff_drive_controller],
            )
        ),
        
        # launch_ros.actions.Node(
        #     package='rviz2',
        #     executable='rviz2',
        #     name='rviz2',)
    ])
