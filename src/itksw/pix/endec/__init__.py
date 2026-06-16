from ..defs import *
from ..ds import *
from . import _endec
from ._endec import *
from .serdes import *

for _name in dir(_endec):
    if _name.startswith("_"):
        continue
    _obj = getattr(_endec, _name)
    if getattr(_obj, "__module__", None) == _endec.__name__:
        try:
            _obj.__module__ = __name__
        except AttributeError:
            pass
