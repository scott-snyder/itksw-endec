from ..defs import *
from ..ds import *
from . import _endec
from . import serdes
from ._endec import *
from .serdes import *


def event_error_code_to_int(code):
    """Return the integer value of an :class:`EventErrorCode`."""
    return _endec.event_error_code_to_int(code)


def output_error_code_to_int(code):
    """Return the integer value of an :class:`OutputErrorCode`."""
    return _endec.output_error_code_to_int(code)

for _name in dir(_endec):
    if _name.startswith("_"):
        continue
    _obj = getattr(_endec, _name)
    if getattr(_obj, "__module__", None) == _endec.__name__:
        try:
            _obj.__module__ = __name__
        except AttributeError:
            pass
