from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "src"))

project = "itksw-endec"

extensions = [
    "sphinx.ext.autodoc",
    "sphinx.ext.autosummary",
    "sphinx.ext.napoleon",
    "sphinx_autodoc_typehints",
    "breathe",
    "myst_parser",
]

autosummary_generate = True
autodoc_typehints = "description"
templates_path = ["_templates"]
exclude_patterns = ["_build"]

html_theme = "furo"

breathe_projects = {
    "endec": str(ROOT / "docs" / "xml"),
}
breathe_default_project = "endec"


def skip_nanobind_internals(app, what, name, obj, skip, options):
    if name == "@entries":
        return True
    return skip


def setup(app):
    app.connect("autodoc-skip-member", skip_nanobind_internals)
