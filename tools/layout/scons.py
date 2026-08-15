"""SCons targets generated from the resolved product flash layout."""

import os

from SCons.Script import Action, Value

from layout.flash_layout import (render_header, render_partition_table,
                                 render_partitions_header)


def _write_text(target, source, env):
    path = str(target[0])
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "wb") as output:
        output.write(source[0].get_contents())


def _write_hex(target, source, env):
    path = str(target[0])
    os.makedirs(os.path.dirname(path), exist_ok=True)
    encoded = source[0].get_contents().decode("ascii")
    with open(path, "wb") as output:
        output.write(bytes.fromhex(encoded))


def add_layout_targets(env, layout, output_root):
    output_root = os.path.abspath(output_root)
    header = env.Command(
        os.path.join(output_root, "generated", "flash_layout.h"),
        Value(render_header(layout)),
        Action(_write_text, "LAYOUT $TARGET"),
    )
    partitions_header = env.Command(
        os.path.join(output_root, "generated", "flash_partitions.h"),
        Value(render_partitions_header(layout)),
        Action(_write_text, "PARTITIONS $TARGET"),
    )
    table = env.Command(
        layout["partition_table"]["image_path"],
        Value(render_partition_table(layout).hex()),
        Action(_write_hex, "PTABLE $TARGET"),
    )
    return {
        "header": header[0],
        "partitions_header": partitions_header[0],
        "partition_table": table[0],
    }
