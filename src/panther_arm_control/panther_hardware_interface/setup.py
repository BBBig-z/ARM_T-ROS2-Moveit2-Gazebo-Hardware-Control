from setuptools import setup
from setuptools import find_packages

package_name = 'panther_hardware_interface'

setup(
    name=package_name,
    version='1.0.0',
    packages=find_packages(include=[package_name, package_name + '.*']),
    data_files=[
        ('share/ament_index/resource_index/packages', ['resource/' + package_name]),
        ('share/' + package_name, ['package.xml']),
    ],
    install_requires=['setuptools'],
    zip_safe=True,
    maintainer='wech1ng',
    maintainer_email='wech1ng@todo.todo',
    description='Panther Hardware Interface Package',
    license='BSD',
    tests_require=['pytest'],
    entry_points={
        'console_scripts': [
            'joint_pos_control = panther_hardware_interface.joint_pos_control:main',
            'hardware_interface = panther_hardware_interface.hardware_interface:main',
            'dm_hardware_interface = panther_hardware_interface.dm_hardware_interface:main',
        ],
    },
)

