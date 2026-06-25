from launch import LaunchDescription
from launch_ros.actions import Node


def generate_launch_description():
    ld = LaunchDescription()

    node = Node(
        package='can_decoder',
        executable='vehicle_dynamics_node',
        name='vehicle_dynamics_node',
        output='screen',
        parameters=[
            # allow remapping of input CAN topic via launch
            {'can_topic': 'can_rx'}
        ]
    )

    ld.add_action(node)
    return ld
