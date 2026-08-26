from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument, SetEnvironmentVariable
from launch.substitutions import LaunchConfiguration
from launch_ros.actions import Node


def generate_launch_description():
    can_iface = LaunchConfiguration('can_interface')
    vehicle_namespace = LaunchConfiguration('vehicle_namespace')
    ros_domain_id = LaunchConfiguration('ros_domain_id')
    ros_localhost_only = LaunchConfiguration('ros_localhost_only')
    rmw_implementation = LaunchConfiguration('rmw_implementation')

    return LaunchDescription([
        DeclareLaunchArgument(
            'can_interface',
            default_value='can1',
            description='SocketCAN interface'
        ),
        DeclareLaunchArgument(
            'vehicle_namespace',
            default_value='car',
            description='ROS namespace for vehicle CAN topics'
        ),
        DeclareLaunchArgument(
            'ros_domain_id',
            default_value='0',
            description='ROS 2 domain ID'
        ),
        DeclareLaunchArgument(
            'ros_localhost_only',
            default_value='0',
            description='Set to 0 to permit discovery over Ethernet'
        ),
        DeclareLaunchArgument(
            'rmw_implementation',
            default_value='rmw_cyclonedds_cpp',
            description='ROS middleware implementation'
        ),
        SetEnvironmentVariable('ROS_DOMAIN_ID', ros_domain_id),
        SetEnvironmentVariable('ROS_LOCALHOST_ONLY', ros_localhost_only),
        SetEnvironmentVariable('RMW_IMPLEMENTATION', rmw_implementation),
        Node(
            package='can_bridge',
            executable='can0_bridge',
            name='can0_bridge',
            namespace=vehicle_namespace,
            output='screen',
            parameters=[{'interface': can_iface}]
        ),
        Node(
            package='can_decoder',
            executable='vehicle_dynamics_node',
            name='vehicle_dynamics_node',
            namespace=vehicle_namespace,
            output='screen'
        )
    ])
