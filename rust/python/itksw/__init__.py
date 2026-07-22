# Import the combined native extension first so its submodules register in sys.modules under
# itksw.pix.{defs,ds,endec}._{defs,ds,endec}, which the subpackage __init__.py files import.
from . import _itksw_native as _itksw_native  # noqa: F401
