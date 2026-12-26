"""Where the converters read and write.

Everything taken from the player's files stays in one work folder, given by the environment variable TTT_WORK (the
installer sets it; the processes it starts inherit it). Files shipped with the installer are in DATA."""
import os
from pathlib import Path

INSTALLER = Path(__file__).resolve().parent.parent
DATA = INSTALLER / "data"


def work(*parts):
    """A path of the work folder; its parent folder exists on return."""
    path = Path(os.environ["TTT_WORK"]).joinpath(*parts)
    path.parent.mkdir(parents=True, exist_ok=True)
    return path
