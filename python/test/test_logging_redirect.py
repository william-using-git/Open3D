# ----------------------------------------------------------------------------
# -                        Open3D: www.open3d.org                            -
# ----------------------------------------------------------------------------
# Copyright (c) 2018-2024 www.open3d.org
# SPDX-License-Identifier: MIT
# ----------------------------------------------------------------------------

import logging
import open3d as o3d

def test_set_print_function_catches_reset_message():
    """
    Install a Python callable and verify that `reset_print_function()`
    emits a message that the callable receives.
    """
    received = []

    def handler(s: str):
        # Normalize trailing whitespace/newlines for robust checks
        received.append(s.strip())

    # Install handler
    o3d.utility.set_print_function(handler)

    try:
        # This call should emit an informational message via the Open3D logger
        o3d.utility.reset_print_function()

        # We expect at least one message that mentions "Resetting default logger"
        assert any("Resetting default logger" in r or "Reset" in r for r in received)
    finally:
        # Restore default behavior so other tests are unaffected
        o3d.utility.reset_print_function()


def test_redirect_print_to_python_logger_into_handler(tmp_path):
    """
    Redirect Open3D output into a Python logging.Logger and capture records
    with a custom handler.
    """
    logger_name = "test_open3d_logger"
    logger = logging.getLogger(logger_name)

    # Remove handlers added by other tests/runs to keep test hermetic
    for h in list(logger.handlers):
        logger.removeHandler(h)

    records = []

    class CaptureHandler(logging.Handler):
        def emit(self, record):
            records.append(record)

    ch = CaptureHandler()
    logger.addHandler(ch)
    logger.setLevel(logging.INFO)
    # Redirect Open3D to the logger
    o3d.utility.redirect_print_to_python_logger(logger_name, level="info")

    try:
        o3d.utility.reset_print_function()
        # One or more records should have been captured
        assert len(records) >= 1
        # Checking that the message text appears in one of the records
        assert any("Resetting default logger" in r.getMessage() or "Reset" in r.getMessage() for r in records)
    finally:
        # Resetting to default and clean up handlers
        o3d.utility.reset_print_function()
        logger.removeHandler(ch)
