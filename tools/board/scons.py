# Copyright (c) 2026 Evlers
# SPDX-License-Identifier: MIT

"""SCons target generated from a validated board configuration."""

import os

from SCons.Script import Action, Value

from board.board_config import render_header


def _write_text(target, source, env):
    path = str(target[0])
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "wb") as output:
        output.write(source[0].get_contents())


def add_board_target(env, board, output_root):
    target = env.Command(
        os.path.join(os.path.abspath(output_root), "generated",
                     "board_config.h"),
        Value(render_header(board)),
        Action(_write_text, "BOARD $TARGET"),
    )
    return target[0]
