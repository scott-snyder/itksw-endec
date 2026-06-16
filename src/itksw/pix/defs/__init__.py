from . import _defs
from ._defs import *

for _name in dir(_defs):
    if _name.startswith("_"):
        continue
    _obj = getattr(_defs, _name)
    if getattr(_obj, "__module__", None) == _defs.__name__:
        try:
            _obj.__module__ = __name__
        except AttributeError:
            pass
