"""Prep commands on Nova's own virtual display do nothing, at once.

Nova starts the game on a private X server that already has the client's mode, and
sets NOVA_VIRTUAL_DISPLAY for everything it launches there. That server has no real
monitor and cannot gain a VDD, so `headless` used to spend 5 s waiting for the
user's monitors and 8 s waiting for a VDD on every launch.
"""

import pytest

from nova_display import cli


@pytest.fixture
def no_display_work(monkeypatch):
    def fail(*_args, **_kwargs):
        raise AssertionError("looked at the display session")

    monkeypatch.setattr(cli.detect_mod, "detect", fail)


@pytest.mark.parametrize("command", ["headless", "dual", "restore"])
@pytest.mark.parametrize("flags", [[], ["--strict"]])
def test_layout_commands_are_skipped_on_the_virtual_display(monkeypatch, no_display_work, command, flags):
    monkeypatch.setenv("NOVA_VIRTUAL_DISPLAY", ":20")
    assert cli.main([*flags, command]) == cli.EXIT_OK


@pytest.mark.parametrize("value", [None, ""])
@pytest.mark.parametrize("command", ["headless", "dual"])
def test_layout_commands_still_run_on_the_desktop(monkeypatch, no_display_work, command, value):
    if value is None:
        monkeypatch.delenv("NOVA_VIRTUAL_DISPLAY", raising=False)
    else:
        monkeypatch.setenv("NOVA_VIRTUAL_DISPLAY", value)
    with pytest.raises(AssertionError, match="looked at the display session"):
        cli.main([command])
