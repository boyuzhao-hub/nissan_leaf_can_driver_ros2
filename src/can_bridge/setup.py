from setuptools import setup

package_name = 'can_bridge'

setup(
    name=package_name,
    version='0.0.0',
    packages=[package_name],
    py_modules=[],
    install_requires=['setuptools'],
    zip_safe=True,
    maintainer='jet_orin',
    maintainer_email='b.zhao1@tue.nl',
    description='SocketCAN <-> ROS2 bridge',
    license='Apache-2.0',
    entry_points={
        'console_scripts': [
            'can0_bridge = can_bridge.can0_bridge:main'
        ],
    },
)
