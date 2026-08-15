"""SCons target for generating the configured Bootloader logo."""

import os
import subprocess
import sys

from SCons.Script import Action, Value


def add_logo_target(env, program, config, root, output):
    """Generate the manifest-selected BMP when the Boot Logo is enabled."""
    if config is None:
        return None

    converter = os.path.join(
        root, 'tools', 'image', 'convert_to_rgb565_bmp.py')
    size = config['size']
    max_size = config['max_size']

    def convert_logo(target, source, env):
        command = [
            sys.executable,
            source[1].abspath,
            source[0].abspath,
            target[0].abspath,
            '--size',
            size,
            '--max-size',
            str(max_size),
        ]
        return subprocess.call(command)

    output = os.path.abspath(output)
    signature = Value('%s:%d' % (size, max_size))
    target = env.Command(
        output,
        [config['source'], converter, signature],
        Action(convert_logo, 'BMP $TARGET'))
    env.Requires(program, target)
    env.Clean(program, target)
    return target
