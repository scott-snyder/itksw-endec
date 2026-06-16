from ..defs import *
from . import _ds
from ._ds import *

for _name in dir(_ds):
    if _name.startswith("_"):
        continue
    _obj = getattr(_ds, _name)
    if getattr(_obj, "__module__", None) == _ds.__name__:
        try:
            _obj.__module__ = __name__
        except AttributeError:
            pass
