from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument
from launch.substitutions import LaunchConfiguration
from launch_ros.actions import Node


def generate_launch_description():
    ld = LaunchDescription()

    # Launch argument for SocketCAN interface name
    iface_arg = DeclareLaunchArgument('can_interface', default_value='can0', description='SocketCAN interface')
    can_iface = LaunchConfiguration('can_interface')

    bridge_node = Node(
        package='can_bridge',
        executable='can0_bridge',
        name='can0_bridge',
        output='screen',
        arguments=['--interface', can_iface]
    )

    decoder_node = Node(
        package='can_decoder',
        executable='vehicle_dynamics_node',
        name='vehicle_dynamics_node',
        output='screen'
    )

    ld.add_action(iface_arg)
    ld.add_action(bridge_node)
    ld.add_action(decoder_node)
    return ld
